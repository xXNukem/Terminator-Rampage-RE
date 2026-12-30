#include "render/scene.h"
#include "render/door_pages.h"
#include "simulation/target.h"
#include "simulation/sprite_sampling.h"
#include "simulation/geometry.h"
#include "render/scene_materials.h"
#include "render/plane_sampling.h"
#include "render/wall_sampling.h"
#include <vortex/render/first_person/walls/moving_surfaces.h>
#include <vortex/core/math/constants.h>
#include <vortex/core/frame_sequence.h>
#include <vortex/render/first_person/planes/plane_regions.h>
#include <vortex/render/first_person/render_workers.h>
#include <vortex/render/first_person/walls/wall_catalog.h>
#ifdef TR_GPU
#include <vortex/gpu/presenter.h>
#include <vortex/gpu/scene_materials.h>
#endif
#include <algorithm>
#include <cmath>
#include <deque>
#include <iostream>
#include <map>
#include <limits>
#include <stdexcept>
#include <thread>

namespace tr {
namespace fp = vortex::first_person;
namespace video = vortex::presentation;
namespace {
vortex::IndexedTextureSource source(const Image& image) {
    return {image.pixels.data(), image.pixels.size(), image.width, image.height};
}
struct Sequence {
    int count;
    // One slot per distinct (frame, DOS row) used on this floor.
    std::vector<std::array<std::size_t, lighting::rowCount>> frames;
};
#ifdef TR_GPU
struct Device {
    vortex::gpu::SceneMaterials materials;
    vortex::gpu::SceneRenderer scene;
    explicit Device(SDL_GPUDevice* gpu)
        : materials(gpu, {}), scene(gpu, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM) {}
};
#endif
}
struct Scene::View {
    Art& art;
    SDL_Renderer* renderer;
    const Level* loaded = nullptr;
    bool completeFloor = false;
    fp::RenderWorkers workers{std::clamp(std::thread::hardware_concurrency(), 1u, 12u)};
    fp::RenderBuffers buffers;
    std::vector<std::uint32_t> pixels;
    lighting::Field lighting;
    SceneMaterials materials;
    struct Tile {
        int x, y, floor;
    };
    std::vector<Tile> tiles;
    struct Receiver {
        Point a, b;
        std::uint16_t material;
        bool cap;
    };
    std::vector<Receiver> receivers;
    DoorPages doors;
    std::vector<const Bytes*> masks;
    std::vector<bool> cutout;
    std::vector<Face> edges;
    std::vector<std::size_t> boxes;
    fp::MovingSurfaces moving;
    double zScale = 0, wallHeight = 0, eyeHeight = 0;
    vortex::planes::RegionSet regions;
    std::vector<vortex::planes::RegionMaterials> surfaces;
    vortex::sprites::Bank bank;
    std::map<std::string, Sequence> slots;
    // Each handle lives in a fixed-size sequence table until the next bind.
    // Reuse a matching image extent only after the previous draw has returned.
    struct Slot {
        std::size_t* owner;
        std::uint64_t used;
    };
    std::vector<Slot> resident;
    std::uint64_t frameId = 0;
    std::vector<vortex::sprites::Instance> sprites;
    // A deque keeps the borrowed axes stable while appending more sprites.
    std::deque<sprite::Axes> axes;
    vortex::PreparedRayScene geometry;
    std::vector<vortex::PreparedRaySurface> transparent;
    std::unique_ptr<vortex::StaticRayGrid> grid;
    Point preparedEye{};
    const Game* preparedGame = nullptr;
    std::uint64_t preparedRevision = 0;
    bool onDevice = false;
    std::string last;
#ifdef TR_GPU
    std::unique_ptr<Device> gpu;
#endif
    video::FrameTexture texture;

    View(const Data& d, Art& a, SDL_Renderer* r) : art(a), renderer(r), materials(d, a.palette(), lighting) {}
    void bind(const Game& game, bool discrete) {
        const auto& map = game.level();
        loaded = nullptr; // A failed replacement must force a complete bind on retry.
        lighting.bind(map);
        // A0 orientation belongs to the endpoints. Share the original byte plane.
        texture.reset();
#ifdef TR_GPU
        if (gpu) gpu->materials.invalidate();
#endif
        masks.resize(map.materials.size());
        cutout.resize(map.materials.size());
        std::vector<vortex::IndexedTextureSource> images;
        for (std::size_t i = 0; i < map.materials.size(); ++i) {
            const auto& m = map.materials[i];
            const auto& img = art.get(m.file, m.frame);
            masks[i] = &img.pixels;
            cutout[i] = std::find(img.pixels.begin(), img.pixels.end(), 0) != img.pixels.end();
            images.push_back(source(img));
        }
        if (discrete) {
            doors.bind(map, art, [&](const Image& page) {
                masks.push_back(&page.pixels);
                cutout.push_back(true);
                images.push_back(source(page));
            });
        }
        if (!discrete) doors = DoorPages{};
        if (images.size() > std::numeric_limits<std::uint16_t>::max() + 1u)
            throw std::runtime_error("Too many material slots");
        materials.bind(images);
        // Map cells share unit-length edges. A single set is published per level.
        std::vector<vortex::planes::Contour> contours;
        tiles.clear();
        surfaces.clear();
        edges.clear();
        boxes.clear();
        for (int y = 0; y < map.height; ++y)
            for (int x = 0; x < map.width; ++x) {
                const auto& c = map.at(x, y);
                // A paired sample can land in the next cell even when only
                // one column is covered by its wall. DOS still reads FLOR.
                if (!discrete && geometry::fullWall(c)) continue;
                if (c.cap >= 0) boxes.push_back(y * map.width + x);
                const double a = x, b = y;
                if (c.edge >= 0) {
                    const Point corners[] = {{a, b}, {a + 1, b}, {a + 1, b + 1}, {a, b + 1}};
                    const int dir = (c.map1 >> 6) & 3;
                    edges.push_back({{corners[dir], corners[(dir + 1) % 4]}, c.edge, true});
                }
                contours.push_back({{a, b}, {a + 1, b}, {a + 1, b + 1}, {a, b + 1}});
                constexpr int units = Level::cellUnits;
                tiles.push_back({x * units + units / 2, y * units + units / 2, c.floor});
            }
        surfaces.resize(tiles.size());
        if (!regions.replace(contours)) throw std::runtime_error("Invalid plane regions: " + map.name);
        grid = std::make_unique<vortex::StaticRayGrid>([&](auto visit) {
            for (std::size_t i = 0; i < game.staticCount(); ++i) {
                const auto& f = game.faces[i];
                if (!f.masked && !f.box) visit(f.line.a, f.line.b);
            }
        });
        if (!grid->valid()) grid.reset();
        resident.clear();
        slots.clear();
        bank = vortex::sprites::Bank{};
        loaded = &map;
        completeFloor = discrete;
        if (discrete) selectPlanes(true);
        preparedGame = nullptr;
    }
    Sequence& sequence(const std::string& file) {
        auto [it, fresh] = slots.try_emplace(file);
        if (fresh) {
            it->second.count = art.frames(file);
            it->second.frames.resize(it->second.count);
        }
        return it->second;
    }
    std::size_t spriteSlot(const SpritePose& pose, Point pos) {
        auto& seq = sequence(pose.file);
        const vortex::FrameSequence cycle{unsigned(seq.count), vortex::Playback::loop};
        const auto frame = cycle.sample(unsigned(pose.frame)).frame;
        const auto row = materials.at(pos);
        auto& handle = seq.frames[frame][row];
        if (!handle) {
            const auto& img = art.get(pose.file, int(frame));
            const vortex::sprites::IndexedImageSource image{source(img), img.width / 2, img.height};
            // Prefer a stale animation frame over an image still in use last
            // frame. Evicting the first match can cascade into multiple uploads.
            std::size_t index = resident.size();
            auto oldest = frameId;
            for (std::size_t i = 0; i < resident.size(); ++i) {
                const auto& texture = bank.images[i].texture;
                if (resident[i].used < oldest && texture.width == img.width && texture.height == img.height) {
                    oldest = resident[i].used;
                    index = i;
                }
            }
            if (index == resident.size()) {
                bank.appendIndexed(std::array{image}, [](const auto& entry, auto) { return entry; },
                                   &materials.colors(row));
                resident.push_back({&handle, frameId});
            } else {
                auto& slot = resident[index];
                auto& replacement = bank.editImage(index);
                replacement.texture = image.pixels.expand(materials.colors(row), 0, 0, &replacement.indices);
                *slot.owner = 0;
                slot.owner = &handle;
            }
            handle = index + 1;
        }
        const auto index = handle - 1;
        resident[index].used = frameId;
        return index;
    }
    void place(const SpritePose& pose, Point pos, int z, double size, double ratio,
               std::optional<sprite::Offset> relative) {
        const auto index = spriteSlot(pose, pos);
        const auto& image = bank.images.at(index).texture;
        // Correct square-pixel aspect in Z only. A 128-pixel image always
        // spans a single tile laterally, regardless of the ceiling height.
        vortex::sprites::Instance instance{
            pos.x, pos.y, z * zScale, image.height * zScale * size * ratio, index, pose.mirror};
        instance.width = size * image.width / Level::cellUnits;
        if (relative) {
            const bool upper = pose.file.size() >= 4 && pose.file.compare(pose.file.size() - 4, 4, ".CFA") == 0;
            const auto rect = sprite::bounds(*relative, int(eyeHeight * Level::cellUnits) - z, image.width,
                                             image.height, size == 1.5 ? 384 : 256, ratio == .75, upper,
                                             size == 4.);
            if (!rect || rect->stepX <= 4 || rect->stepY <= 4 || rect->left >= 320 ||
                rect->left + rect->width <= 0 || rect->top >= 200 || rect->top + rect->height <= 0)
                return;
            if (axes.size() == sprites.size()) axes.emplace_back();
            instance.grid = axes[sprites.size()].grid(*rect);
        }
        sprites.push_back(instance);
    }
    void actors(const Game& game, Pose camera, bool reference) {
        // Populate the initial catalog on both sides of the player so the
        // first turn does not grow the atlas one decoration at a time.
        const bool firstView = resident.empty();
        ++frameId;
        sprites.clear();
        // D28Ah and D46Eh discard the entire flat before projection
        // when its anchor is at most 20 DOS units in front of the eye.
        const auto eye = camera.pos;
        const Point forward{std::cos(camera.angle), std::sin(camera.angle)};
        const int direction = dosDirection(camera.angle);
        const auto add = [&](const SpritePose& pose, Point p, int z, double size = 1, double ratio = 1) {
            if (firstView) spriteSlot(pose, p);
            std::optional<sprite::Offset> relative;
            if (reference) {
                relative = sprite::offset(p, eye, direction);
                if (relative->depth <= 20) return;
            } else if ((p.x - eye.x) * forward.x + (p.y - eye.y) * forward.y <= 20. / Level::cellUnits)
                return;
            place(pose, p, z, size, ratio, relative);
        };
        const auto time = game.state.ticks;
        const auto& actors = game.floor().actors;
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto& a = actors[i];
            if (a.gone) continue;
            if (a.item >= 12 && a.item <= 18) {
                const auto& tile = loaded->at(int(a.pos.x), int(a.pos.y));
                const int z = a.item <= 13 ? flightHeight(a) : loaded->supportZ(tile);
                const auto sprite = monster(a, eye, time);
                const bool reduced = a.item == 14 || a.item == 15;
                add(sprite, a.pos, z - spriteBaseOffset(sprite), a.item == 18 ? 1.5 : 1.,
                    reduced ? .75 : 1.);
            } else {
                const auto& flat = loaded->entities.at(i);
                // In the complete reference layer the early MAP1 pass is
                // covered by both planes. Do not resubmit it as foreground.
                if (reference && !flat.item && !flat.hp &&
                    sprite::beforePlanes(flat, loaded->at(int(flat.x), int(flat.y))))
                    continue;
                const int z = flat.anchorZ(loaded->ceilingZ);
                if (!a.item && a.pose == 3 && flat.next >= 0 && flat.hp > 0) {
                    const auto& effect = loaded->flats.at(flat.next);
                    if (a.age / 4 < sequence(effect.file).count) add({effect.file, a.age / 4}, a.pos, z);
                } else {
                    const int frame = reference && !flat.item && !flat.hp ? sprite::decorationFrame(time)
                                                                           : int(time / cycleTicks);
                    add({flat.file, frame, bool(flat.flags & 2)}, a.pos, z, flat.flags & 4 ? 4. : 1.);
                }
            }
        }
        for (const auto& item : game.floor().loot) {
            const auto& flat = loaded->flats.at(item.flat);
            const int row = item.index / loaded->width;
            const Point where{item.index % loaded->width + .5, row + .5};
            add({flat.file, int(time / cycleTicks)}, where, 0);
        }
        static const char* shots[] = {"M30S.DFA", "M30C.DFA", "M30HE.DFA"};
        for (const auto& shot : game.state.rounds)
            add({shots[shot.kind - 2], int(time / 3)}, shot.pos, 48);
    }

    void volumes(const Game& game, Point eye) {
        moving.clear();
        for (auto index : boxes) {
            const auto& c = loaded->cells[index];
            const auto row = index / loaded->width;
            const double x = index % loaded->width, y = row;
            // Index zero also cuts through lateral and horizontal volume faces.
            const fp::FaceMaterial side{std::uint16_t(c.side), cutout[c.side]};
            const fp::FaceMaterial cap{std::uint16_t(c.cap), cutout[c.cap]};
            const double baseV = double((c.map1 >> 8) & 7) / 8;
            const double heightV = double((c.map1 >> 11) + 1) / 16;
            // Each authored box covers one full tile. Ask Vortex to build
            // the four sides and two horizontal caps, including suspended
            // volumes with a traversable floor underneath.
            vortex::world::Pose box;
            box.parts[0] = {{{x, y + .5}, {x + 1, y + .5}},
                            c.baseZ * zScale,
                            c.topZ * zScale,
                            1,
                            0,
                            1,
                            1 - baseV - heightV,
                            heightV};
            box.count = 1;
            moving.append(box, eye, {side, side, side, cap, cap});
        }
        if (completeFloor) {
            // D933h reverses the second axis of the upper cap. Its texture
            // covers the full square, independently of the side's V crop.
            for (auto& cap : moving.caps) {
                cap.v = 0;
                cap.dv = 1;
                cap.normal = {1, 0};
                cap.axis = {0, cap.top ? -1. : 1.};
                if (cap.top) {
                    cap.start.y += cap.length;
                } else if (eyeHeight < cap.z) {
                    // D8B3h raises only the visible underside by two units.
                    cap.z += 2 * zScale;
                }
            }
        }
        moving.caps.erase(std::remove_if(moving.caps.begin(), moving.caps.end(),
                                         [&](const auto& cap) {
                                             return cap.top ? eyeHeight <= cap.z : eyeHeight >= cap.z;
                                         }),
                          moving.caps.end());

        for (const auto& door : game.floor().doors) {
            const auto& tile = loaded->cells[door.index];
            const int slot = completeFloor ? doors.material(tile, door) : tile.wall;
            const fp::FaceMaterial wall{std::uint16_t(slot), cutout[slot]};
            const auto pose = visibleDoor(*loaded, door, eye, zScale, completeFloor);
            moving.append(pose, eye, {wall, wall, wall, wall, wall});
        }
        moving.promote(geometry.dynamicSurfaces, 0, wallHeight);
        // A material can be shared by differently oriented faces. Give
        // each receiver an ID, including masked hits without a surfaceIndex.
        receivers.clear();
        const auto bindFace = [&](vortex::PreparedRaySurface& face) {
            receivers.push_back({face.start, face.finish, face.material, false});
            face.material = std::uint16_t(receivers.size() - 1);
        };
        for (auto& face : geometry.walls)
            bindFace(face);
        for (auto& face : geometry.dynamicSurfaces)
            bindFace(face);
        for (auto& face : transparent)
            bindFace(face);
        for (auto& band : moving.faces)
            bindFace(band.surface);
        // A cap contact has no world position in RayHit. Store its center.
        for (auto& cap : moving.caps) {
            const auto center = [&](double origin, double start, double axis, double normal) {
                return origin + start + .5 * (cap.length * axis + cap.thickness * normal);
            };
            receivers.push_back({{center(eye.x, cap.start.x, cap.axis.x, cap.normal.x),
                                  center(eye.y, cap.start.y, cap.axis.y, cap.normal.y)},
                                 {},
                                 cap.finish.material,
                                 true});
            cap.finish.material = std::uint16_t(receivers.size() - 1);
        }
        if (receivers.size() > std::numeric_limits<std::uint16_t>::max() + 1u)
            throw std::runtime_error("Too many surface materials");
    }

    void prepare(const Game& game, Point eye) {
        // The DOS pivot can move the eye even during a stationary turn.
        // Reuse a prepared Vortex scene only at the same actual origin.
        if (preparedGame == &game && preparedRevision == game.revision && preparedEye.x == eye.x &&
            preparedEye.y == eye.y)
            return;
        preparedGame = nullptr;
        transparent.clear();
        vortex::prepareStaticSurfaces(
            geometry, eye,
            [&](auto emit) {
                for (std::size_t i = 0; i < game.staticCount(); ++i) {
                    const auto& f = game.faces[i];
                    if (f.box) continue;
                    if (f.masked) {
                        // BAFDh rejects the far cardinal face of a cutout.
                        // Independent A0 edges below remain visible from either side.
                        const auto face = vortex::prepareRaySurface(f.line.a, f.line.b, eye, f.material, 1);
                        if (face.facesCamera) transparent.push_back(face);
                    } else
                        emit(f.line.a, f.line.b, f.material);
                }
            },
            game.staticCount());
        for (const auto& e : edges) transparent.push_back(edgeSurface(eye, e));
        volumes(game, eye);
        preparedRevision = game.revision;
        preparedEye = eye;
        preparedGame = &game;
    }
    fp::WallSample sample(vortex::RayHit hit) const {
        const auto& face = receivers[hit.type];
        hit.type = face.material;
        const auto row = face.cap ? lighting.selector(int(face.a.x * Level::cellUnits),
                                                      int(face.a.y * Level::cellUnits), true)
                                  : lighting.wall(face.a, face.b, hit.segmentPosition);
        return fp::WallCatalog{&materials.bank(row)}.sample(hit);
    }

    void selectPlanes(bool discrete) {
        for (std::size_t i = 0; i < tiles.size(); ++i) {
            const auto tile = tiles[i];
            const auto& textures = materials.bank(discrete ? 0 : lighting.selector(tile.x, tile.y, true)).textures;
            surfaces[i] = {{&textures[tile.floor]}, {&textures[loaded->ceiling]}};
        }
    }

    SDL_Texture* draw(const Game& game, Pose pose, int w, int h, int fov, video::Backend backend) {
        const bool vga = w == 320 && h == 200;
        const bool discrete = vga && fov == 90;
        if (loaded != &game.level() || completeFloor != discrete) bind(game, discrete);
        const double scale = (vga ? 1. : 1.2) / Level::cellUnits;
        if (zScale != scale) preparedGame = nullptr;
        zScale = scale;
        wallHeight = loaded->ceilingZ * zScale;
        const auto& player = game.state.player;
        const auto& support = loaded->at(int(player.pose.pos.x), int(player.pose.pos.y));
        const int eye = Level::eyeUnits + loaded->supportZ(support) + player.fallOffset;
        const double height = std::min(loaded->ceilingZ - 1, eye) * zScale;
        if (eyeHeight != height) preparedGame = nullptr;
        eyeHeight = height;
        // The DOS pivot stays 15 units ahead of the view during a turn.
        // Keep support and all contact queries at the simulation position.
        pose.pos = dosPivot(pose);
        prepare(game, pose.pos);
        const int reference = vga ? 320 : h * 4 / 3;
        auto p = fp::standardProjection(w, h, pose.angle, eyeHeight, fov * vortex::math::pi / 180., reference,
                                        reference);
        // The DOS reference uses focal 160 exactly. tan(pi / 4) can
        // move integer texel boundaries on one backend only.
        if (vga && fov == 90) {
            p.columns.plane = 1.;
            p.columns.focal = p.planeAndSpriteFocal = 160.;
        }
        const bool firing =
            player.flash > 0 && (player.weapon == 1 || player.weapon == 5 ||
                                 player.flash > weapons.at(player.weapon).muzzle - cycleTicks);
        for (const auto& impact : game.state.impacts)
            lighting.observe(impact);
        for (const auto& actor : game.floor().actors)
            lighting.observe(actor);
        lighting.at(pose.pos.x, pose.pos.y, firing, game.lampOrigin);
        if (!discrete) selectPlanes(false);
        actors(game, pose, discrete);
        const auto ramp = planeVariants(*this);
        const auto rows = planeSampling(dosDirection(pose.angle), ramp);
        const auto walls = wallSampling(pose, *this);
        const fp::RegionalSampling sampling{discrete ? &rows : nullptr, discrete ? &walls : nullptr};
        const fp::View camera{{pose.pos.x, pose.pos.y, pose.angle},
                              p.columns,
                              wallHeight,
                              p.planeAndSpriteFocal,
                              geometry,
                              grid.get(),
                              {1., 1.},
                              200.};
        fp::SceneStyle style;
        const fp::RegionLayer planes{regions, surfaces};
        const fp::SpriteLayer layer{&bank, &sprites};
        fp::MaskedWallLayer holes{transparent,
                                  [](const void* ctx, std::uint16_t material) {
                                      const auto& view = *static_cast<const View*>(ctx);
                                      return view.masks[view.receivers[material].material];
                                  },
                                  this};
        style.wallContext = this;
        style.wallMaterial = [](const void* ctx, const vortex::RayHit& hit) {
            return static_cast<const View*>(ctx)->sample(hit);
        };
        style.planeRepeat = 1;
        style.layers = &layer;
        style.layerCount = 1;
        if (!moving.caps.empty() || !moving.faces.empty()) holes.moving = &moving;
        if (!transparent.empty() || holes.moving) style.maskedWalls = &holes;
        auto cpu = [&]() -> const std::vector<std::uint32_t>* {
            if (!workers.renderWithRegions(camera, style, planes, sampling, pixels, buffers))
                throw std::runtime_error("Vortex scene rejected: " + loaded->name);
            return &pixels;
        };
        std::string error;
#ifdef TR_GPU
        auto device = [&]() -> SDL_GPUTexture* {
            auto* handle = vortex::gpu::presenterDevice(renderer);
            if (!handle) return nullptr;
            if (!gpu) gpu = std::make_unique<Device>(handle);
            auto deviceSampling = sampling;
#ifdef VORTEX_REGIONAL_WORKERS
            if (!discrete) deviceSampling.workers = &workers;
#endif
            if (!gpu->materials.renderWithRegions(gpu->scene, camera, style, planes, {1, 0},
                                                  materials.sources(), deviceSampling))
                return nullptr;
            return gpu->scene.colorTarget();
        };
        const bool ok = video::submit<true>(texture, onDevice, error, renderer, w, h, backend, device, cpu,
                                            [&] { gpu.reset(); });
#else
        const bool ok = video::submit<false>(
            texture, onDevice, error, renderer, w, h, backend, [] { return nullptr; }, cpu, [] {});
#endif
        if (!ok) throw std::runtime_error(SDL_GetError());
        std::string actual = onDevice ? "GPU" : "CPU";
#ifdef TR_GPU
        if (onDevice) actual += " " + std::string(vortex::gpu::presenterApi(renderer));
#endif
        if (!error.empty()) actual += " (fallback: " + error + ")";
        if (last != actual) {
            last = actual;
            std::cout << "World renderer " << last << ", RenderWorkers " << workers.threadCount() << "\n";
        }
        return texture.get();
    }
};
Scene::Scene(const Data& d, Art& a, SDL_Renderer* r) : view(std::make_unique<View>(d, a, r)) {}
Scene::~Scene() = default;
void Scene::reportResidency() const {
#ifdef TR_GPU
    if (view->gpu)
        std::cout << "Atlas generations: materials " << view->gpu->materials.atlasGeneration()
                  << ", sprites " << view->gpu->scene.spriteAtlasGeneration()
                  << ", sprite slots " << view->resident.size() << "\n";
#endif
}
SDL_Texture* Scene::draw(const Game& g, Pose p, int w, int h, int fov, video::Backend b) {
    return view->draw(g, p, w, h, fov, b);
}
bool Scene::device() const {
    return view->onDevice;
}
unsigned Scene::threads() const {
    return view->workers.threadCount();
}
}
