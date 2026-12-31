#include "scene/view_quality.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <utility>

#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

std::optional<Quality> qualityNamed(std::string_view name) {
    const auto found = std::ranges::find(kQualitySteps, name, &QualityStep::name);
    return found != kQualitySteps.end()
               ? std::optional(static_cast<Quality>(found - kQualitySteps.begin()))
               : std::nullopt;
}

bool isScale(int percent) { return percent >= kLeastScale && percent <= kMostScale; }

}  // namespace

Quality readQuality(std::string_view name) {
    if (const auto quality = qualityNamed(name)) {
        return *quality;
    }
    throw std::invalid_argument("quality");
}

int readScale(int percent) {
    if (!isScale(percent)) {
        throw std::out_of_range("scale");
    }
    return percent;
}

ViewQuality::ViewQuality(std::filesystem::path file) : file_(std::move(file)) {
    if (!std::filesystem::exists(file_)) {
        return;
    }
    const json in =
        stagekit::parseJson(stagekit::readText(file_), stagekit::DamagedJson::IsDiscarded);
    if (!in.is_object()) {
        return;
    }
    if (const auto name = in.find("quality"); name != in.end() && name->is_string()) {
        quality_ = qualityNamed(name->get<std::string>()).value_or(kUsualQuality);
    }
    if (const auto scale = in.find("scale"); scale != in.end() && scale->is_number_integer()) {
        const int percent = scale->get<int>();
        scale_ = isScale(percent) ? std::optional(percent) : std::nullopt;
    }
}

void ViewQuality::choose(Quality quality) {
    quality_ = quality;
    save();
}

void ViewQuality::setScale(std::optional<int> percent) {
    scale_ = percent;
    save();
}

void ViewQuality::use(std::optional<Quality> quality, std::optional<int> percent) {
    quality_ = quality.value_or(quality_);
    scale_ = quality ? percent : (percent ? percent : scale_);
}

void ViewQuality::save() const {
    json out{{"quality", step().name}};
    if (scale_) {
        out["scale"] = *scale_;
    }
    stagekit::replaceText(file_, out.dump(2) + "\n");
}

}  // namespace stageforge
