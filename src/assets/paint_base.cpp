#include "assets/paint_base.hpp"

#include <algorithm>
#include <exception>
#include <optional>
#include <set>
#include <tuple>
#include <utility>

#include "assets/edited_files.hpp"
#include "assets/model_build.hpp"
#include "stagekit/formats/edge_split.hpp"
#include "stagekit/formats/material_effect.hpp"
#include "stagekit/formats/material_fields.hpp"
#include "stagekit/formats/plain_material.hpp"
#include "stagekit/formats/tev_stage.hpp"

namespace stageforge {
namespace {

using stagekit::Mesh;
using stagekit::Model;
using stagekit::PaintedAlpha;
using stagekit::PaintWish;

constexpr std::size_t kMostVertices = 60000;

struct Taken {
    std::uint8_t parts = 0;
    stagekit::PaintSets sets;
    std::string problem;
};

class PaintTrial {
public:
    PaintTrial(const Model& model, const PaintBase& base) : model_(model), base_(base) {}

    Taken take(std::size_t material) {
        for (const std::uint8_t parts :
             {std::uint8_t{kPaintsColor | kPaintsAlpha}, kPaintsColor, kPaintsAlpha}) {
            if (const auto sets = attempt(material, parts)) {
                return {parts, *sets, problem_};
            }
        }
        return {.problem = problem_};
    }

    [[nodiscard]] const Model& model() const { return model_; }

private:
    std::optional<stagekit::PaintSets> attempt(std::size_t material, std::uint8_t parts) {
        const std::string& name = base_.model.materials[material].name;
        const auto edit = base_.edit.materials.find(name);
        const bool hasEffect = edit != base_.edit.materials.end() && edit->second.hasEffect;
        try {
            const stagekit::PaintSets sets =
                takePaint(model_, material,
                          {.color = (parts & kPaintsColor) != 0,
                           .alpha = (parts & kPaintsAlpha) != 0,
                           .surfaceMoves = base_.changes.recolored.contains(name),
                           .joinsWarp = base_.changes.addsWarp});
            if (!hasEffect || takesEffect(model_.materials[material])) {
                return sets;
            }
            problem_ = "Its effect needs the colors that paint would use.";
        } catch (const stagekit::Error& error) {
            problem_ = error.what();
        }
        restore(material);
        return std::nullopt;
    }

    void restore(std::size_t material) {
        model_.materials[material] = base_.model.materials[material];
        for (std::size_t mesh = 0; mesh < model_.meshes.size(); ++mesh) {
            if (model_.meshes[mesh].material == material) {
                model_.meshes[mesh] = base_.model.meshes[mesh];
            }
        }
    }

    Model model_;
    const PaintBase& base_;
    std::string problem_;
};

std::string noteOn(const stagekit::Material& material, const Taken& taken, bool addsWarp) {
    const bool takesAlpha = (taken.parts & kPaintsAlpha) != 0;
    if (!takesAlpha) {
        const bool isUnused = stagekit::paintedAlpha(material) == PaintedAlpha::Unused;
        return isUnused ? "It cannot be see-through in the game, so only its color can be painted."
                        : "Only its color can be painted: " + taken.problem;
    }
    switch (stagekit::paintedAlpha(material)) {
        case PaintedAlpha::TurnsSeeThrough:
            return addsWarp ? "Solid now. Painting it see-through changes it in the whole game. "
                              "From 50% on it is hidden, a rule of the game for this model."
                            : "Solid now. Painting it see-through changes it in the whole game.";
        case PaintedAlpha::MixesPictures:
            return "See-through paint mixes its pictures here instead of making it see-through.";
        case PaintedAlpha::Fades:
            return "Already see-through. More see-through paint makes it fade more.";
        case PaintedAlpha::Unused: break;
    }
    return {};
}

SeenSide sideOf(const stagekit::Material& material) {
    constexpr std::uint8_t kHidesClockwise = 1;
    constexpr std::uint8_t kHidesCounterClockwise = 2;
    switch (renderState(material).cull) {
        case kHidesClockwise: return SeenSide::CounterClockwise;
        case kHidesCounterClockwise: return SeenSide::Clockwise;
        default: return SeenSide::Both;
    }
}

stagekit::Material plainColors(const stagekit::Material& material) {
    namespace field = stagekit::field;
    namespace tev = stagekit::tev;
    stagekit::Material out = stagekit::plainMaterial(material.name, {});
    out.values[field::kCullMode] = material.values.contains(field::kCullMode)
                                       ? material.values.at(field::kCullMode)
                                       : stagekit::Bytes(4, 0);
    out.values[field::kColorChan] = {0, 1, 0, 2, 1, 0, 0xFF, 0xFF};
    out.values[field::kColorChan + 2] = {0, 1, 0, 2, 1, 0, 0xFF, 0xFF};
    tev::setStage(out, 0,
                  {.color = {tev::kNoColor, tev::kNoColor, tev::kNoColor, tev::kRasterColor},
                   .alpha = {tev::kNoAlpha, tev::kNoAlpha, tev::kNoAlpha, tev::kRasterAlpha},
                   .channel = tev::kFirstChannel});
    return out;
}

void showColorsOnly(Model& model, const std::vector<Taken>& taken) {
    for (Mesh& mesh : model.meshes) {
        const stagekit::PaintSets& sets = taken[mesh.material].sets;
        const bool hasColor = mesh.hasColors.at(sets.color);
        const bool hasAlpha = mesh.hasColors.at(sets.alpha);
        for (stagekit::Vertex& vertex : mesh.vertices) {
            stagekit::Color shown{255, 255, 255, 255};
            if (hasColor) {
                std::copy_n(vertex.colors[sets.color].begin(), kAlphaChannel, shown.begin());
            }
            if (hasAlpha) {
                shown[kAlphaChannel] = vertex.colors[sets.alpha][kAlphaChannel];
            }
            vertex.colors[0] = shown;
        }
        mesh.hasColors = {true, false};
    }
    std::ranges::transform(model.materials, model.materials.begin(), plainColors);
}

std::size_t distinctVertices(const Model& model) {
    std::set<std::tuple<float, float, float, float, float, float, float, float, std::uint16_t>>
        known;
    for (const Mesh& mesh : model.meshes) {
        for (std::size_t corner = 0; corner < mesh.vertices.size(); ++corner) {
            const auto& [position, normal, colors, uvs] = mesh.vertices[corner];
            known.insert(
                {position.x, position.y, position.z, normal.x, normal.y, normal.z, uvs[0].u,
                 uvs[0].v,
                 mesh.matrixIndices.empty() ? std::uint16_t{0} : mesh.matrixIndices[corner]});
        }
    }
    return known.size();
}

PaintSource sourceOf(const PaintBase& base, const std::vector<Taken>& taken) {
    PaintSource out;
    out.shape = shapeMark(base.model);
    for (std::size_t index = 0; index < base.model.materials.size(); ++index) {
        const stagekit::Material& material = base.model.materials[index];
        out.groups.push_back({material.name, sideOf(material), taken[index].parts,
                              noteOn(material, taken[index], base.changes.addsWarp)});
    }
    for (const Mesh& mesh : base.colors.meshes) {
        for (const stagekit::Vertex& vertex : mesh.vertices) {
            out.points.push_back(vertex.position);
            out.colors.push_back(vertex.colors[0]);
        }
        out.matrixOf.insert(out.matrixOf.end(), mesh.matrixIndices.begin(),
                            mesh.matrixIndices.end());
        out.matrixOf.resize(out.points.size());
        out.groupOf.insert(out.groupOf.end(), mesh.vertices.size() / kTriangleCorners,
                           static_cast<std::uint32_t>(mesh.material));
    }
    const std::size_t used = distinctVertices(base.model);
    out.roomForSplits = used < kMostVertices ? kMostVertices - used : 0;
    return out;
}

void showAlphaAsGrey(Model& model) {
    for (Mesh& mesh : model.meshes) {
        for (stagekit::Vertex& vertex : mesh.vertices) {
            const std::uint8_t alpha = vertex.colors[0][kAlphaChannel];
            vertex.colors[0] = {alpha, alpha, alpha, 255};
        }
    }
}

Model colorsOf(const PaintBase& base, const ModelPaint& paint) {
    Model out = base.colors;
    const stagekit::TriangleIds ids = stagekit::splitEdges(out, paint.splits);
    std::vector<stagekit::Vertex*> places(out.triangleCount() * kTriangleCorners);
    for (std::size_t mesh = 0; mesh < ids.size(); ++mesh) {
        for (std::size_t at = 0; at < out.meshes[mesh].vertices.size(); ++at) {
            places[ids[mesh][at / kTriangleCorners] * kTriangleCorners + at % kTriangleCorners] =
                &out.meshes[mesh].vertices[at];
        }
    }
    for (const auto& [corner, parts, color] : paint.corners) {
        stagekit::Color& shown = places.at(corner)->colors[0];
        if ((parts & kPaintsColor) != 0) {
            std::copy_n(color.begin(), kAlphaChannel, shown.begin());
        }
        if ((parts & kPaintsAlpha) != 0) {
            shown[kAlphaChannel] = color[kAlphaChannel];
        }
    }
    return out;
}

void read(PaintBase& out, stagekit::GameData& game, const std::filesystem::path& root) {
    out.model = unpaintedModel(game, out.file, out.edit, root);
    out.changes = changesTo(game.archive(out.file.archive), nameOf(out.file));
    Model pictures;
    pictures.textures = out.model.textures;
    out.pictures.add(pictures, {}, kActorAmbient);
    for (stagekit::Texture& texture : out.model.textures) {
        texture.image.clear();
    }
    (void)out.model.writeSkinned();
    PaintTrial trial(out.model, out);
    std::vector<Taken> taken;
    for (std::size_t index = 0; index < out.model.materials.size(); ++index) {
        taken.push_back(trial.take(index));
    }
    out.colors = trial.model();
    showColorsOnly(out.colors, taken);
    out.source = sourceOf(out, taken);
}

}  // namespace

PaintBase readPaintBase(stagekit::GameData& game, const GameFile& file, ModelEdit edit,
                        const std::filesystem::path& root) {
    PaintBase out;
    out.file = file;
    out.edit = std::move(edit);
    out.edit.paint = nullptr;
    out.times = fileTimes(root, out.edit);
    try {
        read(out, game, root);
    } catch (const std::exception& error) {
        out.problem = error.what();
    }
    return out;
}

ActorData paintedActor(const PaintBase& base, const ModelPaint& paint, PaintView view) {
    Model model;
    if (view == PaintView::Model) {
        model = base.model;
        applyPaint(model, paint, base.changes);
        addMarks(model, base.edit);
    } else {
        model = colorsOf(base, paint);
        if (view == PaintView::Alpha) {
            showAlphaAsGrey(model);
        }
    }
    ActorData out = actorOf(kPaintKey, model);
    out.bodies.front().mesh.images = base.pictures.images;
    out.bodies.front().mesh.imageKeys = base.pictures.imageKeys;
    return out;
}

}  // namespace stageforge
