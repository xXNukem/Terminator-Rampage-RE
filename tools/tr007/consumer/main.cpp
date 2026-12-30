#include <vortex/gpu/scene_materials.h>
#include <vortex/render/first_person/planes/plane_regions.h>
#include <vortex/render/first_person/regional_sampling.h>
#include <vortex/render/first_person/render_workers.h>
#include <vortex/render/first_person/scene_renderer.h>
#include <vortex/render/first_person/walls/wall_sampling.h>

#include <cstdint>
#include <vector>

int main() {
    using namespace vortex;
    using namespace first_person;
    planes::RegionSet set;
    if (!set.replace({{{-16,-16},{16,-16},{16,16},{-16,16}}})) return 1;
    const Texture tile{2,1,{{1,2,3},{4,5,6}}};
    const std::vector<planes::RegionMaterials> surfaces{{{&tile},{&tile}}};
    const RegionLayer layer{set,surfaces};
    PreparedRayScene scene;
    const View view{{},{28,14,1,0,1,14,1},2,14,scene};
    SceneStyle style;
    style.planeRepeat=1;
    const planes::PlaneSampling rows{{16,2,-14,14,6,3,{0,-65536},{65536,0}},4,true};
    const WallSampling columns{16,14,6,65536,0,-65536,1,0,64,16};
    const RegionalSampling profile{&rows,&columns};
    RenderWorkers workers(2);
    RenderBuffers buffers;
    std::vector<std::uint32_t> oldFrame,frame;
    if (!workers.renderWithRegions(view,style,layer,oldFrame,buffers)) return 2;
    if (!workers.renderWithRegions(view,style,layer,profile,frame,buffers)) return 3;
    if (frame.size()!=392 || frame==oldFrame || frame[0]!=0x040506ff) return 4;
    std::vector<std::uint32_t> repeated;
    if (!renderWithRegions(view,style,layer,profile,repeated,buffers) || repeated!=frame) return 5;
    return 0;
}
