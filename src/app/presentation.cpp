#include "app/session.h"
#include <iostream>

namespace tr {
void Session::draw() {
    screen.clear();
    if (active() || (mode == Mode::game && !movie && (page == 2 || page == 4 || page == 5))) {
        // The desktop may constrain a requested window. Benchmark the
        // actual requested world surface, even on a smaller desktop.
        auto target = screen;
        if (options.benchmark) {
            target.w = cfg.width;
            target.h = cfg.height;
        }
        const double aspect = cfg.aspect == 0   ? 4. / 3
                              : cfg.aspect == 2 ? 16. / 9
                              : cfg.aspect == 3 ? 21. / 9
                              : cfg.aspect == 4 ? 32. / 9
                                                : std::max(4. / 3, double(target.w) / target.h);
        const auto dst = screen.fit(aspect);
        const auto source = target.fit(aspect);
        const SDL_FRect bounds{float(dst.x), float(dst.y), float(dst.w), float(dst.h)};
        if (options.benchmark) {
            screen.panel = Screen{renderer(), dst.w, dst.h}.fit(4. / 3);
            screen.panel.x += dst.x;
            screen.panel.y += dst.y;
        }
        worldW = options.original ? 320 : source.w;
        worldH = options.original ? 200 : source.h;
        auto* world = scene.draw(*game, game->camera(cfg.smooth && (!options.benchmark || options.actionBench) ? phase : 1.), worldW,
                                 worldH, cfg.fov, video::Backend(cfg.renderer));
        if (!world || world->w != worldW || world->h != worldH)
            throw std::runtime_error("Unexpected world texture size");
        check(SDL_RenderTexture(renderer(), world, nullptr, &bounds));
    }
    screen.ui();
    if (branding)
        branding->draw(renderer());
    else if (movie) {
        movie->draw();
        if (movie->paused()) hud.button("PAUSED", 112, 90, 96, true);
    } else if (mode == Mode::game)
        hud.draw(*game, page, cfg.scale / 100.);
    else
        menus();
    screen.reset();
}

void Session::validateScenes() {
    for (int i = 1; i <= 32; ++i) {
        start(i, true);
        draw();
        const auto frame = video::readFrame(renderer());
        check(bool(frame));
        SDL_Color first{}, pixel{};
        check(SDL_ReadSurfacePixel(frame.get(), screen.w / 2, screen.h / 2, &first.r, &first.g, &first.b,
                                   &first.a));
        int varied = 0;
        for (int y = 1; y < 8; ++y)
            for (int x = 1; x < 8; ++x) {
                check(SDL_ReadSurfacePixel(frame.get(), x * screen.w / 8, y * screen.h / 8, &pixel.r,
                                           &pixel.g, &pixel.b, &pixel.a));
                varied += first.r != pixel.r || first.g != pixel.g || first.b != pixel.b;
            }
        if (varied < 5) throw std::runtime_error("Blank frame at " + std::to_string(i));
        std::cout << "Rendered " << i << " " << game->level().name << " varied " << varied << "/49\n";
        check(SDL_RenderPresent(renderer()));
    }
}

} // namespace tr
