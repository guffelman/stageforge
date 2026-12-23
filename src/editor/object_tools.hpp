#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "editor/document.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"

namespace stageforge {

class ObjectTools {
public:
    ObjectTools(Document& document, const SceneView& view, Selection& selection,
                const Camera& camera)
        : document_(document), view_(view), selection_(selection), camera_(camera) {}

    void add(Object object);
    void addModel(const std::filesystem::path& file);
    void addExit();
    void addArrival();
    void remove();
    void duplicate();
    void copy();
    void paste();
    void dropToGround();
    void setScript(const std::string& name);
    std::filesystem::path newScript(std::string_view text);

private:
    [[nodiscard]] const Object* movable() const;
    [[nodiscard]] std::optional<float> floorBelow(const Object& object) const;
    [[nodiscard]] Object facingView(Object object) const;

    Document& document_;
    const SceneView& view_;
    Selection& selection_;
    const Camera& camera_;
    std::optional<Object> clipboard_;
};

}  // namespace stageforge
