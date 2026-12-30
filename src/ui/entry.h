#pragma once
#include "game.h"
#include "hud.h"
#include <SDL3/SDL.h>
#include <optional>

namespace tr {
// Edits are provisional until Enter. A slot description is only published
// on a successful save, including the overwrite confirmation.
class Entry {
public:
    bool active() const { return editing; }
    void clearSlots() { titles = {}; }
    void existing(int index, const std::string& value) {
        if (!value.empty()) titles[index] = value;
    }
    void begin(SDL_Window* window, int index, const std::string& value) {
        slot = index;
        draft = index < 0 ? value : slotTitle(index, value);
        if (index >= 0 && !titles[index] && (value == "EMPTY" || value == "INVALID")) draft.clear();
        replace = true;
        editing = true;
        cursorPhase = 0;
        if (window) SDL_StartTextInput(window);
    }
    void text(const char* value) {
        for (const auto ch : upper(value)) {
            if (ch < 32 || ch > 126) continue;
            if (replace) draft.clear();
            replace = false;
            if (draft.size() < std::size_t(slot < 0 ? 9 : 24)) draft += ch;
        }
    }
    void key(SDL_Scancode code, SDL_Window* window, std::string& callsign) {
        if (code == SDL_SCANCODE_BACKSPACE) {
            if (replace) draft.clear();
            if (!draft.empty()) draft.pop_back();
            replace = false;
        } else if (code == SDL_SCANCODE_ESCAPE || code == SDL_SCANCODE_RETURN ||
                   code == SDL_SCANCODE_KP_ENTER) {
            if (code != SDL_SCANCODE_ESCAPE) {
                if (draft.find_first_not_of(' ') == std::string::npos) draft.clear();
                if (slot < 0)
                    callsign = draft.empty() ? "PLAYER" : draft;
                else
                    titles[slot] = draft;
            }
            editing = false;
            if (window) SDL_StopTextInput(window);
        }
    }
    std::string slotTitle(int index, const std::string& fallback) const {
        return titles[index].value_or(fallback);
    }
    void saveSlot(Game& game, const std::filesystem::path& path, int index) const {
        auto value = titles[index].value_or("");
        value.swap(game.state.description);
        try {
            save(game, path);
        } catch (...) {
            value.swap(game.state.description);
            throw;
        }
    }
    void draw(Hud& hud) {
        // ADDEh..AE55h toggles a 4x6 XOR cursor each eighth iteration
        // of AE77h's input and VGA update loop. It has no BIOS timer.
        hud.prompt(slot < 0, draft, cursorPhase < 8);
        cursorPhase = (cursorPhase + 1) & 15;
    }

private:
    bool editing = false, replace = false;
    int slot = -1, cursorPhase = 0;
    std::string draft;
    std::array<std::optional<std::string>, 8> titles;
};
}
