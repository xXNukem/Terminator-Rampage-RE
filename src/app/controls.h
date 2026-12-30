#pragma once
#include "app/options.h"
#include "simulation/game.h"
#include <vortex/input/sdl_input.h>
#include <memory>

namespace tr {
// Translate Vortex device state to one-shot and held Rampage commands.
// Pending edges survive render frames in which no simulation tick ran.
class Controls {
public:
    void configure(SDL_Window* window, const Settings&);
    void reset();
    void event(const SDL_Event& event, bool active);
    bool sample(Game* activeGame, const Options&);
    bool focused() const { return !input || input->focused(); }
    void key(Game&, SDL_Scancode, SDL_Keymod, const Settings&);
    void wheel(const Player&, int direction);
    Input takeStep();
    void discard() { pending = {}; }
    void releaseFire() { pending.fire = false; }

private:
    Input pending;
    std::unique_ptr<vortex::input::SDLInput> input;
    bool codes = false;
    int keyboardTurn = 0, previousTurn = 0, turnAge = 0;
    double turnStep();
};
} // namespace tr
