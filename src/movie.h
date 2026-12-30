#pragma once
#include "flc.h"
#include "art.h"
#include <vortex/platform/sdl_presentation.h>
#include <memory>

namespace tr {
class Audio;
class Hud;
enum class Sequence { intro, mission, assembly, death, win, credits, single };
class Movie {
public:
    Movie(const Data&, Audio&, Hud&, SDL_Renderer*, Sequence, std::string name = {});
    bool advance(double seconds);
    void draw();
    void pause(bool);
    bool paused() const { return stopped; }
    int frame() const { return film ? film->current() : 0; }
    const std::string& file() const { return parts.at(part).file; }
    bool interrupt(); // false means the entire sequence ended
    Sequence type() const { return kind; }

private:
    struct Part {
        std::string file;
        int hold = 0;
        int fades = 0; // number of five-step DOS fades to black after this part
        int gap = 0;   // measured additional blank VGA retraces between title cards
    };
    const Data& data;
    Audio& audio;
    SDL_Renderer* renderer;
    Sequence kind;
    std::vector<Part> parts;
    std::size_t part = 0;
    std::unique_ptr<Film> film;
    std::optional<Art::Sequence> still;
    double elapsed = 0;
    bool stopped = false;
    bool fadingMusic = false;
    int uploaded = -1;
    int brightness = 12;
    int lastBrightness = -1;
    std::vector<std::uint32_t> pixels;
    vortex::presentation::FrameTexture texture;
    void start();
    void next();
};
}
