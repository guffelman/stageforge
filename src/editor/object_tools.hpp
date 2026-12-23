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
    void remove();
    void duplicate();
    void copy();
    void paste();
    void dropToGround();
    void setScript(const std::string& name);
    std::filesystem::path newScript(std::string_view text);

private:
    Document& document_;
    const SceneView& view_;
    Selection& selection_;
    const Camera& camera_;
    std::optional<Object> clipboard_;
};

}  // namespace stageforge
