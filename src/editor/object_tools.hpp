#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "courage/level/stage_light.hpp"
#include "editor/document.hpp"
#include "editor/object_group.hpp"
#include "editor/picker.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"
#include "editor/shapes.hpp"
#include "scene/level.hpp"

namespace stageforge {

class ObjectTools {
public:
    ObjectTools(Document& document, const SceneView& view, const Picker& picker,
                Selection& selection, const Camera& camera)
        : document_(document),
          view_(view),
          picker_(picker),
          selection_(selection),
          camera_(camera) {}

    void aim(std::optional<Ray> ray) { aim_ = ray; }
    void add(Object object);
    void addModel(const std::filesystem::path& file);
    void useBlend(const OwnBlendReady& blend);
    void addPiece(const PieceMade& piece);
    void addProp(const std::string& model);
    void addShape(const Shape& shape);
    void addEffect(unsigned number);
    void addReady(const std::string& name);
    void addExit();
    void addArrival();
    void addWeather();
    void addLight();
    void addLamp();
    void setLight(StageLight light);
    void remove();
    void duplicate();
    void copy();
    void paste();
    [[nodiscard]] bool canPaste() const { return !clipboard_.objects.empty(); }
    void keepPrefab(const std::string& title);
    void addPrefab(const std::string& name);
    void dropToGround();
    void selectAll();
    void setScript(const std::string& name);
    void setScriptValue(const std::string& name, const std::optional<stagekit::OptionValue>& value);
    void setLinks(ObjectId id, std::vector<ScriptLink> links);
    std::filesystem::path newScript(std::string_view text);

private:
    struct Spot {
        float height;
        float away;
    };

    void place(std::vector<Object> objects, const Spot& spot);
    void placeGroup(ObjectGroup group);
    void addRoom(Object room, float height);
    [[nodiscard]] bool placeInWall(std::vector<Object>& objects);
    static void turnTo(std::int16_t heading, std::vector<Object>& objects);
    [[nodiscard]] ObjectGroup selectedGroup() const;
    [[nodiscard]] stagekit::Vec3 inView(float distance, float away) const;
    [[nodiscard]] std::string modelPath(const std::filesystem::path& file) const;
    [[nodiscard]] std::vector<const Object*> chosen() const;
    [[nodiscard]] std::vector<const Object*> replaceable() const;
    [[nodiscard]] std::optional<float> floorBelow(const Object& object) const;
    [[nodiscard]] Object facingView(Object object) const;

    Document& document_;
    const SceneView& view_;
    const Picker& picker_;
    Selection& selection_;
    const Camera& camera_;
    ObjectGroup clipboard_;
    std::optional<Ray> aim_;
};

}  // namespace stageforge
