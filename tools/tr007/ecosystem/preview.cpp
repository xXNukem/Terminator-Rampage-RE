// Validation executable only. Uses the editor's renderer and reads its published texture.
#include "document.h"
#include "preview.h"
#include "ui.h"
#include <SDL3/SDL.h>
#include <vortex/gpu/presenter.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
void require(bool ok, const char* operation) {
    if (!ok) throw std::runtime_error(std::string(operation) + " " + SDL_GetError());
}

void sample(SDL_Renderer* renderer, const char* file) {
    const auto* driver = vortex::gpu::presenterApi(renderer);
    require(driver && std::string(driver) == "Metal", "Metal unavailable");
    std::printf("Presenter %s\n", driver);
    WallEditor editor;
    openDocument(file, editor);
    Preview3D preview;
    preview.syncGeometry(editor);
    const std::array<vortex::CameraPose, 4> poses{{{-222, 0, 0}, {0, 16, 0},
                                                   {-44, 102, .2}, {213, 22, 3.14}}};
    for (auto backend : {Backend::CPU, Backend::GPU}) {
        const bool gpu = backend == Backend::GPU;
        preview.selectBackend(backend);
        for (std::size_t pose = 0; pose < poses.size(); ++pose) {
            require(preview.place(poses[pose]), "place");
            for (int width : {427, 640}) {
                require(preview.update(editor, renderer, width, 320), "update");
                require(preview.usingGpu == gpu, "backend mismatch");
                const SDL_FRect destination{0, 0, static_cast<float>(width), 320};
                require(SDL_RenderClear(renderer), "clear");
                require(SDL_RenderTexture(renderer, preview.texture.get(), nullptr, &destination), "texture");
                const SDL_Rect region{0, 0, width, 320};
                std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(
                    SDL_RenderReadPixels(renderer, &region), SDL_DestroySurface);
                require(image && image->w == width && image->h == 320, "readback");
                const auto path = (gpu ? "gpu-" : "cpu-") + std::to_string(pose) + "-" +
                                  std::to_string(width) + ".bmp";
                require(SDL_SaveBMP(image.get(), path.c_str()), "capture");
                require(SDL_RenderPresent(renderer), "present");
            }
        }
    }
}
}

int main(int argc, char** argv) try {
    require(argc == 2 && SDL_Init(SDL_INIT_VIDEO), "initialization");
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    require(createEditorWindow(&window, &renderer), "window");
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> host(window, SDL_DestroyWindow);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> display(renderer, SDL_DestroyRenderer);
    sample(renderer, argv[1]);
    display.reset();
    host.reset();
    SDL_Quit();
    return EXIT_SUCCESS;
} catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    SDL_Quit();
    return EXIT_FAILURE;
}
