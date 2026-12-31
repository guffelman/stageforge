#pragma once

#include <optional>
#include <string>
#include <vector>

#include "stagekit/plugin/world_markers.hpp"
#include "world/errands.hpp"

namespace stageforge {

template <typename T>
struct MarkerText {
    std::string id;
    bool isReading = true;
    std::string problem;
    T content;
};

class MarkerDetails {
public:
    using Sections = MarkerText<std::vector<stagekit::DetailSection>>;
    using Script = MarkerText<stagekit::ScriptText>;

    explicit MarkerDetails(IErrands& errands) : errands_(errands) {}

    void show(const std::string* marker);
    void openScript(const std::string& id);
    void closeScript();
    void close();

    [[nodiscard]] const std::optional<Sections>& sections() const { return sections_; }
    [[nodiscard]] const std::optional<Script>& script() const { return script_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    template <typename T, typename Read>
    void read(std::optional<MarkerText<T>>& into, const std::string& id, Read read);

    IErrands& errands_;
    std::optional<Sections> sections_;
    std::optional<Script> script_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
