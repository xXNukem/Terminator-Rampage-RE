#include "app/controls.h"
#include <vortex/core/math/constants.h>
#include <algorithm>
#include <initializer_list>
#include <iterator>
namespace tr {
void Controls::configure(SDL_Window* w, const Settings& cfg) {
    if (w)
        input = std::make_unique<vortex::input::SDLInput>(
            w,
            std::initializer_list<SDL_Scancode>{cfg.keys[0], cfg.keys[1], cfg.keys[2], cfg.keys[3],
                                                cfg.keys[4], cfg.keys[5], cfg.keys[6], SDL_SCANCODE_RETURN},
            SDL_BUTTON_LEFT);
}

void Controls::reset() {
    pending = {};
    turnAge = keyboardTurn = previousTurn = 0;
    if (input) input->invalidateContext();
}
void Controls::event(const SDL_Event& event, bool active) {
    if (input) input->handleEvent(event, active);
}
void Controls::wheel(const Player& p, int direction) {
    for (int i = 1; i <= 8; ++i) {
        const int w = (p.weapon + (direction * i) + 8) % 8;
        if (p.owned & (1 << w)) {
            pending.weapon = w;
            break;
        }
    }
}
void Controls::key(Game& game, SDL_Scancode k, SDL_Keymod mod, const Settings& cfg) {
    if (k == cfg.keys[4] || k == SDL_SCANCODE_SPACE) pending.use = true;
    if (k == SDL_SCANCODE_RETURN) pending.fire = true;
    constexpr SDL_Scancode numbers[] = {SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4,
                                        SDL_SCANCODE_5, SDL_SCANCODE_6, SDL_SCANCODE_7, SDL_SCANCODE_8};
    for (int i = 0; i < 8; ++i)
        if (k == numbers[i] || k == SDL_SCANCODE_F1 + i) {
            if (codes && (mod & SDL_KMOD_CTRL) && i < 5)
                game.cheat(i + 1);
            else
                pending.weapon = i;
        }
}
bool Controls::sample(Game* game, const Options& options) {
    if (!input) return true;
    const auto& cfg = options.settings;
    const auto sample = input->updateSampled(game != nullptr);
    if (game && sample.status == vortex::input::SDLInput::CaptureStatus::Failed) return false;
    if (!game || !input->ready()) {
        pending = {};
        keyboardTurn = 0;
        return true;
    }
    const auto down = [&](SDL_Scancode code) {
        return int(input->keyDown(code));
    };
    if (down(SDL_SCANCODE_R) && down(SDL_SCANCODE_G) && down(SDL_SCANCODE_K) && down(SDL_SCANCODE_O))
        codes = true;
    const bool alt = down(SDL_SCANCODE_LALT) || down(SDL_SCANCODE_RALT);
    const int turn = down(SDL_SCANCODE_LEFT) - down(SDL_SCANCODE_RIGHT);
    const bool run = down(cfg.keys[5]) || down(SDL_SCANCODE_LCTRL);
    pending.forward = (down(cfg.keys[0]) || down(SDL_SCANCODE_UP) ||
                       (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_RMASK)) -
                      (down(cfg.keys[1]) || down(SDL_SCANCODE_DOWN));
    pending.right = std::clamp(down(cfg.keys[3]) - down(cfg.keys[2]) - (alt ? turn : 0), -1, 1);
    pending.run = run;
    pending.uniformMovement = cfg.uniformMovement(options.original);
    pending.turn += sample.dx * .00048 * cfg.sensitivity * (cfg.invert ? 1 : -1);
    const auto button = input->takeButton();
    if (button.pressed && game->facingDoor()) pending.use = true;
    pending.fire |=
        !pending.use &&
        (button.pressed || (game->state.player.automatic() && (button.held || down(SDL_SCANCODE_RETURN))));
    keyboardTurn = alt ? 0 : turn;

    return true;
}
Input Controls::takeStep() {
    auto command = pending;
    command.turn += turnStep();
    pending.turn = 0;
    pending.use = false;
    pending.weapon = -1;
    return command;
}
double Controls::turnStep() {
    if (!keyboardTurn || previousTurn != keyboardTurn) turnAge = 0;
    previousTurn = keyboardTurn;
    if (!keyboardTurn) return 0;
    // The DOS left-key trace starts 2,4,4,8,8,8,8 then alternates
    // 16 and 8 angle units. Distribute this over the simulation ticks.
    constexpr int initial[] = {2, 4, 4, 8, 8, 8, 8};
    const int cycle = turnAge / cycleTicks;
    const bool accelerating = cycle < int(std::size(initial));
    const double units = accelerating ? initial[cycle] : 12.;
    if (accelerating) ++turnAge;
    return keyboardTurn * units * (2 * vortex::math::pi / 512) / cycleTicks;
}
}
