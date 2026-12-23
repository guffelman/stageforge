#include "frameworks/courage_reborn/mod_files.hpp"

#include <format>
#include <nlohmann/json.hpp>

#include "scene/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "utility/replace_file.hpp"
#include "utility/safe_path.hpp"

namespace stageforge::courage {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view kIdPrefix = "Stageforge";

constexpr std::string_view kCall = R"luau(
local function call(script, method, ...)
	if script[method] == nil then
		return
	end
	local ok, problem = pcall(script[method], script, ...)
	if not ok then
		Log.err(MOD_ID, tostring(script.name) .. ":" .. method .. " stopped: " .. tostring(problem))
		script[method] = function() end
	end
end

local function instance(name)
	return setmetatable({ name = name }, { __index = scripts[name] })
end
)luau";

constexpr std::string_view kAttach = R"luau(
local function scriptAt(home)
	local found, nearest = nil, 200
	for _, place in ipairs(placed) do
		local height = math.abs(home.y - place.y)
		if math.abs(home.x - place.x) < 1 and math.abs(home.z - place.z) < 1 and height < nearest then
			found, nearest = place.script, height
		end
	end
	return found
end

local function onCreate(actor)
	if World.current_stage() ~= STAGE then
		return
	end
	local view = Hooks.actorView(actor)
	local name = scriptAt(view.home.pos)
	if name == nil then
		return
	end
	local script = instance(name)
	call(script, "create", actor, view)
	Actors.add_component(actor, MOD_ID, {
		onExecute = function()
			call(script, "execute", actor, view)
		end,
		onDraw = function()
			call(script, "draw", actor, view)
		end,
	})
end
)luau";

constexpr std::string_view kTick = R"luau(
local visit = nil

function M:tick(delta)
	local here = World.current_stage() == STAGE
	if here and not visit then
		visit = instance("stage")
		call(visit, "enter")
	elseif visit and not here then
		call(visit, "leave")
		visit = nil
	end
	if visit then
		call(visit, "tick", delta)
	end
end
)luau";

std::string placeList(const std::vector<Object>& objects) {
    std::string out = "local placed = {\n";
    for (const Object& object : objects) {
        out +=
            std::format("\t{{ script = {}, x = {}, y = {}, z = {} }},\n", luaString(object.script),
                        object.position.x, object.position.y, object.position.z);
    }
    return out + "}\n";
}

std::string scriptList(const std::map<std::string, std::string>& scripts) {
    std::string out = "local scripts = {\n";
    for (const auto& [name, text] : scripts) {
        out +=
            std::format("\t[{}] = require({}),\n", luaString(name), luaString("scripts." + name));
    }
    return out + "}\n";
}

std::string lifecycle(const Mod& mod) {
    std::string out = "\nfunction M:init()\n";
    if (mod.isNew) {
        out += "\tWorld.register_stage(STAGE, { title = " + luaString(mod.title) +
               ", path = \"/res/Stage/\" .. STAGE })\n";
    }
    if (!mod.scripted.empty()) {
        out += "\tHooks.onActorCreate(self, onCreate)\n";
    }
    out += "end\n";
    if (mod.isNew) {
        out += "\nfunction M:shutdown()\n\tWorld.unregister_stage(STAGE)\nend\n";
    }
    return out;
}

bool isOurs(const fs::path& folder, const std::string& id) {
    if (!fs::exists(folder)) {
        return true;
    }
    const fs::path about = folder / "mod.json";
    if (!fs::exists(about)) {
        return false;
    }
    const json in = json::parse(stagekit::readText(about), nullptr, false);
    return in.is_object() && in.value("id", json()) == id;
}

}  // namespace

std::string luaString(const std::string& text) { return json(text).dump(); }

std::string modId(const Mod& mod) { return std::string(kIdPrefix) + mod.stage; }

std::string manifest(const std::string& id, const std::string& name, const std::string& about) {
    const json out{{"id", id},
                   {"name", name},
                   {"type", "luau"},
                   {"entry", "main.luau"},
                   {"version", "0.1.0"},
                   {"hostVersion", "0.3.0"},
                   {"engineVersion", "1.0.0"},
                   {"author", ""},
                   {"desc", about}};
    return out.dump(2) + "\n";
}

std::string mainScript(const Mod& mod) {
    std::string out = "--!nocheck\n";
    if (!mod.scripted.empty()) {
        out += "local Actors = require(\"Courage.Actors\")\n";
        out += "local Hooks = require(\"Courage.Hooks\")\n";
    }
    if (!mod.scripts.empty()) {
        out += "local Log = require(\"Petrichor.Log\")\n";
    }
    if (mod.isNew || !mod.scripts.empty()) {
        out += "local World = require(\"Courage.World\")\n";
    }
    out += "\nlocal MOD_ID = " + luaString(modId(mod)) + "\nlocal STAGE = " + luaString(mod.stage) +
           "\n\nlocal M = mod(MOD_ID)\n";
    if (!mod.scripts.empty()) {
        out += "\n" + scriptList(mod.scripts) + std::string(kCall);
    }
    if (!mod.scripted.empty()) {
        out += "\n" + placeList(mod.scripted) + std::string(kAttach);
    }
    if (mod.scripts.contains(std::string(kStageScript))) {
        out += kTick;
    }
    return out + lifecycle(mod) + "\nreturn M\n";
}

void writeMod(const Mod& mod, const fs::path& folder) {
    if (!isOurs(folder, modId(mod))) {
        stagekit::fail("{} holds something other than this mod", folder.string());
    }
    replaceText(folder / "mod.json",
                manifest(modId(mod), mod.isNew ? mod.title : mod.title + " edit",
                         mod.isNew ? "A stage made in stageforge" : "Changes to " + mod.title));
    fs::remove_all(folder / "assets/overrides");
    fs::remove_all(folder / "scripts");
    for (const auto& [path, data] : mod.overrides) {
        stagekit::writeFile(safePath(folder / "assets/overrides", path), data);
    }
    for (const auto& [name, text] : mod.scripts) {
        stagekit::writeText(scriptFile(folder, name), text);
    }
    stagekit::writeText(folder / "main.luau", mainScript(mod));
}

void installMod(const fs::path& mod, const fs::path& mods) {
    const fs::path manifestFile = mod / "mod.json";
    if (!fs::is_regular_file(manifestFile)) {
        return;
    }
    const auto id = json::parse(stagekit::readText(manifestFile)).at("id").get<std::string>();
    if (id.starts_with(kIdPrefix)) {
        fs::create_directories(mods);
        fs::copy(mod, safePath(mods, id), fs::copy_options::recursive);
    }
}

}  // namespace stageforge::courage
