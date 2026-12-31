#pragma once

#include <functional>

#include "stagekit/plugin/worlds.hpp"

namespace stageforge {

using Finish = std::function<void()>;
using Errand = std::function<Finish(const stagekit::IWorlds&)>;

class IErrands {
public:
    virtual ~IErrands() = default;

    virtual void later(Errand errand) = 0;
    virtual void whenIdle(Errand errand) = 0;
};

}  // namespace stageforge
