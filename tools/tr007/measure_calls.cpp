// Private macOS benchmark interposition. Observe only the Vortex world
// submission after warm-up, without modifying the engine or reading the GPU.
#include <SDL3/SDL_gpu.h>
#include <cstdint>
#include <cstdlib>
#include <dlfcn.h>

namespace {
bool observeWorld=false;
std::uint64_t uploads=0, uniforms=0, textureBytes=0, draws=0, intervals=0;
bool batch=false;
template<class Fn> Fn next(const char* symbol) {
    auto fn=reinterpret_cast<Fn>(dlsym(RTLD_NEXT,symbol));
    if (!fn) std::abort();
    return fn;
}
}
extern "C" void SDL_PushGPUVertexUniformData(SDL_GPUCommandBuffer* cmd,Uint32 slot,const void* ptr,Uint32 n) {
    static const auto call=next<decltype(&SDL_PushGPUVertexUniformData)>("SDL_PushGPUVertexUniformData");
    if (observeWorld) {
        uniforms+=n;
        batch=n==1936;
    }
    call(cmd,slot,ptr,n);
}
extern "C" void SDL_PushGPUFragmentUniformData(SDL_GPUCommandBuffer* cmd,Uint32 slot,const void* ptr,Uint32 n) {
    static const auto call=next<decltype(&SDL_PushGPUFragmentUniformData)>("SDL_PushGPUFragmentUniformData");
    if (observeWorld) uniforms+=n;
    call(cmd,slot,ptr,n);
}
extern "C" void SDL_UploadToGPUBuffer(SDL_GPUCopyPass* pass,const SDL_GPUTransferBufferLocation* src,
                                       const SDL_GPUBufferRegion* dst,bool cycle) {
    static const auto call=next<decltype(&SDL_UploadToGPUBuffer)>("SDL_UploadToGPUBuffer");
    if (observeWorld) uploads+=dst->size;
    call(pass,src,dst,cycle);
}
extern "C" void SDL_UploadToGPUTexture(SDL_GPUCopyPass* pass,const SDL_GPUTextureTransferInfo* src,
                                        const SDL_GPUTextureRegion* dst,bool cycle) {
    static const auto call=next<decltype(&SDL_UploadToGPUTexture)>("SDL_UploadToGPUTexture");
    if (observeWorld) textureBytes+=std::uint64_t(dst->w)*dst->h*dst->d*4;
    call(pass,src,dst,cycle);
}
extern "C" void SDL_DrawGPUPrimitives(SDL_GPURenderPass* pass,Uint32 vertices,Uint32 instances,
                                       Uint32 offset,Uint32 first) {
    static const auto call=next<decltype(&SDL_DrawGPUPrimitives)>("SDL_DrawGPUPrimitives");
    if (observeWorld) {
        if (batch && vertices==4) intervals+=instances;
        ++draws;
        batch=false;
    }
    call(pass,vertices,instances,offset,first);
}
