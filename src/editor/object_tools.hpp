#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "editor/document.hpp"
#include "editor/picker.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"
#include "editor/shapes.hpp"
#include "scene/stage_light.hpp"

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

    void add(Object object);
    void addModel(const std::filesystem::path& file);
    void addPiece(const PieceMade& piece);
    void addShape(const Shape& shape);
    void addExit();
    void addArrival();
    void addWeather();
    void addLight();
    void setLight(StageLight light);
    void remove();
    void duplicate();
    void copy();
    void paste();
    [[nodiscard]] bool canPaste() const { return !clipboard_.empty(); }
    void dropToGround();
    void selectAll();
    void setScript(const std::string& name);
    std::filesystem::path newScript(std::string_view text);

private:
    struct Spot {
        float height;
        float away;
    };

    void place(std::vector<Object> objects, const Spot& spot);
    [[nodiscard]] stagekit::Vec3 inView(float distance, float away) const;
    [[nodiscard]] std::string modelPath(const std::filesystem::path& file) const;
    [[nodiscard]] std::vector<const Object*> movable() const;
    [[nodiscard]] std::vector<const Object*> replaceable() const;
    [[nodiscard]] std::optional<float> floorBelow(const Object& object) const;
    [[nodiscard]] Object facingView(Object object) const;

    Document& document_;
    const SceneView& view_;
    const Picker& picker_;
    Selection& selection_;
    const Camera& camera_;
    std::vector<Object> clipboard_;
};

}  // namespace stageforge
