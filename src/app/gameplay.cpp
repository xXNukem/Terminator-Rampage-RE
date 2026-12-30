#include "app/session.h"
#include "simulation/notices.h"
#include <algorithm>
#include <utility>

namespace tr {
namespace {
std::uint32_t localBiosSeed() {
    SDL_Time now{};
    SDL_DateTime local{};
    if (!SDL_GetCurrentTime(&now) || !SDL_TimeToDateTime(now, &local, true)) return dosRandom::seed;
    const auto seconds = static_cast<std::uint64_t>(local.hour) * 3600 + local.minute * 60 + local.second;
    return dosRandom::biosSeed(seconds * 1000000 + local.nanosecond / 1000);
}
}
void Session::change(Mode next) {
    mode = next;
    selected = 0;
    page = 0;
    if (next == Mode::settings) {
        if (!optionsPage) optionsPage = std::make_unique<ui::SettingsMenu>(art, data);
        optionsPage->open();
        if (display.window() && optionsPage->hasCursor() && SDL_CursorVisible()) hidCursor = SDL_HideCursor();
    } else if (hidCursor) {
        SDL_ShowCursor();
        hidCursor = false;
    }
    controls.reset();
    warning.clear();
    audio.pause(game && mode != Mode::main && mode != Mode::game && !movie);
}

void Session::sequence(Sequence type, const std::string& name) {
    audio.pause(false);
    firstFrame = mode == Mode::gallery;
    movie = std::make_unique<Movie>(data, audio, renderer(), type, name);
    controls.reset();
}

void Session::music() {
    if (!game || !active()) return;
    const int number = game->state.number;
    const bool cue = audio.takeMusicCue();
    if (number != trackLevel || (combatTrack && cue && !game->state.combat)) {
        combatTrack = 0;
        trackLevel = number;
        audio.music("WALK_" + std::to_string(number == 32 ? 7 : 1 + (number - 1) % 6));
    }
    if (!combatTrack && game->state.combat) {
        combatTrack = 4 - int((game->state.random >> 8) % 4);
        audio.music("COMBAT_" + std::to_string(combatTrack));
    }
}

void Session::galleryAction(Gallery::Action next) {
    using Choice = Gallery::Action;
    if (next == Choice::none) return;
    if (next == Choice::back) {
        if (movie) {
            movie->pause(false);
            movie.reset();
            audio.stopSound();
            audio.resumeMenuMusic();
        } else
            change(Mode::extras);
        return;
    }
    if (movie) movie->pause(false);
    if (next == Choice::previous || next == Choice::next)
        gallery.step(next == Choice::previous ? -1 : 1, audio);
    else
        gallery.begin(next, audio);
    sequence(gallery.sequence(), gallery.filename());
}

void Session::beginOriginal() {
    branding.reset();
    sequence(Sequence::intro);
    firstFrame = true;
}

void Session::interruptBranding() {
    if (!branding->skip(audio)) beginOriginal();
}

void Session::finishMovie() {
    if (mode == Mode::gallery) {
        if (gallery.advance(audio))
            sequence(gallery.sequence(), gallery.filename());
        else
            galleryAction(Gallery::Action::back);
        return;
    }
    const auto kind = movie->type();
    movie.reset();
    switch (kind) {
    case Sequence::single:
    case Sequence::credits:
        quit = true;
        break;
    case Sequence::death:
        change(Mode::dead);
        break;
    case Sequence::win:
        change(Mode::score);
        break;
    case Sequence::intro:
        sessionSeed = localBiosSeed();
        change(Mode::main);
        audio.music("INTRO");
        // 4CF8h prompts once, on entry from the introduction.
        entry.begin(display.window(), -1, callsign);
        break;
    default:
        change(Mode::game);
        music();
        break;
    }
}

void Session::start(int level, bool direct) {
    game = std::make_unique<Game>(levels, level, difficulty);
    game->modern = !options.original;
    if (!direct && !options.headless) {
        if (!sessionSeed) sessionSeed = localBiosSeed();
        game->state.startRandom(sessionSeed);
    }
    game->state.callsign = callsign;
    // First campaign entry plays UPBERTA frames 0..4, including zero.
    if (!direct) game->state.player.raise = weapons[0].lift * cycleTicks;
    diagnostic = direct;
    trackLevel = 0;
    combatTrack = 0;
    change(Mode::game);
    notices::scan(*game);
    if (direct || options.skip)
        music();
    else
        sequence(Sequence::mission);
}

void Session::menu() {
    game.reset();
    trackLevel = combatTrack = 0;
    diagnostic = false;
    change(Mode::main);
    audio.music("INTRO");
}

void Session::update(double dt) {
    if (branding) {
        if (!branding->advance(dt, audio)) beginOriginal();
        return;
    }
    if (movie) {
        if (firstFrame)
            firstFrame = false;
        else if (!movie->advance(dt))
            finishMovie();
        return;
    }
    if (!active() || (!options.benchmark && !controls.focused())) return;
    const auto begin = SDL_GetTicksNS();
    const auto count = clock.take(dt, 1. / tickRate);
    phase = std::clamp(phase + dt * tickRate - double(count), 0., 1.);
    for (std::uint64_t t = 0; t < count && active(); ++t) {
        const bool had = game->state.player.parts == allParts;
        auto cmd = controls.takeStep();
        if (options.actionBench) {
            const auto tick = game->state.ticks;
            cmd = {};
            cmd.forward = tick % 240 < 170 ? 1 : -1;
            cmd.use = game->facingDoor() && tick % 15 == 0;
            cmd.fire = !cmd.use && tick % 6 == 0;
            cmd.turn = tick < 110 ? 0 : .025;
        } else if (options.benchmark) cmd.turn = .025;
        const int floor = game->state.number;
        game->tick(cmd);
        ++steps;
        if (!game->state.player.automatic()) controls.releaseFire();
        for (std::size_t i = 0; i < game->sounds.size(); ++i) {
            const auto& name = game->sounds[i];
            if (int(i) == game->shotIndex)
                audio.shot(name);
            else if (name != "VTECDONE")
                audio.sound(name);
        }
        if (!game->state.player.health)
            sequence(Sequence::death);
        else if (game->state.won)
            sequence(Sequence::win);
        else if (!had && game->state.player.parts == allParts)
            sequence(Sequence::assembly);
        else if (game->state.number != floor) {
            controls.discard();
            if (game->scoreOnArrival) {
                page = 3;
                audio.pause(true);
            }
        }
    }
    if (count) controls.releaseFire();
    if (count) simNs += SDL_GetTicksNS() - begin;
    music();
}

} // namespace tr
