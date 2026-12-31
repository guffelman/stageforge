#include "assets/painted_model.hpp"

#include <algorithm>
#include <bit>
#include <vector>

#include "stagekit/formats/animation.hpp"
#include "stagekit/formats/edge_split.hpp"
#include "stagekit/utility/error.hpp"
#include "utility/hash.hpp"

namespace stageforge {
namespace {

using stagekit::Mesh;
using stagekit::Model;

constexpr std::size_t kCorners = 3;

std::vector<std::uint8_t> partsOf(const Model& model, const stagekit::TriangleIds& ids,
                                  const std::vector<const PaintedCorner*>& painted) {
    std::vector<std::uint8_t> out(model.materials.size());
    for (std::size_t mesh = 0; mesh < ids.size(); ++mesh) {
        for (const std::uint32_t triangle : ids[mesh]) {
            for (std::size_t corner = 0; corner < kCorners; ++corner) {
                if (const PaintedCorner* found = painted[triangle * kCorners + corner]) {
                    out[model.meshes[mesh].material] |= found->parts;
                }
            }
        }
    }
    return out;
}

std::vector<const PaintedCorner*> byCorner(const ModelPaint& paint, std::size_t triangles) {
    std::vector<const PaintedCorner*> out(triangles * kCorners);
    for (const PaintedCorner& corner : paint.corners) {
        if (corner.corner >= out.size()) {
            stagekit::fail("the paint is damaged, it colors a corner that is not there");
        }
        out[corner.corner] = &corner;
    }
    return out;
}

std::uint64_t bitsOf(float value) { return std::bit_cast<std::uint32_t>(value); }

std::vector<std::uint64_t> bindingsOf(const stagekit::Skeleton& skeleton) {
    std::vector<std::uint64_t> out;
    for (const stagekit::DrawMatrix& matrix : skeleton.drawList) {
        Hash hash;
        for (const auto& [joint, amount] : matrix.weights) {
            hash.add(std::uint64_t{joint}).add(bitsOf(amount));
        }
        out.push_back(hash.value());
    }
    return out;
}

void color(stagekit::Vertex& vertex, const PaintedCorner& painted,
           const stagekit::PaintSets& sets) {
    if ((painted.parts & kPaintsColor) != 0) {
        std::copy_n(painted.color.begin(), kAlphaChannel, vertex.colors.at(sets.color).begin());
    }
    if ((painted.parts & kPaintsAlpha) != 0) {
        vertex.colors.at(sets.alpha)[kAlphaChannel] = painted.color[kAlphaChannel];
    }
}

}  // namespace

std::uint64_t shapeMark(const Model& model) {
    const std::vector<std::uint64_t> bindings = bindingsOf(model.skeleton);
    Hash hash;
    for (const Mesh& mesh : model.meshes) {
        hash.add(model.materials.at(mesh.material).name);
        hash.add(std::uint64_t{mesh.joint});
        hash.add(std::uint64_t{mesh.vertices.size()});
        for (const stagekit::Vertex& vertex : mesh.vertices) {
            const auto& [x, y, z] = vertex.position;
            for (const float part : {x, y, z, vertex.uvs[0].u, vertex.uvs[0].v}) {
                hash.add(bitsOf(part));
            }
        }
        for (const std::uint16_t matrix : mesh.matrixIndices) {
            hash.add(std::uint64_t{matrix}).add(bindings.at(matrix));
        }
    }
    return hash.value();
}

GameChanges changesTo(const stagekit::Archive& archive, const std::string& file) {
    GameChanges out;
    for (const auto& [folder, files] : archive.folders()) {
        if (files.contains(file)) {
            out.addsWarp = folder.ends_with("bmwr") || folder.ends_with("bmwe");
        }
        for (const auto& [name, data] : files) {
            if (name.ends_with(".bpk") || name.ends_with(".bpa")) {
                for (std::string& material : stagekit::recoloredMaterials(data)) {
                    out.recolored.insert(std::move(material));
                }
            }
        }
    }
    return out;
}

void applyPaint(Model& model, const ModelPaint& paint, const GameChanges& changes) {
    checkFits(paint, shapeMark(model));
    const stagekit::TriangleIds ids = stagekit::splitEdges(model, paint.splits);
    const std::vector<const PaintedCorner*> painted = byCorner(paint, model.triangleCount());
    const std::vector<std::uint8_t> parts = partsOf(model, ids, painted);
    std::vector<stagekit::PaintSets> sets(model.materials.size());
    std::vector<std::size_t> faded;
    for (std::size_t index = 0; index < parts.size(); ++index) {
        if (parts[index] == 0) {
            continue;
        }
        const stagekit::Material& material = model.materials[index];
        const bool hasAlpha = (parts[index] & kPaintsAlpha) != 0;
        if (hasAlpha &&
            stagekit::paintedAlpha(material) == stagekit::PaintedAlpha::TurnsSeeThrough) {
            faded.push_back(index);
        }
        sets[index] = takePaint(model, index,
                                {.color = (parts[index] & kPaintsColor) != 0,
                                 .alpha = hasAlpha,
                                 .surfaceMoves = changes.recolored.contains(material.name),
                                 .joinsWarp = changes.addsWarp});
    }
    for (std::size_t index = 0; index < ids.size(); ++index) {
        Mesh& mesh = model.meshes[index];
        for (std::size_t at = 0; at < mesh.vertices.size(); ++at) {
            if (const PaintedCorner* found =
                    painted[ids[index][at / kCorners] * kCorners + at % kCorners]) {
                color(mesh.vertices[at], *found, sets[mesh.material]);
            }
        }
    }
    for (const std::size_t material : faded) {
        stagekit::drawSolidFirst(model, material, sets[material].alpha);
    }
}

}  // namespace stageforge
