#pragma once

#include <map>
#include <memory>
#include <string>

#include "assets/load_events.hpp"
#include "render/viewport.hpp"

namespace stageforge {

class StageDisplay {
public:
    explicit StageDisplay(Viewport& viewport) : viewport_(viewport) {}

    void show(const LoadEvent& event);

private:
    void showStage(const StageBuilt& built);
    void showAdded(const AddedPreview& added);
    void showSky(const std::shared_ptr<const SkyData>& sky);
    void showModel(const std::shared_ptr<const ModelPreview>& model);

    Viewport& viewport_;
    std::map<std::string, std::shared_ptr<const ModelPreview>> models_;
    std::shared_ptr<const SkyData> sky_;
};

}  // namespace stageforge
