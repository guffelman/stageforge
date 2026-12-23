#include "platform/menu_bar.hpp"

#import <Cocoa/Cocoa.h>

#include <utility>

using stageforge::IMenuBar;
using stageforge::Menu;
using stageforge::MenuItem;
using stageforge::Shortcut;

namespace {

NSString* toText(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }

NSString* keyOf(const Shortcut& shortcut) {
    unichar key = static_cast<unichar>(shortcut.key);
    if (shortcut.key == SDLK_DELETE) {
        key = NSBackspaceCharacter;
    } else if (shortcut.key == SDLK_F5) {
        key = NSF5FunctionKey;
    }
    return [NSString stringWithCharacters:&key length:1];
}

NSEventModifierFlags modifiersOf(const Shortcut& shortcut) {
    return (shortcut.command ? NSEventModifierFlagCommand : 0) |
           (shortcut.shift ? NSEventModifierFlagShift : 0);
}

}  // namespace

@interface KeylessMenu : NSMenu
@end

@implementation KeylessMenu

- (BOOL)performKeyEquivalent:(NSEvent*)event {
    return NO;
}

@end

@interface StageforgeMenu : NSObject <NSMenuDelegate>
- (instancetype)initWithMenu:(const Menu&)menu run:(IMenuBar::Run)run;
- (NSMenuItem*)item;
@end

@implementation StageforgeMenu {
    Menu _menu;
    IMenuBar::Run _run;
    NSMenuItem* _item;
}

- (instancetype)initWithMenu:(const Menu&)menu run:(IMenuBar::Run)run {
    self = [super init];
    if (self != nil) {
        _menu = menu;
        _run = std::move(run);
        [self build];
    }
    return self;
}

- (NSMenuItem*)item {
    return _item;
}

- (void)build {
    NSMenu* shown = [[KeylessMenu alloc] initWithTitle:toText(_menu.title)];
    shown.autoenablesItems = NO;
    shown.delegate = self;
    for (std::size_t index = 0; index < _menu.items.size(); ++index) {
        const MenuItem& source = _menu.items[index];
        if (source.isLine()) {
            [shown addItem:[NSMenuItem separatorItem]];
            continue;
        }
        NSMenuItem* added = [shown addItemWithTitle:toText(source.title)
                                             action:@selector(choose:)
                                      keyEquivalent:@""];
        added.target = self;
        added.tag = static_cast<NSInteger>(index);
        if (source.shortcut) {
            added.keyEquivalent = keyOf(*source.shortcut);
            added.keyEquivalentModifierMask = modifiersOf(*source.shortcut);
        }
    }
    _item = [[NSMenuItem alloc] initWithTitle:toText(_menu.title) action:nil keyEquivalent:@""];
    _item.submenu = shown;
}

- (void)menuNeedsUpdate:(NSMenu*)shown {
    for (NSMenuItem* entry in shown.itemArray) {
        if (entry.separatorItem) {
            continue;
        }
        const MenuItem& source = _menu.items[static_cast<std::size_t>(entry.tag)];
        entry.enabled = source.isEnabled();
        entry.state = source.isChecked() ? NSControlStateValueOn : NSControlStateValueOff;
    }
}

- (void)choose:(NSMenuItem*)sender {
    _run(_menu.items[static_cast<std::size_t>(sender.tag)]);
}

@end

namespace stageforge {
namespace {

class MacMenuBar final : public IMenuBar {
public:
    MacMenuBar(const std::vector<Menu>& menus, const Run& run) : menus_([NSMutableArray array]) {
        NSMenu* bar = NSApp.mainMenu;
        NSInteger place = 1;
        for (const Menu& menu : menus) {
            StageforgeMenu* added = [[StageforgeMenu alloc] initWithMenu:menu run:run];
            [menus_ addObject:added];
            [bar insertItem:added.item atIndex:place++];
        }
    }

    ~MacMenuBar() override {
        for (StageforgeMenu* menu in menus_) {
            [NSApp.mainMenu removeItem:menu.item];
        }
    }

private:
    NSMutableArray<StageforgeMenu*>* menus_;
};

}  // namespace

std::unique_ptr<IMenuBar> makeMenuBar(SDL_Window*, const std::vector<Menu>& menus,
                                      IMenuBar::Run run) {
    if (NSApp.mainMenu == nil) {
        return nullptr;
    }
    return std::make_unique<MacMenuBar>(menus, run);
}

}  // namespace stageforge
