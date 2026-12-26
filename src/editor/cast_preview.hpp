#pragma once

#include <map>
#include <optional>
#include <string>

#include "assets/actor_models.hpp"
#include "editor/animations.hpp"
#include "editor/scene_view.hpp"
#include "stagekit/stage/cutscene.hpp"

namespace stageforge {

[[nodiscard]] const Object* findCast(const Scene& scene, const stagekit::CastPart& part);

class CastPreview {
public:
    CastPreview(const Scene& scene, SceneView& view, const ActorModels& models,
                Animations& animations)
        : scene_(scene), view_(view), models_(models), animations_(animations) {}

    void begin(const stagekit::Shot& shot);
    void update(float seconds);
    void stop();

private:
    struct Role {
        SceneView::StandIn seen;
        std::optional<stagekit::Vec3> goal;
        float pace = 0;
        std::string playing;
    };

    void begin(const stagekit::CastPart& part, const Object& object);
    void playUsual(Role& role);
    void show();

    const Scene& scene_;
    SceneView& view_;
    const ActorModels& models_;
    Animations& animations_;
    std::map<ObjectId, Role> roles_;
};

}  // namespace stageforge
