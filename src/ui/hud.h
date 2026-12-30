#pragma once

#include <cstdint>
#include <memory>
#include <string>

struct SDL_Renderer;

namespace tr {
class Art;
struct Game;

// Main thread only. Art and renderer are borrowed for this object's lifetime.
// Draw after selecting the 320 x 200 logical view, before presenting.
class Hud {
public:
    Hud(Art& art, SDL_Renderer* renderer);
    ~Hud();

    // 0 gameplay, 1 map, 2 V-TEC, 3 score, 4 component list, 5 expanded inventory.
    void draw(const Game& game, int page, double scale = 1.0);
    void toggleMap();
    // Pan the explored area, or center the viewport when the scale changes.
    void navigateMap(const Game&, int dx = 0, int dy = 0, int zoomDelta = 0);
    void toggleTarget();
    void text(const std::string& value, int x, int y, std::uint32_t color = 0xffffffffu);
    void image(const std::string& name, int x = 0, int y = 0, int frame = 0, bool transparent = false);
    void label(const std::string&, int center, int y, std::uint32_t color, bool small = false);
    void setup(int music, int sound, bool musicOn = true, bool soundOn = true);
    void files(bool scroll);
    void fileRow(int index, const std::string& title, const std::string& level, const std::string& score,
                 bool selected);
    void prompt(bool callsign, const std::string& draft, bool cursor);
    void galleryBackground();
    void button(const std::string&, int x, int y, int width, bool selected = false);
    // Repaint a menu button using the DOS selection palette.
    void highlight(const std::string& name, int x, int y, int width, int height);

private:
    struct View;
    std::unique_ptr<View> view;
};
}
