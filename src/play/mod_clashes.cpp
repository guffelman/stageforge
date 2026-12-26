#include "play/mod_clashes.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

namespace stageforge {
namespace {

struct Claims {
    std::string name;
    std::vector<std::string> held;
};

}  // namespace

std::vector<ModClash> findClashes(const stagekit::IFramework& framework,
                                  const std::vector<NamedMod>& mods) {
    std::vector<ModClash> out;
    std::vector<Claims> before;
    for (const auto& [name, folder] : mods) {
        Claims claims{name, framework.modClaims(folder)};
        std::ranges::sort(claims.held);
        for (const Claims& other : before) {
            std::vector<std::string> shared;
            std::ranges::set_intersection(other.held, claims.held, std::back_inserter(shared));
            if (!shared.empty()) {
                out.push_back({other.name, claims.name, std::move(shared)});
            }
        }
        before.push_back(std::move(claims));
    }
    return out;
}

}  // namespace stageforge
