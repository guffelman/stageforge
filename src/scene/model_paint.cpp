#include "scene/model_paint.hpp"

#include <charconv>
#include <format>
#include <nlohmann/json.hpp>
#include <string>

#include "stagekit/utility/base64.hpp"
#include "stagekit/utility/bytes.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr std::size_t kCornerSize = 9;
constexpr int kHex = 16;
constexpr int kFirstVersion = 1;

std::uint64_t readShape(const std::string& text) {
    std::uint64_t out = 0;
    const char* const end = text.data() + text.size();
    if (std::from_chars(text.data(), end, out, kHex).ptr != end) {
        stagekit::fail("{} is not the mark of a shape", text);
    }
    return out;
}

stagekit::Bytes readRecords(const json& in, std::string_view name, std::size_t size) {
    stagekit::Bytes out = stagekit::decodeBase64(in.at(name).get<std::string>());
    if (out.size() % size != 0) {
        stagekit::fail("the paint on a model is damaged, its {} are cut short", name);
    }
    return out;
}

}  // namespace

void checkFits(const ModelPaint& paint, std::uint64_t shape) {
    if (paint.version != kPaintVersion) {
        stagekit::fail(
            "this model was painted with another version of Stageforge, and its paint cannot be "
            "used here. Take the paint off and paint it again");
    }
    if (paint.shape != shape) {
        stagekit::fail(
            "the shape changed since it was painted, so the paint does not fit. Take the paint "
            "off, or bring the old shape back");
    }
}

json paintToJson(const ModelPaint& paint) {
    stagekit::Writer splits;
    for (const std::uint32_t split : paint.splits) {
        splits.put<std::uint32_t>(split);
    }
    stagekit::Writer corners;
    for (const auto& [corner, parts, color] : paint.corners) {
        corners.put<std::uint32_t>(corner);
        corners.put<std::uint8_t>(parts);
        corners.putBytes(color);
    }
    return {{"version", paint.version},
            {"shape", std::format("{:016x}", paint.shape)},
            {"splits", stagekit::encodeBase64(splits.view())},
            {"corners", stagekit::encodeBase64(corners.view())}};
}

ModelPaint readPaint(const json& in) {
    ModelPaint out{.version = in.value("version", kFirstVersion),
                   .shape = readShape(in.at("shape").get<std::string>())};
    const stagekit::Bytes splits = readRecords(in, "splits", sizeof(std::uint32_t));
    const stagekit::Reader split(splits);
    for (std::size_t at = 0; at < splits.size(); at += sizeof(std::uint32_t)) {
        out.splits.push_back(split.at<std::uint32_t>(at));
    }
    const stagekit::Bytes corners = readRecords(in, "corners", kCornerSize);
    const stagekit::Reader corner(corners);
    for (std::size_t at = 0; at < corners.size(); at += kCornerSize) {
        PaintedCorner& painted =
            out.corners.emplace_back(corner.at<std::uint32_t>(at), corner.at<std::uint8_t>(at + 4));
        for (std::size_t channel = 0; channel < painted.color.size(); ++channel) {
            painted.color[channel] = corner.at<std::uint8_t>(at + 5 + channel);
        }
    }
    return out;
}

}  // namespace stageforge
