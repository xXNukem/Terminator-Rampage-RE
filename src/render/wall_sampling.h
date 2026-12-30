#pragma once

#include "simulation/dos_angles.h"
#include "simulation/geometry.h"

#include <vortex/render/first_person/raycast/raycast_geometry.h>
#include <vortex/render/first_person/walls/wall_catalog.h>
#include <vortex/render/first_person/walls/wall_sampling.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace tr {
// E034h submits one full face for the intact split door. Separate
// projections would restart U and the selector at the centre seam.
inline vortex::world::Pose visibleDoor(const Level& level, const Door& door, Point eye, double scale,
                                       bool discrete) {
    // Sliding pages retain both endpoints through phase seven. Hinges
    // actually rotate. Collision and modern continuous views use the pose.
    const int kind = level.cells.at(door.index).door;
    const bool sliding = discrete && kind > 0;
    auto pose = geometry::doorPose(level, sliding ? Door{door.index} : door, eye, scale);
    constexpr unsigned lastPhase = doorTicks - cycleTicks;
    if (kind == 0 && door.motion.travel() > lastPhase) {
        // At 90 degrees the leaf can coincide with a static wall. One
        // unit can still tie after VGA projection. Offset only the
        // rendered face, keeping its length, UVs and physical pose.
        // Ease the separation in over the last phase, along the jamb
        // normal. Apply the same offset on the return trip.
        const Door opened{door.index, 0, {doorTicks, doorTicks, true}};
        const auto rest = geometry::doorPose(level, opened, eye, scale).parts[0];
        const auto& line = rest.line;
        const auto normal = rest.normal();
        const int x = int((line.a.x + line.b.x + normal.x) * .5);
        const int y = int((line.a.y + line.b.y + normal.y) * .5);
        if (!geometry::fullWall(level.at(x, y))) return pose;
        const double inset = 2. * (door.motion.travel() - lastPhase) / (cycleTicks * Level::cellUnits);
        auto& face = pose.parts[0].line;
        for (auto* end : {&face.a, &face.b}) {
            end->x -= inset * normal.x;
            end->y -= inset * normal.y;
        }
    }
    if (sliding && pose.count == 2) {
        pose.parts[0].line.b = pose.parts[1].line.b;
        pose.parts[0].span = 1;
        pose.count = 1;
    }
    return pose;
}

// Two-sided A0 faces use the endpoints in DS:957Ch. Their order is
// opposite to that of a cell perimeter. D82Fh sets the traversal direction
// from the cell Y and DFDFh exchanges X only, leaving vertical edges intact.
inline vortex::PreparedRaySurface edgeSurface(Point eye, const Face& edge) {
    const auto [a, b] = edge.line;
    const double cellY = a.y - (a.x > b.x ? 1 : 0);
    const bool forward = a.y == b.y && cellY < std::floor(eye.y);
    return vortex::prepareRaySurface(forward ? a : b, forward ? b : a, eye, edge.material, 1.);
}

// B91Eh transforms walls using the actual heading. The inverse transform
// (511-heading) belongs to the plane lookup. B95Ch subtracts 30 before
// clipping at 2, restored at B9B2h. B8D2h uses the adjusted depth at left.
template <class View> vortex::first_person::WallSampling wallSampling(Pose pose, const View& view) {
    namespace fp = vortex::first_person;
    const int direction = dosDirection(pose.angle);
    const int sine = dosSine[direction], cosine = dosSine[direction + 128];
    fp::WallSampling profile{Level::cellUnits,           159,    99, 2 * sine, 2 * cosine,
                             2 * std::min(-sine, 32767), 30 + 2, 35, 30 + 500, 64};
    // 10C58h copies the four 8.8 and 10.6 texture endpoints.
    profile.capU = 4096;
    profile.capV = 16384;
    profile.context = &view;
    profile.variants = [](const void* ctx, const vortex::RayHit& contact, fp::WallInterval interval) {
        const auto& scene = *static_cast<const View*>(ctx);
        auto hit = contact;
        const auto& face = scene.receivers[hit.type];
        hit.type = face.material;
        const auto [first, last] = scene.lighting.wallEnds(face.a, face.b);
        // BB49h advances before the first column and can underflow on the
        // inclusive terminal edge. C8A6h advances after the column instead.
        const int step = (last - first) * 256 / (interval.steps + (interval.affine ? 0 : 2));
        const auto q = std::uint16_t(first * 256 + (interval.index + int(interval.affine)) * step);
        const int row = q >> 8;
        if (interval.affine && row >= 14) return fp::WallVariants{{}, nullptr, true};
        const fp::WallCatalog main{&scene.materials.bank(std::min(13, row))};
        fp::WallVariants samples{main.sample(hit)};
        if (!interval.affine) {
            const fp::WallCatalog other{&scene.materials.bank(std::min(13, (q + 320) >> 8))};
            samples.alternate = other.sample(hit).texture;
        }
        return samples;
    };
    return profile;
}
} // namespace tr
