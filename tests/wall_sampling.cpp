#include "render/wall_sampling.h"
#include "assets/data.h"
#include "render/door_pages.h"
#include "simulation/game.h"
#include "render/lighting.h"

#include <vortex/core/math/constants.h>
#include <vortex/render/first_person/planes/plane_regions.h>
#include <vortex/render/first_person/regional_sampling.h>
#include <vortex/render/first_person/scene_renderer.h>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace tr {
namespace {
void require(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

void orientations(const std::vector<Level>& levels) {
    // Ordered endpoints in D810h..E028h. Check each authored A0 from the
    // two traversal directions with the unmodified texture in both modes.
    const int expected[2][4][4] = {{{1, 0, 0, 0}, {1, 1, 1, 0}, {0, 1, 1, 1}, {0, 0, 0, 1}},
                                   {{0, 0, 1, 0}, {1, 1, 1, 0}, {1, 1, 0, 1}, {0, 0, 0, 1}}};
    int count = 0;
    for (const auto& map : levels) {
        for (std::size_t n = 0; n < map.cells.size(); ++n) {
            const auto& cell = map.cells[n];
            if (cell.edge < 0) continue;
            const int direction = (cell.map1 >> 6) & 3;
            const auto gridY = n / map.width;
            const double x = double(n % map.width), y = double(gridY);
            const Point corners[] = {{x, y}, {x + 1, y}, {x + 1, y + 1}, {x, y + 1}};
            const Face face{{corners[direction], corners[(direction + 1) % 4]}, cell.edge, true};
            for (int side : {0, 1}) {
                const Point eye{x - 1, y + (side ? 2 : -1)};
                const auto edge = edgeSurface(eye, face);
                const auto& want = expected[side][direction];
                require(edge.start.x == x + want[0] && edge.start.y == y + want[1] &&
                            edge.finish.x == x + want[2] && edge.finish.y == y + want[3],
                        "A0 direction");
                const Point toQuarter{edge.delta.x + edge.edge.x / 4, edge.delta.y + edge.edge.y / 4};
                const auto ray = vortex::intersectPreparedRay(edge, toQuarter);
                require(ray && ray->position == .25 && edge.material == cell.edge, "A0 continuous sampling");
            }
            ++count;
        }
    }
    require(count == 210, "A0 census");
}

void control(bool opposite) {
    namespace fp = vortex::first_person;
    struct Record {
        struct Banks {
            vortex::TextureBank images[2];
            const vortex::TextureBank& bank(unsigned row) const { return images[row]; }
        } materials;
        lighting::Field lighting;
        struct Receiver {
            Point a, b;
            std::uint16_t material;
        };
        std::vector<Receiver> receivers;
    } record;
    for (unsigned row = 0; row < 2; ++row) {
        vortex::Texture tex{64, 64, {}};
        for (std::uint8_t v = 0; v < 64; ++v)
            for (std::uint8_t u = 0; u < 64; ++u)
                tex.pixels.push_back({u, v, std::uint8_t(row)});
        record.materials.images[row].textures.push_back(tex);
    }
    const Pose pose{{12.5, (opposite ? 1870. : 1329.) / 128}, (opposite ? -.5 : .5) * vortex::math::pi};
    const auto eye = pose.pos;
    const Point a = opposite ? Point{13, 13} : Point{12, 12};
    const Point b = opposite ? Point{12, 13} : Point{13, 12};
    record.lighting.at(eye.x, eye.y, false, eye);
    record.receivers.push_back({a, b, 0});
    vortex::PreparedRayScene scene;
    scene.walls.push_back(vortex::prepareRaySurface(a, b, eye, 0, 1));
    fp::View view{{eye.x, eye.y, pose.angle},
                  {320, 200, 0, opposite ? -1. : 1., 1, 160, 60. / 128},
                  100. / 128,
                  160,
                  scene};
    view.wallAttenuation = {1, 1};
    vortex::planes::RegionSet set;
    const std::vector<vortex::planes::RegionMaterials> surfaces;
    const fp::RegionLayer planes{set, surfaces};
    fp::SceneStyle style;
    style.planeRepeat = 1;
    const auto wall = wallSampling(pose, record);
    fp::RenderBuffers buffers;
    std::vector<std::uint32_t> pixels;
    require(fp::renderWithRegions(view, style, planes, {nullptr, &wall}, pixels, buffers), "Wall frame");
    const int end = opposite ? 208 : 207;
    require(!pixels[68 * 320 + 109] && !pixels[68 * 320 + end], "Wall horizontal coverage");
    std::uint32_t u = 2166136261u, v = u;
    for (int x = 110; x < end; ++x) {
        require(buffers.wallCoverage[x] == std::make_pair(68, 145), "Wall vertical coverage");
        u = (u ^ (pixels[68 * 320 + x] >> 24)) * 16777619u;
    }
    for (int y = 68; y < 145; ++y) {
        const auto color = pixels[y * 320 + 127];
        require(((color >> 8) & 255) == unsigned((127 ^ y) & 1), "Wall screen parity");
        v = (v ^ ((color >> 16) & 255)) * 16777619u;
    }
    // Independent FNV-1a fingerprints from the visible row and column of
    // the floor 7 control pages, before translation and palette lookup.
    require(u == (opposite ? 0xa4c9e624u : 0x97975eb3u) && v == 0x77aef7f3u, "DOS wall UV");
}
} // namespace

void testWallSampling(const Data& data) {
    const auto levels = loadLevels(data);
    orientations(levels);
    Image page{64, 64, 0, 0, Bytes(4096)};
    for (int i = 0; i < 4096; ++i) page.pixels[i] = std::uint8_t(1 + i % 251);
    for (int kind = 1; kind <= 3; ++kind) {
        for (int phase = 0; phase <= 7; ++phase) {
            const auto result = slidingPage(page, kind, phase);
            for (int i = 0; i < 4096; ++i) {
                const int x = i % 64, y = i / 64;
                const int dx = kind == 3 ? (x < 32 ? 4 : -4) : kind == 1 ? 8 : 0;
                const int u = x + dx * phase, v = y + (kind == 2 ? 8 * phase : 0);
                const bool gap = u >= 64 || v >= 64 || (kind == 3 && (u < 32) != (x < 32));
                require(result.pixels[i] == (gap ? 0 : page.pixels[v * 64 + u]), "C7E3h page");
            }
        }
    }
    int total = 0, split = 0;
    for (const auto& map : levels) {
        for (std::size_t n = 0; n < map.cells.size(); ++n) {
            if (map.cells[n].door < 0) continue;
            Door door;
            door.index = int(n);
            const Point eye{map.startX, map.startY};
            const auto physical = geometry::doorPose(map, door, eye);
            const auto displayed = visibleDoor(map, door, eye, 1, true);
            require(displayed.count == 1 && displayed.parts[0].span == 1, "Closed panel projection");
            if (physical.count == 2) {
                const auto& line = displayed.parts[0].line;
                require(line.a.x == physical.parts[0].line.a.x && line.a.y == physical.parts[0].line.a.y &&
                            line.b.x == physical.parts[1].line.b.x && line.b.y == physical.parts[1].line.b.y &&
                            visibleDoor(map, door, eye, 1, false).count == 2, "Split door seam");
                ++split;
            }
            if (map.cells[n].door > 0) {
                for (int phase = 1; phase <= 7; ++phase) {
                    door.motion = vortex::SlidingOpening(doorTicks, phase * cycleTicks, true);
                    const auto panel = visibleDoor(map, door, eye, 1, true);
                    const auto& a = panel.parts[0];
                    const auto& b = displayed.parts[0];
                    require(panel.count == 1 && a.line.a.x == b.line.a.x && a.line.a.y == b.line.a.y &&
                                a.line.b.x == b.line.b.x && a.line.b.y == b.line.b.y &&
                                a.bottom == b.bottom && a.top == b.top, "E034h fixed frame");
                }
            }
            ++total;
        }
    }
    require(total == 1978 && split > 0, "Door coverage");
    control(false);
    control(true);
}
} // namespace tr
