#include "world/map_space.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

bool isOffered(unsigned gigabytes) {
    return std::ranges::find(kMapSpaces, gigabytes) != kMapSpaces.end();
}

}  // namespace

void MapSpace::open(std::filesystem::path file) {
    file_ = std::move(file);
    gigabytes_ = kFittingSpace;
    if (std::filesystem::exists(file_)) {
        const json in = json::parse(stagekit::readText(file_), nullptr, false);
        const auto kept = in.is_object() ? in.value("gigabytes", kFittingSpace) : kFittingSpace;
        gigabytes_ = isOffered(kept) ? kept : kFittingSpace;
    }
}

void MapSpace::choose(unsigned gigabytes) {
    if (!isOffered(gigabytes)) {
        stagekit::fail("the world map cannot be given {} GB", gigabytes);
    }
    gigabytes_ = gigabytes;
    stagekit::replaceText(file_, json{{"gigabytes", gigabytes_}}.dump(2) + "\n");
}

std::size_t MapSpace::bytes(std::size_t fitting) const {
    return gigabytes_ == kFittingSpace ? fitting : std::size_t{gigabytes_} << 30U;
}

}  // namespace stageforge
