#include "simulation/sight.h"
#include "simulation/target.h"
#include "assets/art.h"
#include "simulation/sprite_sampling.h"

#include <vortex/render/first_person/sprites/sprite_sampling.h>
#include <vortex/world/aim.h>

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace tr {
struct TargetMasks {
    struct Frame {
        int width, height;
        std::vector<bool> opaque;
    };
    std::map<std::string, std::vector<Frame>> frames;
};

void attachMasks(const Data& data, std::vector<Level>& maps) {
    auto masks = std::make_shared<TargetMasks>();
    std::set<std::string> files;
    // INF item 40 (DS:876Eh) in all 32 levels.
    if (data.has("SPARK01.DFA")) files.insert("SPARK01.DFA");
    for (const auto& map : maps)
        for (const auto& entry : map.entities)
            if (entry.hp && !entry.item) files.insert(entry.file);
    for (const auto& name : data.names("CFA"))
        for (const auto& spec : enemies)
            if (!name.compare(0, std::string(spec.art).size(), spec.art)) files.insert(name);
    for (const auto& name : files) {
        const auto decoded = Art::decode(name, data.get(name));
        auto& frames = masks->frames[name];
        for (const auto& image : decoded.images) {
            TargetMasks::Frame mask{image.width, image.height, {}};
            mask.opaque.assign(image.pixels.begin(), image.pixels.end());
            frames.push_back(std::move(mask));
        }
    }
    for (auto& level : maps)
        level.targets = masks;
}

namespace {
// DOS uses the column at x=160. Keep the same logical projection even when
// the display is wider. Store only coverage, never a rendered frame.
using Column = std::bitset<200>;
struct Sample {
    Column pixels;
    int middle = 0, end = 0, tolerance = 0;
};
using sprite::Offset;
using sprite::offset;

// 3992h/10A80h place the spark on the actor. When its projected bounds
// include column 160, 51F6h preserves the actor but 5256h replaces the
// sample height. 3864h rejects a zero tolerance even with zero changes.
bool sparkRejects(const TargetMasks& masks, const Actor& actor, Offset view) {
    const auto effect = masks.frames.find("SPARK01.DFA");
    if (effect == masks.frames.end() || actor.age <= 0) return false;
    const auto frame = std::size_t((actor.age - 1) / cycleTicks);
    if (frame >= effect->second.size()) return false;
    const auto& image = effect->second[frame];
    constexpr int focal = 160;
    const auto projected = vortex::sprites::GridProjection::project(
        view.side * focal, view.depth, image.width * focal, image.width * focal);
    if (!projected) return false;
    const int left = 159 + projected->column - projected->scale / 2;
    const int height = image.height * focal / view.depth;
    return left < 160 && left + projected->scale > 160 && height > 0 && (height & 255) < 4;
}

Sample sample(const Level& map, const Actor& actor, std::size_t id, const Pose& eye, int eyeZ, unsigned time,
              Offset relative, bool modern) {
    SpritePose pose;
    int base = 0;
    int scale = 256;
    if (actor.item) {
        pose = monster(actor, eye.pos, time);
        if (actor.item == 18) scale = 384;
        base = actor.item <= 13 ? flightHeight(actor)
                                : map.supportZ(map.at(int(actor.pos.x), int(actor.pos.y)));
        base -= spriteBaseOffset(pose);
    } else {
        const auto& flat = map.entities.at(id);
        pose = {flat.file, int(time / cycleTicks), bool(flat.flags & 2)};
        base = flat.anchorZ(map.ceilingZ);
        if (flat.flags & 4) scale = 1024;
    }
    const auto& frames = map.targets->frames.at(pose.file);
    const auto& frame = frames.at(unsigned(pose.frame) % frames.size());
    const auto rect = sprite::bounds(relative, eyeZ - base, frame.width, frame.height, scale,
                                     actor.item == 14 || actor.item == 15, actor.item != 0);
    if (!rect) return {};
    const auto& [left, top, width, height, stepX, stepY] = *rect;
    using vortex::sprites::coverageEdge;
    // D1E5h requires the crosshair strictly inside the projected rectangle.
    // 5256h then copies the *composited* column, including the background
    // through transparent texels. An empty silhouette is not itself a miss.
    if (left >= 160 || left + width <= 160 || top >= 199 || top + height <= 0)
        return {};
    int x = (160 - left) * stepX / 256;
    if (pose.mirror) x = frame.width - 1 - x;
    Sample out;
    if (stepX > 4 && stepY > 4)
        for (int y = coverageEdge(top, 200); y < coverageEdge(top + height, 200); ++y) {
            const int row = (y - top) * stepY / 256;
            out.pixels[y] = frame.opaque.at(row * frame.width + x);
        }
    // 5272h halves the integer height twice, before clipping either end.
    const int count = height / 2;
    const int first = top + count / 2;
    out.middle = coverageEdge(first, 200);
    out.end = coverageEdge(first + count, 200);
    out.tolerance = modern ? std::max(1, height / 4) : (height & 255) / 4;
    return out;
}
}

const Actor* Game::aimTarget() const {
    const auto& map = level();
    const auto& p = state.player;
    const auto& actors = floor().actors;
    const int direction = dosDirection(p.pose.angle);
    const Pose eye{dosPivot(p.pose), modern ? p.pose.angle : (128 - direction) * vortex::math::pi / 256};
    // Match the continuous world camera. FOV and aspect scale the view
    // around this ray and do not change which actor crosses its centre.
    const double c = std::cos(eye.angle), s = std::sin(eye.angle);
    const auto relative = [&](Point point) {
        if (!modern) return offset(point, eye.pos, direction);
        const double dx = (point.x - eye.pos.x) * Level::cellUnits;
        const double dy = (point.y - eye.pos.y) * Level::cellUnits;
        return Offset{int(std::lround(dx * c + dy * s)), int(std::lround(dx * s - dy * c))};
    };
    // At an integral pivot the rear wall may touch the camera exactly.
    // Vortex includes contacts at distance zero. Start the occlusion
    // query one representable value toward the player along the pivot
    // offset, preserving the DOS eye for projection and sight.
    const auto inside = [](double x, double body) {
        return x == std::floor(x) ? std::nextafter(x, body) : x;
    };
    const Point origin{inside(eye.pos.x, p.pose.pos.x), inside(eye.pos.y, p.pose.pos.y)};
    const vortex::world::AimRay ray{origin, .5, eye.angle, 0};
    const int z = Level::eyeUnits + map.supportZ(map.at(int(p.pose.pos.x), int(p.pose.pos.y))) + p.fallOffset;
    const double range = map.width + map.height;
    const Actor* best = nullptr;
    double nearest = range;
    Sample central;
    struct Candidates {
        using value_type = const Actor;
        const std::vector<Actor>& list;
        auto begin() const { return list.begin(); }
        auto end() const { return list.end(); }
    } candidates{actors};
    // The projected point is on the centre ray. Vortex tests depth and wall
    // occlusion there, even if the actor's anchor lies behind a door jamb.
    const auto pick = vortex::world::aim(
        barriers, ray, {vortex::world::TargetOrder::firstChord, range, 0, 0, 0, 0},
        candidates,
        [&](const Actor& a) -> std::optional<vortex::world::AimTarget> {
            if (!a.targetable() && !a.destructible()) return {};
            // Synthetic maps for isolated logic tests can omit art.
            if (!map.targets) return vortex::world::AimTarget{a.pos, 0, 1, a.item == 18 ? .7 : .3};
            const auto view = relative(a.pos);
            if (view.depth <= 20 || std::abs(view.side) > 3 * Level::cellUnits) return {};
            const double depth = double(view.depth) / Level::cellUnits;
            const auto part = sample(map, a, std::size_t(&a - actors.data()), eye, z, state.ticks, view, modern);
            // 3860h rejects a zero tolerance even when no samples changed.
            if (!part.tolerance) return {};
            if (a.hostile() && depth < nearest && visible(eye.pos, a.pos)) {
                nearest = depth;
                best = &a;
                central = part;
            }
            return vortex::world::AimTarget{ray.at(depth), 0, 1, 1e-8};
        },
        [](const Actor&, double) {}, [](const Actor&, double) {});
    if (!pick.actor || !map.targets) return pick.actor;
    // Apply after depth selection so a rejected foreground actor does
    // not expose a target behind it. 39ABh substitutes a grenade effect.
    const auto filtered = [&](const Actor* actor) -> const Actor* {
        // Hit sparks are visual effects. The DOS perception bit can lag
        // behind moving doors by an AI cycle, so check live geometry.
        if (modern) return !actor->item || visible(eye.pos, actor->pos) ? actor : nullptr;
        // 3833h tests the actor's +14h bit 2 *after* depth selection.
        // A projected sprite can have no line of sight to the player
        // (e.g. behind a corner). Until the first AI update, use the
        // same grid test that sets the bit at the start of each cycle.
        if (actor->item &&
            !(state.ticks < cycleTicks ? actorSight(*this, eye.pos, actor->pos) : actor->sighted))
            return nullptr;
        if (actor->pose == 2 && actor->hostile() && p.weapon != 6 &&
            sparkRejects(*map.targets, *actor, offset(actor->pos, eye.pos, direction)))
            return nullptr;
        return actor;
    };
    if (!best || pick.actor->hostile()) return filtered(pick.actor);
    // A front prop may have shortened the search in aim(). Recheck the
    // projected point behind it, in case only the actor's anchor is visible.
    if (!vortex::unobstructed(barriers, ray.origin, ray.at(nearest)))
        return pick.actor;
    // 51F6 gives preference to a standing enemy over downed enemies and
    // scenery. 5256/380B compare the middle half, rejecting a quarter hidden.
    const auto front =
        sample(map, *pick.actor, std::size_t(pick.actor - actors.data()), eye, z, state.ticks,
               relative(pick.actor->pos), modern);
    const auto covering = front.pixels & central.pixels;
    int occluded = 0;
    for (int row = central.middle; row < central.end; ++row)
        occluded += covering[row];
    // 3864h compares AH with the quarter-height byte using signed JL.
    const int changed = !modern && occluded >= 128 ? occluded - 256 : occluded;
    return changed < central.tolerance ? filtered(best) : pick.actor;
}

const Actor* Game::identify() const {
    const auto* actor = aimTarget();
    return actor && actor->hostile() ? actor : nullptr;
}
} // namespace tr
