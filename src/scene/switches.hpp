#pragma once

#include <map>
#include <optional>
#include <string_view>
#include <vector>

#include "scene/level.hpp"

namespace stageforge {

struct SwitchLink {
    ObjectId source = 0;
    ObjectId target = 0;
};

class SwitchBoard {
public:
    explicit SwitchBoard(const Scene& scene);

    [[nodiscard]] std::vector<ObjectId> sources(const Object& target) const;
    [[nodiscard]] std::vector<SwitchLink> links() const;
    [[nodiscard]] Change connect(Scene& scene, const Object& target,
                                 const std::vector<ObjectId>& ids) const;

private:
    struct Key {
        unsigned number = 0;
        std::optional<std::size_t> file;
        auto operator<=>(const Key&) const = default;
    };
    using Edited = std::map<ObjectId, Object>;
    using Users = std::map<Key, std::vector<const Object*>>;

    [[nodiscard]] static Key keyOf(unsigned number, const Object& object);
    [[nodiscard]] static std::vector<const Object*> find(const Users& users, const Key& key);
    [[nodiscard]] std::vector<const Object*> sourcesOf(const Object& target) const;
    [[nodiscard]] const Object* groupOf(const Object& target) const;
    void requireFree(const Object& source) const;
    void moveSource(const Object& source, unsigned number, Edited& edited) const;
    [[nodiscard]] unsigned openWithOne(const Object& source, unsigned free, Edited& edited) const;
    [[nodiscard]] unsigned openWithAll(const Object& target,
                                       const std::vector<const Object*>& sources, unsigned free,
                                       Object group, Edited& edited) const;

    Users triggers_;
    Users waits_;
    std::vector<const Object*> groups_;
};

[[nodiscard]] bool canWait(const Object& object);
[[nodiscard]] bool canTrigger(const Object& object);
void renumber(std::vector<Object>& added, const Scene& scene);

}  // namespace stageforge
