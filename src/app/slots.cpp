#include "app/session.h"
#include "simulation/notices.h"
#include "persistence/save.h"
#include <iostream>
#include <utility>

namespace tr {
namespace {
// Commit the edited title only if writing the slot succeeds.
void saveSlot(Game& game, const std::filesystem::path& path, std::string value) {
    value.swap(game.state.description);
    try {
        save(game, path);
    } catch (...) {
        value.swap(game.state.description);
        throw;
    }
}
} // namespace

std::filesystem::path Session::file(int index) const {
    return options.home / ((diagnostic ? "diagnostic-" : "slot-") + std::to_string(index + 1) + ".sav");
}

void Session::slots(Action op) {
    if (op == Action::save && !game) {
        warning = "NO GAME TO SAVE";
        return;
    }
    action = op;
    entry.clearSlots();
    change(Mode::slots);
    // Keep disk access out of the rendering loop. Validate each save in
    // isolation and never mutate the player's game while listing slots.
    for (int i = 0; i < int(catalogue.size()); ++i) {
        auto& row = catalogue[i];
        row = {};
        try {
            if (!std::filesystem::exists(file(i))) continue;
            Game preview(levels);
            load(preview, file(i));
            auto name = preview.level().name;
            const auto prefix = name.find(": ");
            if (prefix != name.npos) name.erase(0, prefix + 2);
            row.title =
                preview.state.description.empty() ? upper(name.substr(0, 16)) : preview.state.description;
            entry.existing(i, preview.state.description);
            row.level = std::to_string(preview.state.number);
            row.score = std::to_string(preview.state.player.score);
        } catch (const std::exception&) {
            row.title = "INVALID";
        }
    }
}

void Session::execute(bool confirmed) {
    try {
        if (action == Action::quit) {
            sequence(Sequence::credits);
            return;
        }
        if (action == Action::leave) {
            menu();
            return;
        }
        if (action == Action::erase || action == Action::save || action == Action::overwrite) {
            if (!confirmed && std::filesystem::exists(file(slot))) {
                if (action == Action::save) action = Action::overwrite;
                change(Mode::confirm);
                return;
            }
            if (action == Action::erase) {
                if (confirmed) std::filesystem::remove(file(slot));
                slots(Action::erase);
                return;
            }
            if (!game) return;
            saveSlot(*game, file(slot), entry.slotTitle(slot, ""));
            game->say("GAME SAVED");
        } else {
            if (!std::filesystem::exists(file(slot))) {
                warning = "EMPTY SLOT";
                return;
            }
            auto restored = std::make_unique<Game>(levels);
            load(*restored, file(slot));
            restored->modern = !options.original;
            game = std::move(restored);
            trackLevel = 0;
            difficulty = game->state.difficulty;
            callsign = game->state.callsign;
            notices::scan(*game);
        }
        change(Mode::game);
        music();
    } catch (const std::exception& e) {
        warning = "FILE ERROR";
        std::cerr << e.what() << '\n';
    }
}

} // namespace tr
