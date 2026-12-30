// Isolated regional wall capability check. No resources or device needed.
#include <vortex/render/first_person/scene_renderer.h>
#include <vortex/render/first_person/walls/wall_catalog.h>
#include <iostream>

int main() {
    namespace fp = vortex::first_person;
    vortex::PreparedRayScene scene;
    scene.walls.push_back(vortex::prepareRaySurface({-.5, 207./128}, {.5, 207./128}, {}, 0, 1));
    fp::View view{{}, {320, 200, 0, 1, 1, 160, 60./128}, 100./128, 160, scene};
    const auto hit = [&](int x) { return vortex::castPreparedSceneRay(scene, fp::columnRay(view.projection, x)); };
    std::cout << "x110 depth=" << hit(110).distance << " x111 depth=" << hit(111).distance << "\n";
    // Even granting the desired 77-row projection, this API samples at pixel centres.
    const vortex::ProjectedColumn col{68, 145, 207./128, 68, 145};
    for (int y : {68,69}) std::cout << "y=" << y << " v=" << vortex::projectedTextureRow(y, col, 64) << "\n";
    const vortex::Texture texture{1,1,{{92,92,92}}};
    const auto sample=fp::WallCatalog{nullptr,&texture}.sample(hit(127));
    std::vector<std::uint32_t> frame(320*200);
    vortex::rasterizeWallColumn(frame,320,200,127,col.depth,col,sample.texture,0,{},nullptr,{1,1});
    for (int y : {68,69}) std::cout << "same texel at y=" << y << " gray=" << (frame[320*y+127]>>24) << "\n";
}
