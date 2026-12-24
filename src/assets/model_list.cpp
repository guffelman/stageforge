#include "assets/model_list.hpp"

namespace stageforge {
namespace {

bool isAsset(const std::string& name, stagekit::ByteView data) {
    const stagekit::Reader in(data);
    return in.hasMagic("J3D2bmd3") || in.hasMagic("J3D2bdl4") || name.ends_with(".bti");
}

}  // namespace

std::optional<std::vector<GameFile>> modelCatalogue(stagekit::Disc& disc,
                                                    const std::function<bool()>& stopped) {
    std::vector<GameFile> out;
    for (const std::string& path : disc.files()) {
        if (!path.ends_with(".arc")) {
            continue;
        }
        if (stopped()) {
            return std::nullopt;
        }
        const stagekit::Archive archive = disc.archive(path);
        for (const auto& [folder, files] : archive.folders()) {
            for (const auto& [name, data] : files) {
                if (isAsset(name, data)) {
                    out.push_back({path, folder + "/" + name});
                }
            }
        }
    }
    return out;
}

}  // namespace stageforge
