#include "assets/sound_build.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <utility>

#include "stagekit/import/sound.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

using stagekit::kStreamFolder;
using stagekit::Sound;

constexpr std::string_view kStreamType = ".ast";
constexpr std::size_t kPeaks = 600;
constexpr double kFullScale = 32768;
constexpr double kEvenLoudness = 0.12;
constexpr double kQuietShare = 0.05;

std::vector<std::uint8_t> peaksOf(const Sound& sound) {
    std::vector<std::uint8_t> out(kPeaks);
    const std::size_t size = sound.samples.size();
    for (std::size_t index = 0; index < kPeaks; ++index) {
        int highest = 0;
        for (std::size_t at = size * index / kPeaks; at < size * (index + 1) / kPeaks; ++at) {
            highest = std::max(highest, std::abs(static_cast<int>(sound.samples[at])));
        }
        out[index] = static_cast<std::uint8_t>(highest * 100 / 32768);
    }
    return out;
}

double evenVolumeOf(const Sound& sound) {
    double peak = 1;
    for (const std::int16_t sample : sound.samples) {
        peak = std::max(peak, std::abs(static_cast<double>(sample)));
    }
    double sum = 0;
    double count = 1;
    for (const std::int16_t sample : sound.samples) {
        if (std::abs(static_cast<double>(sample)) > peak * kQuietShare) {
            sum += static_cast<double>(sample) * sample;
            ++count;
        }
    }
    const double loudness = std::sqrt(sum / count);
    return std::min(
        {kEvenLoudness * kFullScale / std::max(loudness, 1.0), kFullScale / peak, kLoudest});
}

void make(SoundMade& out, Sound source, stagekit::Bytes (*write)(const Sound&)) {
    try {
        if (out.edit && !out.edit->source.empty()) {
            source = stagekit::readSound(out.project / out.edit->source);
        }
        out.seconds = source.seconds();
        out.peaks = peaksOf(source);
        out.evenVolume = evenVolumeOf(source);
        out.result = std::make_shared<Sound>(applyEdit(source, out.edit.value_or(out.usual)));
        if (out.edit) {
            out.file = write(*out.result);
        }
    } catch (const std::exception& error) {
        out.problem = error.what();
    }
}

}  // namespace

std::vector<std::string> musicOf(const stagekit::Disc& disc) {
    std::vector<std::string> out;
    for (const std::string& file : disc.files()) {
        if (file.starts_with(kStreamFolder) && file.ends_with(kStreamType)) {
            out.push_back(file.substr(kStreamFolder.size(),
                                      file.size() - kStreamFolder.size() - kStreamType.size()));
        }
    }
    return out;
}

std::string musicPath(const std::string& name) {
    return std::format("{}{}{}", kStreamFolder, name, kStreamType);
}

SoundMade makeMusic(stagekit::Disc& disc, const std::string& name,
                    const std::optional<SoundEdit>& edit, const std::filesystem::path& root) {
    Sound source = stagekit::readStream(disc.read(musicPath(name)));
    SoundMade out{.project = root, .name = name, .edit = edit, .usual = editOf(source)};
    make(out, std::move(source), stagekit::writeStream);
    return out;
}

SoundMade makeSound(const std::string& name, const std::optional<SoundEdit>& edit,
                    const std::filesystem::path& root) {
    SoundMade out{.project = root, .name = name, .edit = edit};
    if (edit) {
        make(out, {}, stagekit::writeWave);
    }
    return out;
}

void writeMusic(stagekit::Disc& disc, const std::string& name,
                const std::filesystem::path& target) {
    stagekit::writeFile(target,
                        stagekit::writeWave(stagekit::readStream(disc.read(musicPath(name)))));
}

}  // namespace stageforge
