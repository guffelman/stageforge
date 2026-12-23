#include "frameworks/courage_reborn/start_mod.hpp"

#include <cmath>
#include <format>
#include <numbers>

#include "frameworks/courage_reborn/mod_files.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge::courage {
namespace {

// The game's clock runs from 0 to 360 a day.
constexpr float kDegreesPerHour = 15;
constexpr float kHalfTurn = 32768;
constexpr float kLookHeight = 130;
constexpr float kEyeHeight = 200;
constexpr float kEyeDistance = 400;

constexpr std::string_view kBody = R"luau(
local Events = require("Petrichor.Events")
local Hook = require("Augment.Hook")
local Log = require("Petrichor.Log")
local Mixin = require("Augment.Mixin")
local Native = require("Augment.Native")
local Player = require("Courage.Player")
local World = require("Courage.World")

local RESTART = -2
local FIELD_OF_VIEW = 60
local ARRIVE = "dEvent_manager_c_orderStartDemo"
local SAVE_KNOWN = "_ZN10dSv_info_c10createZoneEi"
local SET_STAGE = "_Z21dComIfGp_setNextStagePKcsaafjiasii"
local SET_TIME = "_Z19dKy_instant_timechgf"

local M = mod(MOD_ID)
local save = nil
local loads = 0
local steps = {}
local step = "title"

local function onLoad()
	loads += 1
end

local function offsetIn(struct, name)
	for _, field in ipairs(Native.fields(struct)) do
		if field.name == name then
			return field.offset
		end
	end
	error(struct .. " has no field " .. name)
end

local function copy(target, point)
	target.x, target.y, target.z = point.x, point.y, point.z
end

local function setCamera()
	local offset = offsetIn("dSv_info_c", "mTurnRestart") + offsetIn("dSv_turnRestart_c", "mCamera")
	for index, point in ipairs({ START.target, START.eye, { x = 0, y = 1, z = 0 } }) do
		local from = offset + (index - 1) * 12
		Mixin.write(save, from, "f32", point.x)
		Mixin.write(save, from + 4, "f32", point.y)
		Mixin.write(save, from + 8, "f32", point.z)
	end
end

local function start()
	local restart = Hook.View("dSv_info_c", save).mTurnRestart
	copy(restart.mPosition, START.position)
	restart.mParam = 0xFF000000 + START.room
	restart.mAngleY = START.angle
	restart.unk18 = START.room
	restart.mCameraFvy = FIELD_OF_VIEW
	setCamera()
	local kinds = { "ptr", "i16", "i8", "i8", "f32", "u32", "i32", "i8", "i16", "i32", "i32" }
	local values = { Mixin.cstr(START.stage), RESTART, START.room, START.version, 0, 0, 1, 0, 0, 1, 0 }
	Mixin.call(SET_STAGE, kinds, values)
end

local function setPoint(point)
	if step == "travel" then
		Hook.View("dComIfG_inf_c", save).play.mStartStage.mPoint = point
	end
end

function steps.title()
	if save == nil or not Player.get_position() then
		return
	end
	loads = 0
	step = "travel"
	local ok, problem = pcall(start)
	if not ok then
		step = "done"
		Log.err(MOD_ID, "cannot start in " .. START.stage .. ": " .. tostring(problem))
	end
end

function steps.travel()
	if loads > 0 and World.current_stage() == START.stage and Player.get_position() then
		step = "done"
		Mixin.call(SET_TIME, { "f32" }, { START.clock })
		Log.info(MOD_ID, "arrived")
	end
end

function steps.done() end

function M:init()
	Events.on("scene_load", onLoad)
	Native.register(SAVE_KNOWN, "before", function(call)
		save = call.self
	end, 0, MOD_ID)
	self:before(ARRIVE, function()
		setPoint(0)
	end)
	self:after(ARRIVE, function()
		setPoint(RESTART)
	end)
end

function M:shutdown()
	Events.off("scene_load", onLoad)
end

function M:tick()
	steps[step]()
end

return M
)luau";

std::string point(const stagekit::Vec3& at) {
    return std::format("{{ x = {}, y = {}, z = {} }}", at.x, at.y, at.z);
}

}  // namespace

std::string startScript(const std::string& stage, const StartPoint& start) {
    const float turn = std::atan2(start.facing.x, start.facing.z) / std::numbers::pi_v<float>;
    // Exactly half a turn is 32768, which has to wrap to -32768.
    const auto angle = static_cast<std::int16_t>(static_cast<int>(turn * kHalfTurn));
    const stagekit::Vec3 target = start.position + stagekit::Vec3{0, kLookHeight, 0};
    const stagekit::Vec3 eye =
        start.position + stagekit::Vec3{0, kEyeHeight, 0} - start.facing * kEyeDistance;
    std::string out =
        std::format("--!nocheck\nlocal MOD_ID = \"{}\"\nlocal START = {{\n", kStartMod);
    out += std::format("\tstage = {},\n\troom = {},\n\tversion = {},\n", luaString(stage),
                       start.room, start.layer);
    out += std::format("\tangle = {},\n\tclock = {},\n", angle, start.hour * kDegreesPerHour);
    out += std::format("\tposition = {},\n\ttarget = {},\n\teye = {},\n}}\n", point(start.position),
                       point(target), point(eye));
    return out + std::string(kBody);
}

void writeStartMod(const std::string& stage, const StartPoint& start,
                   const std::filesystem::path& mods) {
    const std::filesystem::path folder = mods / kStartMod;
    const std::string id(kStartMod);
    stagekit::writeText(folder / "main.luau", startScript(stage, start));
    stagekit::writeText(folder / "mod.json",
                        manifest(id, id, "Starts the game where the editor is looking"));
}

}  // namespace stageforge::courage
