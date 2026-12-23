#include "platform/menu_bar.hpp"

// clang-format off
#include <windows.h>
#include <commctrl.h>
// clang-format on

#include <utility>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

constexpr UINT_PTR kSubclass = 1;
constexpr UINT kFirstCommand = 1000;

std::wstring toWide(const std::string& text) {
    const int size =
        MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring out(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), size);
    return out;
}

class WindowsMenuBar final : public IMenuBar {
public:
    WindowsMenuBar(HWND window, const std::vector<Menu>& menus, Run run)
        : window_(window), bar_(CreateMenu()), run_(std::move(run)) {
        for (const Menu& menu : menus) {
            add(menu);
        }
        if (SetWindowSubclass(window_, &WindowsMenuBar::receive, kSubclass,
                              reinterpret_cast<DWORD_PTR>(this)) == FALSE ||
            SetMenu(window_, bar_) == FALSE) {
            stagekit::fail("Windows could not add the menu bar");
        }
    }

    ~WindowsMenuBar() override {
        RemoveWindowSubclass(window_, &WindowsMenuBar::receive, kSubclass);
        SetMenu(window_, nullptr);
        DestroyMenu(bar_);
    }

private:
    void add(const Menu& menu) {
        HMENU shown = CreatePopupMenu();
        for (const MenuItem& item : menu.items) {
            if (item.isLine()) {
                AppendMenuW(shown, MF_SEPARATOR, 0, nullptr);
                continue;
            }
            const std::string keys = item.shortcut ? "\t" + item.shortcut->text() : "";
            AppendMenuW(shown, MF_STRING, kFirstCommand + items_.size(),
                        toWide(item.title + keys).c_str());
            items_.push_back(item);
        }
        AppendMenuW(bar_, MF_POPUP, reinterpret_cast<UINT_PTR>(shown), toWide(menu.title).c_str());
    }

    void refresh(HMENU shown) const {
        for (int at = 0; at < GetMenuItemCount(shown); ++at) {
            const UINT id = GetMenuItemID(shown, at);
            if (const MenuItem* item = find(id)) {
                EnableMenuItem(shown, id, item->isEnabled() ? MF_ENABLED : MF_GRAYED);
                CheckMenuItem(shown, id, item->isChecked() ? MF_CHECKED : MF_UNCHECKED);
            }
        }
    }

    [[nodiscard]] const MenuItem* find(UINT id) const {
        const std::size_t index = id - kFirstCommand;
        return id >= kFirstCommand && index < items_.size() ? &items_[index] : nullptr;
    }

    static LRESULT CALLBACK receive(HWND window, UINT message, WPARAM first, LPARAM second,
                                    UINT_PTR, DWORD_PTR data) {
        const auto* bar = reinterpret_cast<const WindowsMenuBar*>(data);
        if (message == WM_INITMENUPOPUP) {
            bar->refresh(reinterpret_cast<HMENU>(first));
        } else if (message == WM_COMMAND) {
            if (const MenuItem* item = bar->find(LOWORD(first))) {
                bar->run_(*item);
                return 0;
            }
        }
        return DefSubclassProc(window, message, first, second);
    }

    HWND window_;
    HMENU bar_;
    Run run_;
    std::vector<MenuItem> items_;
};

}  // namespace

std::unique_ptr<IMenuBar> makeMenuBar(SDL_Window* window, const std::vector<Menu>& menus,
                                      IMenuBar::Run run) {
    const SDL_PropertiesID properties = SDL_GetWindowProperties(window);
    auto* handle = static_cast<HWND>(
        SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
    return std::make_unique<WindowsMenuBar>(handle, menus, std::move(run));
}

}  // namespace stageforge
