#include "assets/picture_span.hpp"

#include <cmath>

#include "scene/place.hpp"

namespace stageforge {

float spanOf(const stagekit::AssetMesh& mesh, const stagekit::Matrix& place, std::size_t uvSet) {
    double area = 0;
    double spans = 0;
    for (std::size_t first = 0; first + 2 < mesh.triangles.size(); first += 3) {
        const stagekit::Vertex& a = mesh.vertices.at(mesh.triangles[first]);
        const stagekit::Vertex& b = mesh.vertices.at(mesh.triangles[first + 1]);
        const stagekit::Vertex& c = mesh.vertices.at(mesh.triangles[first + 2]);
        const auto side = [&](const stagekit::Vertex& to) {
            return place.direction(to.position - a.position) * kUnitsPerMeter;
        };
        const auto& from = a.uvs[uvSet];
        const float uvArea = std::fabs((b.uvs[uvSet].u - from.u) * (c.uvs[uvSet].v - from.v) -
                                       (c.uvs[uvSet].u - from.u) * (b.uvs[uvSet].v - from.v));
        const float faceArea = stagekit::length(stagekit::cross(side(b), side(c)));
        if (uvArea > 0 && std::isfinite(uvArea)) {
            area += faceArea;
            spans += faceArea * std::sqrt(faceArea / uvArea);
        }
    }
    return area > 0 ? static_cast<float>(spans / area) : 0;
}

}  // namespace stageforge
