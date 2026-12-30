// Device integration check on macOS. Deliver local NSEvents only to the
// application under test. Save slots live in a new temporary directory.
#import <Cocoa/Cocoa.h>
#include "persistence/save.h"
#include "app/options.h"
#include "simulation/game.h"
#include <vortex/platform/sdl_presentation.h>
#include <set>
#include <map>
#include <SDL3/SDL.h>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {
void postKey(unsigned short code, NSString* chars, bool down) {
    auto* window = NSApp.keyWindow;
    if (!window) return;
    auto* event = [NSEvent keyEventWithType:down ? NSEventTypeKeyDown : NSEventTypeKeyUp
                                   location:NSZeroPoint
                              modifierFlags:0
                                  timestamp:NSProcessInfo.processInfo.systemUptime
                               windowNumber:window.windowNumber
                                    context:nil
                                 characters:chars
                charactersIgnoringModifiers:chars
                                  isARepeat:NO
                                    keyCode:code];
    [NSApp postEvent:event atStart:NO];
}
void tap(unsigned short code, NSString* chars) {
    postKey(code, chars, true);
    postKey(code, chars, false);
}
void click(bool down) {
    auto* w = NSApp.keyWindow;
    if (!w) return;
    if (down) {
        auto* motion = [NSEvent mouseEventWithType:NSEventTypeMouseMoved
                                          location:NSMakePoint(NSWidth(w.contentView.bounds) * .5,
                                                               NSHeight(w.contentView.bounds) * .55)
                                     modifierFlags:0
                                         timestamp:NSProcessInfo.processInfo.systemUptime
                                      windowNumber:w.windowNumber
                                           context:nil
                                       eventNumber:0
                                        clickCount:0
                                          pressure:0];
        [NSApp postEvent:motion atStart:NO];
    }
    auto* event = [NSEvent mouseEventWithType:down ? NSEventTypeLeftMouseDown : NSEventTypeLeftMouseUp
                                     location:NSMakePoint(NSWidth(w.contentView.bounds) * .5,
                                                          NSHeight(w.contentView.bounds) * .55)
                                modifierFlags:0
                                    timestamp:NSProcessInfo.processInfo.systemUptime
                                 windowNumber:w.windowNumber
                                      context:nil
                                  eventNumber:1
                                   clickCount:1
                                     pressure:1];
    [NSApp postEvent:event atStart:NO];
}
}
int main(int argc, char** argv) {
    @autoreleasepool {
        try {
            tr::Options options(argc, argv);
            options.locate();
            auto temp =
                std::filesystem::temp_directory_path() /
                ("tr-input-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
            if (!std::filesystem::create_directory(temp)) return 3;
            options.home = temp;
            const bool cinema = !options.capture.empty();
            const auto directory = options.capture.parent_path();
            options.capture.clear();
            if (!cinema) options.settings = tr::Settings{};
            if (!cinema) {
                options.settings.width = 640;
                options.settings.height = 480;
            }
            options.settings.limit = 60;
            options.skip = true;
            options.frames = 3600; // Allow up to one minute including window activation.
            if (!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
            SDL_AddEventWatch(
                [](void*, SDL_Event* e) {
                    if (e->type == SDL_EVENT_KEY_DOWN)
                        std::cerr << SDL_GetTicks() << " key " << SDL_GetScancodeName(e->key.scancode)
                                  << " repeat=" << e->key.repeat << "\n";
                    if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN)
                        std::cerr << SDL_GetTicks() << " click " << e->button.x << " " << e->button.y << "\n";
                    return true;
                },
                nullptr);
            [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
            int clockValue = 0;
            int* progress = &clockValue;
            __block int wait = 0;
            auto* timer = [NSTimer
                scheduledTimerWithTimeInterval:.1
                                       repeats:YES
                                         block:^(NSTimer* t) {
                                           if (!NSApp.keyWindow) {
                                               if (++wait % 10 == 1 && wait <= 31) {
                                                   if (@available(macOS 14.0, *)) [NSApp activate];
                                                   std::cerr << "Windows " << NSApp.windows.count
                                                             << " active=" << int(NSApp.isActive) << "\n";
                                                   for (NSWindow* w in NSApp.windows)
                                                       if (w.isVisible && w.canBecomeKeyWindow)
                                                           [w makeKeyAndOrderFront:nil];
                                               }
                                               return;
                                           }
                                           if (cinema) {
                                               switch (++*progress) {
                                               case 6:
                                                   tap(7, @"x");
                                                   break;
                                               case 10:
                                                   tap(36, @"\r");
                                                   break;
                                               case 14:
                                                   tap(123, @"\uF702");
                                                   break;
                                               case 18:
                                                   tap(125, @"\uF701");
                                                   break;
                                               case 22:
                                                   tap(36, @"\r");
                                                   break;
                                               case 27:
                                                   click(true);
                                                   click(false);
                                                   break;
                                               case 35:
                                                   tap(49, @" ");
                                                   break;
                                               case 39:
                                                   tap(53, @"\033");
                                                   break;
                                               case 44:
                                                   tap(53, @"\033");
                                                   break;
                                               case 47:
                                                   tap(53, @"\033");
                                                   break;
                                               case 51: {
                                                   SDL_Event e{};
                                                   e.type = SDL_EVENT_QUIT;
                                                   SDL_PushEvent(&e);
                                                   [t invalidate];
                                                   break;
                                               }
                                               }
                                               return;
                                           }
                                           switch (++*progress) {
                                           case 4:
                                               tap(36, @"\r");
                                               break; // New game
                                           case 12:
                                               postKey(13, @"w", true);
                                               break;
                                           case 20:
                                               postKey(13, @"w", false);
                                               break;
                                           case 22:
                                               tap(14, @"e");
                                               break;
                                           case 29:
                                               click(true);
                                               break;
                                           case 30:
                                               click(false);
                                               break;
                                           case 34:
                                               tap(48, @"\t");
                                               break;
                                           case 40:
                                               tap(48, @"\t");
                                               break;
                                           case 46:
                                               tap(53, @"\033");
                                               break;
                                           case 51:
                                               tap(1, @"s");
                                               break;
                                           case 56:
                                               tap(36, @"\r");
                                               break;
                                           case 62: {
                                               SDL_Event e{};
                                               e.type = SDL_EVENT_QUIT;
                                               SDL_PushEvent(&e);
                                               [t invalidate];
                                               break;
                                           }
                                           }
                                         }];
            std::set<int> seen;
            std::map<int, std::uint64_t> marks;
            tr::play(options, [&](int, SDL_Renderer* renderer) {
                if (!cinema) return;
                const int n = clockValue;
                if ((n != 5 && n != 9 && n != 13 && n != 20 && n != 25 && n != 30 && n != 33 && n != 42 &&
                     n != 49) ||
                    !seen.insert(n).second)
                    return;
                const auto frame = vortex::presentation::readFrame(renderer);
                auto path = directory / (std::to_string(n) + ".png");
                if (!frame || std::filesystem::exists(path) ||
                    !SDL_SavePNG(frame.get(), path.u8string().c_str()))
                    throw std::runtime_error("Cocoa capture");
                std::uint64_t h = 0;
                for (int y = 0; y < frame->h; y += 5)
                    for (int x = 0; x < frame->w * 4; x += 13)
                        h = h * 31 + static_cast<Uint8*>(frame->pixels)[y * frame->pitch + x];
                marks[n] = h;
                std::cout << n << " " << SDL_GetRendererName(renderer) << " " << frame->w << "x" << frame->h
                          << " " << h << "\n";
            });
            [timer invalidate];
            std::cerr << "Input script steps " << clockValue << " focus waits " << wait << "\n";
            if (cinema) {
                const bool pass = seen.size() == 9 && marks[5] != marks[9] && marks[9] != marks[13] &&
                                  marks[13] != marks[20] && marks[20] != marks[25] &&
                                  marks[25] != marks[30] && marks[30] == marks[33] &&
                                  marks[20] == marks[42] && marks[49] != marks[42] &&
                                  std::filesystem::is_empty(temp);
                std::filesystem::remove(temp);
                SDL_Quit();
                std::cout << (pass ? "Cocoa gallery OK" : "Cocoa gallery FAILED") << "\n";
                return pass ? 0 : 1;
            }
            const tr::Data data(options.data);
            const auto levels = tr::loadLevels(data);
            tr::Game restored(levels);
            const auto save = temp / "slot-1.sav";
            if (!std::filesystem::exists(save)) throw std::runtime_error("Menu did not create slot 1");
            tr::load(restored, save);
            const auto& p = restored.state.player;
            std::cout << "After WASD, Use, mouse and menu save: x=" << p.pose.pos.x << " shots=" << p.shots
                      << " door=" << restored.clear(19, 28) << "\n";
            std::filesystem::remove(save);
            std::filesystem::remove(temp);
            SDL_Quit();
            return p.pose.pos.x > 17 && p.shots == 1 && restored.clear(19, 28) ? 0 : 1;
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            SDL_Quit();
            return 2;
        }
    }
}
