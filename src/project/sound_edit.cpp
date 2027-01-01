#include "project/sound_edit.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <nlohmann/json.hpp>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr int kVersion = 1;

std::size_t frameAt(const stagekit::Sound& sound, double seconds) {
    const auto frame = static_cast<std::size_t>(std::llround(std::max(0.0, seconds) * sound.rate));
    return std::min(frame, sound.frames());
}

double gainAt(double seconds, double length, const SoundEdit& edit) {
    double gain = edit.volume;
    if (seconds < edit.fadeIn) {
        gain *= seconds / edit.fadeIn;
    }
    if (const double left = length - seconds; !edit.loops && left < edit.fadeOut) {
        gain *= left / edit.fadeOut;
    }
    return gain;
}

std::string soundName(const std::string& name) {
    if (name.starts_with(kGameSounds) && !gameSoundOf(name)) {
        stagekit::fail("{} is not a sound of the game", name);
    }
    return stagekit::projectPath(name);
}

}  // namespace

bool isMusic(std::string_view name) {
    return !name.starts_with(kGameSounds) && !name.starts_with(kOwnSounds);
}

std::optional<std::uint32_t> gameSoundOf(std::string_view name) {
    if (!name.starts_with(kGameSounds)) {
        return std::nullopt;
    }
    std::uint32_t number = 0;
    const char* end = name.data() + name.size();
    const auto [last, problem] = std::from_chars(name.data() + kGameSounds.size(), end, number);
    return problem == std::errc() && last == end ? std::optional(number) : std::nullopt;
}

SoundEdit editOf(const stagekit::Sound& sound) {
    SoundEdit out;
    if (sound.loop) {
        out.loops = true;
        out.loopFrom = static_cast<double>(sound.loop->start) / sound.rate;
        if (sound.loop->end < sound.frames()) {
            out.to = static_cast<double>(sound.loop->end) / sound.rate;
        }
    }
    return out;
}

stagekit::Sound applyEdit(const stagekit::Sound& sound, const SoundEdit& edit) {
    const std::size_t first = frameAt(sound, edit.from);
    const std::size_t end = edit.to > 0 ? frameAt(sound, edit.to) : sound.frames();
    if (first >= end) {
        stagekit::fail("nothing is left between the start and the end");
    }
    const auto at = [&](std::size_t frame) {
        return sound.samples.begin() + static_cast<std::ptrdiff_t>(frame * sound.channels);
    };
    stagekit::Sound out{sound.rate, sound.channels, {at(first), at(end)}, {}};
    if (edit.loops) {
        const std::size_t start = std::max(frameAt(sound, edit.loopFrom), first);
        out.loop = stagekit::SoundLoop{start < end ? start - first : 0, end - first};
    }
    if (edit.volume == 1 && edit.fadeIn == 0 && edit.fadeOut == 0) {
        return out;
    }
    const double length = static_cast<double>(out.frames()) / out.rate;
    for (std::size_t index = 0; index < out.samples.size(); ++index) {
        const double seconds = static_cast<double>(index / out.channels) / out.rate;
        const double value = out.samples[index] * gainAt(seconds, length, edit);
        out.samples[index] = static_cast<std::int16_t>(std::clamp(value, -32768.0, 32767.0));
    }
    return out;
}

SoundEdits readSoundEdits(const std::filesystem::path& file) {
    SoundEdits out;
    if (!std::filesystem::exists(file)) {
        return out;
    }
    try {
        const json in = stagekit::parseJson(stagekit::readText(file));
        if (in.at("version").get<int>() > kVersion) {
            stagekit::fail("{} was saved by a newer stageforge, update to open it", file.string());
        }
        for (const auto& [name, sound] : in.at("sounds").items()) {
            SoundEdit& edit = out[soundName(name)];
            if (const auto source = sound.at("source").get<std::string>(); !source.empty()) {
                edit.source = stagekit::projectPath(source);
            }
            for (const auto& [key, number] : kSoundNumbers) {
                edit.*number = sound.at(key).get<double>();
            }
            edit.volume = std::clamp(edit.volume, 0.0, kLoudest);
            edit.loops = sound.at("loops").get<bool>();
        }
    } catch (const json::exception& error) {
        stagekit::fail("{} is damaged and was left as it is: {}", file.string(), error.what());
    }
    return out;
}

void writeSoundEdits(const std::filesystem::path& file, const SoundEdits& edits) {
    json sounds = json::object();
    for (const auto& [name, edit] : edits) {
        json& sound = sounds[name] = {{"source", edit.source}, {"loops", edit.loops}};
        for (const auto& [key, number] : kSoundNumbers) {
            sound[key] = edit.*number;
        }
    }
    stagekit::replaceText(
        file, json{{"version", kVersion}, {"sounds", std::move(sounds)}}.dump(2) + "\n");
}

}  // namespace stageforge
