#include "ui/desktop.hpp"

#include <SDL3/SDL_clipboard.h>
#include <SDL3/SDL_locale.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace stageforge {
namespace {

#ifdef __linux__
constexpr bool kHasSelection = true;
#else
constexpr bool kHasSelection = false;
#endif

using Text = std::unique_ptr<char, decltype(&SDL_free)>;

std::string languageTag(const SDL_Locale& locale) {
    std::string tag = locale.language;
    if (locale.country != nullptr) {
        tag += std::string("-") + locale.country;
    }
    return tag;
}

auto writer(bool (*write)(const char*)) {
    return [write](std::string_view text) { return write(std::string(text).c_str()); };
}

auto reader(bool (*has)(), char* (*read)()) {
    return [has, read](const creact::Host::ClipboardReadDone& done) {
        const Text text(has() ? read() : nullptr, &SDL_free);
        done(text != nullptr ? std::optional<std::string>(text.get()) : std::nullopt);
    };
}

}  // namespace

void readLanguages(creact::PlatformConventions& conventions) {
    int count = 0;
    const std::unique_ptr<SDL_Locale*, decltype(&SDL_free)> locales(SDL_GetPreferredLocales(&count),
                                                                    &SDL_free);
    for (int index = 0; index < count; ++index) {
        conventions.languages.push_back(languageTag(*locales.get()[index]));
    }
    if (count > 0) {
        conventions.locale = conventions.languages.front();
    }
}

void connectClipboard(creact::Host& host) {
    host.setClipboard(writer(SDL_SetClipboardText),
                      reader(SDL_HasClipboardText, SDL_GetClipboardText));
    if (kHasSelection) {
        host.setPrimarySelection(writer(SDL_SetPrimarySelectionText),
                                 reader(SDL_HasPrimarySelectionText, SDL_GetPrimarySelectionText));
    }
}

}  // namespace stageforge
