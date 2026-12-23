#pragma once

#include <string_view>

namespace stageforge::courage {

inline constexpr std::string_view kActorTemplate =
    R"luau(-- actor is the raw pointer for the Courage API, view reads and writes its fields.
local Script = {}

-- Runs once, when the game has created the actor.
function Script:create(actor, view)
	self.time = 0
end

-- Runs every frame, after the actor's own code.
function Script:execute(actor, view)
	self.time += 1
end

function Script:draw(actor, view)
end

return Script
)luau";

inline constexpr std::string_view kStageTemplate = R"luau(local Stage = {}

-- Runs when the player arrives in this stage.
function Stage:enter()
end

-- Runs every frame while the player is here. delta is in seconds.
function Stage:tick(delta)
end

function Stage:leave()
end

return Stage
)luau";

}  // namespace stageforge::courage
