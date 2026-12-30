#include "assets/art.h"
#include "simulation/game.h"
#include "ui/hud.h"
#include "render/indexed_texture.h"
#include "simulation/levels.h"
#include "simulation/notices.h"

#include <vortex/platform/sdl_presentation.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace tr {
namespace {
void requireHud(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(std::string("HUD: ") + message);
}

void checkSdl(bool ok) {
    if (!ok) throw std::runtime_error(std::string("SDL: ") + SDL_GetError());
}

struct Video {
    Video() { checkSdl(SDL_InitSubSystem(SDL_INIT_VIDEO)); }
    ~Video() { SDL_QuitSubSystem(SDL_INIT_VIDEO); }
};

struct Page {
    std::vector<std::uint32_t> words;
    explicit Page(const vortex::presentation::Display& display) {
        const auto* screen = display.surface();
        for (int y = 0; y < screen->h; ++y) {
            const auto* row = static_cast<const std::uint8_t*>(screen->pixels) + screen->pitch * y;
            const auto* pixels = reinterpret_cast<const std::uint32_t*>(row);
            words.insert(words.end(), pixels, pixels + screen->w);
        }
    }
    std::uint32_t at(int x, int y) const { return words.at(y * 320 + x); }
    std::uint32_t hash(bool skipPointer = false) const {
        std::uint32_t sum = 2166136261u;
        for (int y = 0; y < 200; ++y)
            for (int x = 0; x < 320; ++x) {
                if (skipPointer && x >= 159 && x <= 167 && y >= 99 && y <= 109) continue;
                for (int shift : {24, 16, 8})
                    sum = (sum ^ ((at(x, y) >> shift) & 255u)) * 16777619u;
            }
        return sum;
    }
};

// RGB references from capture.py and replay.cpp on a (1,2,3) sentinel.
// Menus with a DOS pointer omit its 9 x 11 bounding box. The sentinel
// verifies which pixels remain transparent, including the top of VTEC.MNU.
void checkReferences(Hud& hud, const vortex::presentation::Display& display,
                     const std::vector<Level>& levels) {
    auto* out = display.renderer();
    const auto clear = [&] {
        checkSdl(SDL_SetRenderDrawColor(out, 1, 2, 3, 255) && SDL_RenderClear(out));
    };
    const auto check = [&](std::uint32_t expected, const char* text, bool pointer = false) {
        checkSdl(SDL_RenderPresent(out));
        requireHud(Page(display).hash(pointer) == expected, text);
    };

    for (int phase = 0; phase < 2; ++phase) {
        clear();
        hud.image("MAINMENU.MNU");
        hud.highlight("MAINMENU.MNU", 257, 119, 57, 16);
        hud.prompt(true, phase ? " " : "", phase);
        check(phase ? 0xf69d3e5bu : 0xd4fff7ebu, "callsign and insertion point");
    }
    hud.setup(7, 10);
    check(0x9d16a6ffu, "setup states", true);
    hud.setup(1, 10, false, true);
    check(0xebce592du, "muted music retains volume", true);
    hud.setup(10, 1, true, false);
    check(0x4a9e154du, "muted sound retains volume", true);
    hud.setup(7, 10);
    hud.highlight("SETUP.MNU", 78, 3, 73, 20);
    hud.files(true);
    hud.fileRow(0, "", "", "", true);
    check(0xe1ad52e1u, "new file", true);
    hud.prompt(false, "", true);
    check(0x0557da4bu, "empty description");
    hud.prompt(false, "TEST 42", true);
    check(0x07ce4dbfu, "typed description");
    for (bool erase : {false, true}) {
        hud.setup(7, 10);
        hud.highlight("SETUP.MNU", erase ? 155 : 2, 3, erase ? 73 : 72, 20);
        hud.files(true);
        hud.fileRow(0, "TEST 42", "1", "0", true);
        check(erase ? 0x17185526u : 0x03f56dadu, "file columns", true);
    }
    Game score(levels, 2);
    score.state.callsign = " ";
    score.state.player.score = 123456;
    score.state.player.fired = {4, 1000, 9, 50, 10, 5, 1000, 3};
    score.state.player.landed = {1, 995, 0, 5, 9, 5, 1, 2};
    score.state.player.destroyed = {1, 9, 10, 99, 100, 999, 0};
    hud.draw(score, 3);
    check(0x110d1f96u, "score, integer accuracy and six kill counters", true);
    constexpr std::uint32_t inventory[]{0x078edc76u, 0x699b3147u, 0xf3076346u,
                                        0x8529ad61u, 0x32dba9ffu, 0x859e4e68u};
    int j = 0;
    for (int mask : {0, 0x1555, allParts}) {
        score.state.player.parts = mask;
        for (int page : {2, 4}) {
            clear();
            hud.draw(score, page);
            check(inventory[j++], "V-TEC menu palette, transparency and list", page == 2);
        }
    }

    // A continuous DOS run. First the opening Beretta, then F5, fire,
    // shell ejection, reload and rest. The last lowering frame has a new label.
    constexpr std::uint32_t phases[]{
        0x542ea456u, 0x8b1beb62u, 0xf8add1adu, 0x41a3598cu, 0xb75148deu, 0x97993d95u, 0xb75148deu,
        0x41a3598cu, 0xf8add1adu, 0x8b1beb62u, 0xba1bdcbfu, 0x8e9d0867u, 0x684aabf4u, 0x1526b310u,
        0x6d829cd8u, 0x9782cb90u, 0xbae918bcu, 0x796cba15u, 0x710c7d09u, 0x1b19ec4eu, 0x771ee727u,
        0x1384070eu, 0x9b3da6f5u, 0xeadcdc52u, 0xb652c6a6u, 0x3d8bbbd8u, 0xf448865cu, 0xd775ac3eu};
    Game sequence(levels);
    auto& arm = sequence.state.player;
    arm.owned = 255;
    sequence.say(notices::scans[0].text);
    int current = 0;
    auto matchPhase = [&] {
        clear();
        hud.draw(sequence, 0);
        check(phases[current++], "ordered DOS weapon frames");
    };
    for (int id : {0, 4}) {
        if (id == 4) {
            arm.pendingGun = id;
            for (int i = 5; i > 0; --i) {
                arm.raise = i * cycleTicks;
                matchPhase();
            }
            arm.pendingGun = -1;
            sequence.noticeTicks = 0;
        }
        arm.weapon = id;
        for (int i = 5; i >= 0; --i) {
            arm.raise = i * cycleTicks;
            matchPhase();
        }
    }
    --arm.ammo[1];
    for (int i = 5; i > 0; --i) {
        arm.flash = i * cycleTicks;
        matchPhase();
    }
    arm.flash = 0;
    for (int i = 5; i >= 0; --i) {
        arm.cooldown = i * cycleTicks;
        matchPhase();
    }

    Game sample(levels);
    auto& p = sample.state.player;
    p.pose = {{2097. / 128., 3648. / 128.}, 0};
    sample.previous = p.pose;
    const auto stock = p.ammo;
    constexpr std::uint32_t weapon[]{0x075a3ef9u, 0x78bb381fu, 0xbf5d6b54u, 0x466552e5u,
                                     0x15601040u, 0x7dc67fe5u, 0xdcbed7d1u, 0xedb185f0u,
                                     0xbae918bcu, 0x6a16fa48u, 0x4dd7b554u, 0x8f5d7ed1u,
                                     0xc3dadc49u, 0xe16f4429u, 0x1589ded0u, 0xae6ab032u};
    for (int w = 0; w < 8; ++w)
        for (int empty = 0; empty < 2; ++empty) {
            p.weapon = w;
            p.parts = allParts;
            p.owned = 255;
            p.ammo = stock;
            if (empty && w < 7) p.ammo.fill(0);
            p.energy = empty && w == 7 ? 22 : 1000;
            clear();
            hud.draw(sample, 0);
            check(weapon[w * 2 + empty], "weapon and active row, loaded and depleted");
        }
    constexpr int limits[][3] = {{100, 800, 643},   {99, 799, 999}, {9, 64, 1000}, {10, 32, 1},
                                 {4, 31, 9},        {3, 1, 10},     {2, 0, 0},     {1, 511, 65535},
                                 {100, 799, 32768}, {0, 0, 0}};
    constexpr std::uint32_t bars[]{0xf15e77b7u, 0x9cb3a41du, 0xa0bd9d2du, 0x261832e7u, 0x02542775u,
                                   0x64752d7du, 0xf17bafcdu, 0x2afcb42bu, 0x5dfcf983u, 0x734ad291u};
    p.weapon = 0;
    for (int i = 0; i < 10; ++i) {
        p.health = limits[i][0];
        int total = limits[i][1];
        for (int zone = 0; zone < 10; ++zone) {
            p.zones[zone] = std::min(total, zoneMaximum[zone]);
            total -= p.zones[zone];
        }
        p.score = p.ammo[0] = limits[i][2];
        sample.say(notices::scans[0].text);
        sample.noticeTicks = i < 2 ? cycleTicks : 0;
        clear();
        hud.draw(sample, 0);
        check(bars[i], "ten armour zones, score, signed word and digit boundaries");
    }

    Game target(levels, 4);
    auto& player = target.state.player;
    player.pose = {{7886. / 128., 448. / 128.}, 3.14159265359};
    target.previous = player.pose;
    target.floor().card = true;
    for (auto& actor : target.floor().actors)
        if (actor.item == 12) actor.sighted = true;
    target.say(notices::scans[1].text);
    requireHud(target.noticeTicks == 20 * cycleTicks, "scan duration");
    constexpr std::uint32_t frames[]{0x23a2ce88u, 0x820102f4u, 0x723767b8u, 0x7635775cu, 0xc0e9b08bu,
                                     0xc640fedfu, 0x563ab8bau, 0xff6deeefu, 0x9075dadfu, 0x27e9911cu,
                                     0xa02ca95eu, 0xb6c0463bu, 0x91270943u, 0xfb64650du, 0x015ee5e7u,
                                     0x19e4cefbu, 0x7496a11au, 0x5d282db6u, 0x7536d072u, 0x5fc34406u,
                                     0x265d42b1u, 0x48449ef1u, 0xea99f034u, 0x8c5ea481u, 0xb663afabu};
    for (int i = 0; i < 25; ++i) {
        target.state.ticks = (20 + i) * cycleTicks;
        target.noticeTicks = i < 5 ? (5 - i) * cycleTicks : 0;
        player.zones[2] = i >= 11 ? 60 : 85;
        player.hurt = i == 12 ? cycleTicks : 0;
        if (i == 24) hud.toggleTarget();
        clear();
        hud.draw(target, 0);
        check(frames[i], "DS:8ACE portrait cycle, damage, access and T");
    }
    hud.toggleTarget();
}

// The large map is a native extension. Verify its three scales in the
// 320 x 200 coordinate space without inferring any DOS discovery mask.
void checkMap(Hud& hud, const vortex::presentation::Display& display, const std::vector<Level>& levels,
              const Palette& palette) {
    Game game(levels);
    Game other(levels);
    auto draw = [&](const Game& world) {
        auto* renderer = display.renderer();
        checkSdl(SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) && SDL_RenderClear(renderer));
        hud.draw(world, 1);
        checkSdl(SDL_RenderPresent(renderer));
        return Page(display);
    };
    auto& floor = game.floor();
    std::fill(floor.seen.begin(), floor.seen.end(), 0);
    hud.navigateMap(game, 0, 0, -1);
    const auto full = draw(game);
    hud.navigateMap(game, 0, 0, -1);
    hud.navigateMap(game, 1, 1);
    requireHud(draw(game).words == full.words, "minimum zoom or pan outside the floor");

    const auto& level = game.level();
    const auto door = std::find_if(floor.doors.begin(), floor.doors.end(), [&](const Door& d) {
        return std::abs(d.index % 100 - int(game.state.player.pose.pos.x)) > 6 && !level.cells[d.index].exit;
    });
    requireHud(door != floor.doors.end(), "door fixture");
    const int dx = 60 + 2 * (99 - door->index % 100), dy = 2 * (door->index / 100);
    requireHud(full.at(dx, dy) == palette[0], "undiscovered door");
    floor.seen[door->index] = 1;
    const auto closed = draw(game);
    requireHud(closed.at(dx, dy) == palette[64], "discovered door");
    other.floor().seen = floor.seen;
    auto& opened = other.floor().doors.at(std::distance(floor.doors.begin(), door));
    opened.motion.aim(true);
    opened.motion.advance(doorTicks - 1);
    requireHud(draw(other).words == closed.words, "door traversable before opening");
    opened.motion.advance(1);
    other.rebuild();
    game.rebuild();
    requireHud(draw(game).at(dx, dy) == palette[64] && draw(other).at(dx, dy) == palette[3] &&
                   draw(game).at(dx, dy) == palette[64],
               "door colour survived reloading another save");
    std::fill(floor.seen.begin(), floor.seen.end(), 1);
    auto revealed = draw(game);
    for (int cell = 0; cell < 10000; ++cell) {
        if (level.cells[cell].exit > 0)
            requireHud(revealed.at(60 + 2 * (99 - cell % 100), 2 * (cell / 100)) == palette[248],
                       "revealed lift");
    }
    hud.navigateMap(game, 0, 0, 1);
    hud.navigateMap(game, 0, 0, 1);
    const auto focus = draw(game);
    hud.navigateMap(game, 0, 0, 1);
    requireHud(draw(game).words == focus.words, "maximum zoom");
    for (int horizontal : {-1, 1})
        for (int vertical : {-1, 1}) {
            for (int i = 0; i < 26; ++i)
                hud.navigateMap(game, horizontal, vertical);
            const auto corner = draw(game);
            hud.navigateMap(game, horizontal, vertical);
            requireHud(corner.words == draw(game).words, "clamp at a map edge");
            const int x0 = horizontal < 0 ? 0 : 150, y0 = vertical < 0 ? 0 : 150;
            for (int y = 0; y < 200; ++y)
                for (int x = 0; x < 200; ++x)
                    requireHud(corner.at(60 + x, y) == revealed.at(60 + x0 + x / 4, y0 + y / 4),
                               "zoom moved a cell");
        }
    hud.navigateMap(game);
    requireHud(draw(game).words == focus.words, "home did not resume tracking");
    hud.navigateMap(game, 0, 0, -1);
}
} // namespace

void testHud(const Data& data) {
    Video video;
    vortex::presentation::Display display;
    checkSdl(display.openSurface(320, 200));
    auto* renderer = display.renderer();
    const auto levels = loadLevels(data);
    Game game(levels);
    Art art(data);
    {
        vortex::presentation::FrameTexture texture;
        std::vector<std::uint32_t> scratch;
        uploadIndexed(texture, renderer, {1, 0}, art.palette(), scratch, 2, 1, 0);
        requireHud(scratch.size() == 2 && scratch[0] == art.palette()[1] && !(scratch[1] & 255),
                   "Indexed transparency");
        const auto* original = texture.get();
        bool rejected = false;
        try {
            uploadIndexed(texture, renderer, {1}, art.palette(), scratch, 2, 1);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        requireHud(rejected && texture.get() == original, "Reject truncated image before upload");
    }
    Hud hud(art, renderer);
    const auto clear = [&] {
        checkSdl(SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) && SDL_RenderClear(renderer));
    };
    const auto capture = [&] {
        checkSdl(SDL_RenderPresent(renderer));
        return Page(display);
    };
    const auto draw = [&](int page) {
        clear();
        hud.draw(game, page, 1.0);
        return capture();
    };

    checkSdl(SDL_SetRenderDrawColor(renderer, 17, 91, 53, 255) && SDL_RenderClear(renderer));
    const auto bottom = capture().at(0, 199);
    checkSdl(SDL_RenderClear(renderer));
    game.modern = true;
    hud.draw(game, 0);
    requireHud(capture().at(0, 199) == bottom, "Modern HUD covered the bottom row");
    game.modern = false;
    clear();
    hud.image("MAINMENU.MNU");
    const auto menu = capture();
    hud.highlight("MAINMENU.MNU", 257, 119, 57, 16);
    const auto selected = capture();
    int changed = 0;
    for (std::size_t i = 0; i < menu.words.size(); ++i)
        changed += menu.words[i] != selected.words[i];
    requireHud(changed == 898, "Normal button differs from DOS reference");
    requireHud(menu.at(25, 20) == selected.at(25, 20), "button overwrote artwork");

    const auto initial = draw(0);
    const auto& palette = art.palette();
    requireHud(initial.at(4, 165) == palette[2] && initial.at(8, 165) == palette[1], "health/armor");
    requireHud(initial.at(6, 4) == palette[4], "small text position");
    requireHud(initial.at(283, 147) == palette[14] && initial.at(281, 147) == palette[6], "radar pose");
    requireHud(initial.at(252, 114) == palette[65], "radar border");
    requireHud(draw(0).words == initial.words, "unstable paused HUD");

    // Checksums of the non-text radar area in private DOS VGA captures.
    // Four TR-003 poses followed by the 32 world.py shots with target off.
    struct Shot {
        int level, x, y, angle;
        std::uint32_t hash;
    };
    constexpr Shot shots[] = {{2, 12490, 7752, 384, 0x2c4017fd},   {11, 10048, 2225, 0, 0x8795bb61},
                              {29, 5696, 615, 256, 0x41891805},    {31, 7345, 320, 128, 0x6229c851},
                              {1, 2112, 3648, 41, 0xee069b41},     {2, 5056, 12480, 82, 0x81c946bd},
                              {3, 1216, 8896, 123, 0xd5eb9db5},    {4, 10560, 1344, 164, 0x70ca9609},
                              {5, 576, 5440, 205, 0x92ab227d},     {6, 9536, 2624, 246, 0x497f57ad},
                              {7, 192, 10304, 287, 0x34b46235},    {8, 9280, 11328, 328, 0x5468865},
                              {9, 704, 12096, 369, 0x4d7be371},    {10, 9280, 12608, 410, 0xded1e29d},
                              {11, 9536, 5312, 451, 0x2f569d0d},   {12, 6336, 2496, 492, 0x70054d9},
                              {13, 12608, 5952, 21, 0xeffad45},    {14, 5952, 9152, 62, 0xe20ee4ed},
                              {15, 2496, 8512, 103, 0x34aad161},   {16, 10176, 5696, 144, 0xefd44d15},
                              {17, 3136, 6720, 185, 0xce0701dd},   {18, 6720, 12608, 226, 0x818a025},
                              {19, 192, 8640, 267, 0x6081583d},    {20, 12608, 4544, 308, 0x6a7cd1d},
                              {21, 3520, 12096, 349, 0xf1b15b75},  {22, 7872, 12608, 390, 0x12ad5345},
                              {23, 192, 320, 431, 0x1022b3dd},     {24, 192, 8256, 472, 0x9a579bbd},
                              {25, 5056, 192, 1, 0x6d771fc9},      {26, 9792, 192, 42, 0x22ef3cc1},
                              {27, 9792, 12608, 83, 0x8451cf35},   {28, 192, 4800, 124, 0x280c1259},
                              {29, 6208, 11328, 165, 0x740ae615},  {30, 1472, 5440, 206, 0x8a06b35},
                              {31, 11456, 12608, 247, 0xe4a66d45}, {32, 1856, 10048, 288, 0xbffa3db5}};
    hud.toggleTarget();
    for (const auto shot : shots) {
        Game sample(levels, shot.level);
        sample.state.player.pose = {{shot.x / 128., shot.y / 128.}, (128 - shot.angle) * 3.14159265359 / 256};
        sample.previous = sample.state.player.pose;
        clear();
        hud.draw(sample, 0);
        const auto frame = capture();
        std::uint32_t hash = 2166136261u;
        for (int y = 114; y < 172; ++y)
            for (int x = 252; x < 318; ++x) {
                int index = -1;
                for (int i : {0, 6, 14, 27, 64, 65, 70, 248})
                    if (frame.at(x, y) == palette[i]) index = i;
                requireHud(index >= 0, "Unexpected radar colour");
                hash = (hash ^ unsigned(index)) * 16777619u;
            }
        requireHud(hash == shot.hash, "DOS radar geometry and orientation");
    }
    hud.toggleTarget();
    hud.toggleMap();
    requireHud(draw(0).at(252, 114) != palette[65], "M toggle");
    hud.toggleMap();

    checkMap(hud, display, levels, palette);
    checkReferences(hud, display, levels);
    auto& p = game.state.player;
    auto& actor = game.floor().actors.emplace_back();
    actor.pos = {p.pose.pos.x + .5, p.pose.pos.y};
    actor.hp = 25;
    actor.item = 12;
    requireHud(draw(0).at(254, 156) == palette[4], "target health");
    actor.hp = 10;
    const auto wounded = draw(0);
    requireHud(wounded.at(254, 156) == palette[1] && wounded.at(254, 170) == palette[4],
               "target damage meter");
    hud.toggleTarget();
    requireHud(draw(0).at(252, 114) == palette[65], "T toggle");
    hud.toggleTarget();
    game.floor().actors.pop_back();
    const auto origin = p.pose;
    p.pose.pos = {.5, .5};
    const auto edge = draw(0);
    requireHud(edge.at(283, 147) == palette[14] && edge.at(312, 124) == palette[70],
               "radar clipped or shifted player at map edge");
    p.pose = origin;
    game.previous.pos.x += .05;
    game.state.ticks = 9;
    requireHud(draw(0).words != initial.words, "missing weapon bob");
    game.previous = origin;
    game.state.ticks = 0;
    requireHud(draw(0).words == initial.words, "weapon bob at rest");
    for (int weapon = 0; weapon < 8; ++weapon) {
        p.weapon = weapon;
        const auto idle = draw(0);
        p.flash = 8;
        const auto flash = draw(0);
        p.flash = 0;
        requireHud(idle.words != flash.words, "muzzle frame did not change");
        requireHud(idle.at(4, 165) == flash.at(4, 165), "weapon covered the health bar");
        for (int x = 0; x < 320; ++x)
            requireHud(flash.at(x, 199) == palette[0], "scanline 199");
        if (weapon == 7) requireHud(idle.at(12, 159) == palette[4], "V-TEC energy");
        if (weapon == 2) {
            p.autofire = false;
            const auto single = draw(0);
            p.autofire = true;
            bool recolored = false;
            for (int y = 16; y <= 20; ++y)
                for (int x = 6; x <= 20; ++x)
                    recolored |= idle.at(x, y) == palette[14] && single.at(x, y) == palette[4];
            requireHud(recolored, "M-16 ammo color");
        }
    }
    p.weapon = 0;
    p.hurt = cycleTicks;
    const auto hurt = draw(0);
    requireHud(hurt.at(31, 90) == palette[4] && hurt.at(30, 91) == palette[4] &&
                   hurt.at(30, 90) == initial.at(30, 90),
               "DOS damage checkerboard");
    for (int y = 0; y < 200; ++y)
        for (int x = 0; x < 320; ++x)
            requireHud(hurt.at(x, y) == (((x + y) & 1) ? palette[4] : initial.at(x, y)),
                       "damage must be the final layer, including the last row");
    p.hurt = 0;
    const auto unexplored = draw(1);
    hud.navigateMap(game, 0, 0, 1);
    const auto zoomed = draw(1);
    requireHud(zoomed.words != unexplored.words, "map zoom");
    hud.navigateMap(game, -1, 0);
    requireHud(draw(1).words != zoomed.words, "map pan");
    hud.navigateMap(game, 0, 0, -1);
    requireHud(draw(1).words == unexplored.words, "map return to focus");
    game.cheat(1);
    requireHud(draw(1).words != unexplored.words, "map ignored exploration");
    const auto empty = draw(2);
    p.parts = allParts;
    requireHud(draw(2).words != empty.words, "missing V-TEC components");
    const auto blankScore = draw(3);
    requireHud(draw(4).words != blankScore.words, "component list and score");
    for (int w = 0; w < 8; ++w) {
        p.fired[w] = 4;
        p.landed[w] = 1;
        const auto first = draw(3);
        p.landed[w] = 3;
        const auto next = draw(3);
        const auto& icon = art.get("W0" + std::to_string(w) + ".IMG");
        int changed = 0, digits = 0;
        for (int y = icon.y; y < icon.y + icon.height; ++y)
            for (int x = icon.x; x < icon.x + icon.width; ++x) {
                changed += first.at(x, y) != blankScore.at(x, y);
                digits += first.at(x, y) != next.at(x, y);
            }
        requireHud(changed > 25 && digits > 0, "Per-weapon accuracy placement");
    }
}
} // namespace tr
