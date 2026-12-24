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
    void showAdded(const AddedModels& added);
    void showSky(const std::shared_ptr<const CustomSky>& sky);
    void showModel(const std::shared_ptr<const CustomModel>& model);

    Viewport& viewport_;
    std::map<std::string, std::shared_ptr<const CustomModel>> models_;
    std::shared_ptr<const CustomSky> sky_;
};

}  // namespace stageforge
