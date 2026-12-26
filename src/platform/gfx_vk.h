// gfx_vk.h - 5.1 gfx.h on Vulkan 1.3 (desktop). Built with -DFCF_GFX_VK. The contract with the shader generator is
// docs/VULKAN.md: images in OpenGL's memory order (row 0 the bottom; no y flip in the shaders, so the front face is
// CLOCKWISE here), depth LESS_OR_EQUAL cleared to 1, the screen an offscreen RGBA8 image blitted flipped into the
// swapchain at endFrame. Dynamic rendering and synchronization2; push descriptors (binding 0 the program's uniform block,
// copied per draw into a per-frame ring; 1.. its samplers); a pipeline cache keyed by state; 3 frames in flight.
// The device, queue and swapchain are platform_vk.h's (vkp::d).
#pragma once
#include "progkey.h"
#if __has_include("../data/vk_shaders.h")
#include "../data/vk_shaders.h"
#else
#include "../data/vk_shaders_stub.h"
#define FCF_VK_STUB 1   // (the hand-made three-program stand-in: a program it lacks is not drawn, instead of fatal)
#endif
#include <unordered_map>
#include <string>
#include <vector>
#include <functional>

static bool gl4on = false;   // (as gfx_gl.h: tessellation, depth copies, the volumetric fog. Set from the device in game.cpp)

namespace gfx {
namespace vk {
static const int NFRAMES = 3, NUNITS = 20;   // (5.5.1 17: unit 16 the walls' photographs, walltex.h)
enum Kind : uint8_t { K_2D, K_CUBE, K_ARRAY, K_RB };
struct Img {
    VkImage img = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkImageView view = VK_NULL_HANDLE;   // view: for sampling (every level and layer)
    std::vector<VkImageView> att;   // one a layer, level 0: what is drawn into (a cube map's faces)
    VkFormat fmt = VK_FORMAT_UNDEFINED; Fmt gf = RGBA8; Kind kind = K_2D; bool depth = false;
    int w = 0, h = 0, layers = 1, levels = 1, samples = 1, aniso = 1; Sampler s;
    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
};
struct BufObj {
    Layout layout = L_MESH; bool mesh = false;
    VkBuffer vb = VK_NULL_HANDLE, ib = VK_NULL_HANDLE; VkDeviceMemory vm = VK_NULL_HANDLE, im = VK_NULL_HANDLE; VkDeviceSize vOff = 0;
    bool stream = false; uint64_t epoch = 0; std::vector<uint8_t> shadow;   // (stream: this epoch's copy in the ring at vOff; shadow to copy again in a later one)
};
struct TargetObj { Tex color = 0; int face = -1; Tex depth = 0; Tex color2 = 0; };   // (color2: 5.1 a second colour drawn at once, location 1: the ray tracer's G-buffer)
struct Chunk { VkBuffer buf = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; uint8_t* map = nullptr; VkDeviceSize size = 0; };
struct Frame {
    VkCommandPool pool = VK_NULL_HANDLE; VkCommandBuffer cmd = VK_NULL_HANDLE; VkFence fence = VK_NULL_HANDLE; VkSemaphore acquire = VK_NULL_HANDLE;
    // 5.2.0 the split frame (async compute): cmd up to the ray tracing's G-buffer; cmdC the ray tracing, on the compute
    // queue; cmd2[0] what draws meanwhile, the shadow maps, the cube map and reflections; cmd2[1] the main pass on, which
    // waits for the ray tracing (semB). semA: cmd done, the ray tracing may start
    VkCommandPool cpool = VK_NULL_HANDLE; VkCommandBuffer cmdC = VK_NULL_HANDLE, cmd2[2] = {}; VkSemaphore semA = VK_NULL_HANDLE, semB = VK_NULL_HANDLE;
    std::vector<Chunk> ring; size_t chunk = 0; VkDeviceSize off = 0;
    std::vector<std::function<void()>> trash;   // freed once this frame's commands are done
};
struct ProgObj {
    const vksh::ProgDesc* d = nullptr; bool compute = false, tess = false;
    VkShaderModule mods[5] = {}; VkDescriptorSetLayout dsl = VK_NULL_HANDLE; VkPipelineLayout pl = VK_NULL_HANDLE; VkPipeline cpipe = VK_NULL_HANDLE;
    std::vector<uint8_t> block; std::vector<int> unit; std::unordered_map<std::string, int> uni, smp;
    bool dirty = true; uint64_t epoch = 0; VkBuffer ubuf = VK_NULL_HANDLE; VkDeviceSize uoff = 0;
};

static std::vector<Img> tex(1);
static std::vector<BufObj> buf(1);
static std::vector<TargetObj> tgt(1);
static std::vector<ProgObj> progs(1);
static Frame frames[NFRAMES]; static int slot = 0; static bool recording = false; static uint64_t epoch = 1;
static int seg = 0; static bool skipDraw = false; static int asyncFrames = 0;   // (5.2.0 seg: 0 one command buffer, 1 in cmdC, 2 in cmd2[0], 3 in cmd2[1]; skipDraw: draws not recorded, while the shadow pass's draws gather the ray tracer's instances ahead of it; asyncFrames: split frames submitted, for the tests)
static VkQueryPool tsPool = VK_NULL_HANDLE; static bool tsOpen = false, tsDone[NFRAMES] = {}; static float gpuFrameMs = 0, frameWaitMs = 0;   // (5.1.3 F3: a frame's commands' time on the GPU, two timestamps a slot; frameWaitMs: this frame's wait for its slot, the GPU or the screen, so F3's CPU leaves it out)
// 5.1.5 per-pass GPU time: a timestamp at each gfx::gpuMark, the span to the next mark attributed to the first's name
static const int GPMAX = 32;
static VkQueryPool gpPool = VK_NULL_HANDLE; static int gpCount[NFRAMES] = {}, gpCur = 0; static const char* gpName[NFRAMES][GPMAX] = {};
struct GpuPass { const char* name; float ms; }; static GpuPass gpuPass[GPMAX]; static int nGpuPass = 0;
static VkCommandBuffer cmd = VK_NULL_HANDLE;
static Tex screenCol = 0, screenDep = 0; static VkFormat depthFmt = VK_FORMAT_D32_SFLOAT;
static Tex ph[6] = {};   // placeholders by vksh::SKind
static std::unordered_map<uint64_t, VkPipeline> pipes; static std::unordered_map<uint64_t, VkSampler> samplers;
static VkPipelineCache pcache = VK_NULL_HANDLE;
static VkDeviceSize uboAlign = 256, pendingStaging = 0;
// state
static Target cur = 0; static int vpW = 1, vpH = 1; static bool rendering = false;
static bool dTest = true, dWrite = true, cullOn = false, keepA = false; static Blend blendM = B_OFF;   // (keepA, 5.8.1: blending leaves the alpha, gfx::keepAlpha)
    static float offF = 0, offU = 0;
static int curProg = 0; static Tex units[NUNITS] = {};
static VkPipeline boundPipe = VK_NULL_HANDLE; static bool dynDirty = true;
static VkBuffer readBuf = VK_NULL_HANDLE; static VkDeviceMemory readMem = VK_NULL_HANDLE; static VkDeviceSize readSize = 0;

// 5.1.4 a draw's bound state captured so it can be recorded into any command buffer (the world's cells go into secondary
// buffers on the job workers). The descriptor infos live in the struct so the writes' pointers stay valid off the stack.
struct BoundState {
    VkPipeline pipe = VK_NULL_HANDLE; VkPipelineLayout pl = VK_NULL_HANDLE;
    VkDescriptorBufferInfo bi{}; VkDescriptorImageInfo ii[64]; VkWriteDescriptorSet w[65]; int nw = 0;
    bool cull = false, dtest = false, dwrite = false, biasEn = false; float offF = 0, offU = 0;
    VkViewport vp{}; VkRect2D sc{};
    VkFormat cf[2] = {}; int nc = 0; VkFormat df = VK_FORMAT_UNDEFINED; VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
    VkBuffer vb = VK_NULL_HANDLE; VkDeviceSize voff = 0; VkBuffer ib = VK_NULL_HANDLE;
};

static VkDevice dev() { return vkp::d.device; }
static void check(VkResult r, const char* what) { if (r != VK_SUCCESS) { char b[160]; snprintf(b, sizeof b, "%s failed (VkResult %d)", what, (int)r); fatal("Vulkan error:", b); } }
static uint32_t memType(uint32_t bits, VkMemoryPropertyFlags want) {
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(vkp::d.phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    if (want & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) return memType(bits, want & ~VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    fatal("Vulkan error:", "no memory type for a buffer or image"); return 0;
}
// 5.2.0 with a compute queue family of its own, what both queues use is shared by them (no hand-overs between the families)
static uint32_t shareFams[2];
template <class CI> static void shared(CI& ci) { if (vkp::d.async != 1) return; shareFams[0] = vkp::d.family; shareFams[1] = vkp::d.cfamily; ci.sharingMode = VK_SHARING_MODE_CONCURRENT; ci.queueFamilyIndexCount = 2; ci.pQueueFamilyIndices = shareFams; }
static void makeBuffer(VkDeviceSize size, VkBufferUsageFlags use, VkMemoryPropertyFlags props, VkBuffer& b, VkDeviceMemory& m) {
    VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = std::max<VkDeviceSize>(size, 16); bi.usage = use; bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE; shared(bi);
    check(vkCreateBuffer(dev(), &bi, nullptr, &b), "vkCreateBuffer");
    VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev(), b, &r);
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, props);
    check(vkAllocateMemory(dev(), &ai, nullptr, &m), "vkAllocateMemory"); vkBindBufferMemory(dev(), b, m, 0);
}
static void later(std::function<void()> f) { frames[slot].trash.push_back(std::move(f)); }
static void dropBuffer(VkBuffer& b, VkDeviceMemory& m) { if (b) { VkBuffer bb = b; VkDeviceMemory mm = m; later([bb, mm] { vkDestroyBuffer(dev(), bb, nullptr); vkFreeMemory(dev(), mm, nullptr); }); } b = VK_NULL_HANDLE; m = VK_NULL_HANDLE; }
static void dropImage(Img& im) {
    if (!im.img) return; Img o = im;
    later([o] { for (auto v : o.att) vkDestroyImageView(dev(), v, nullptr); if (o.view) vkDestroyImageView(dev(), o.view, nullptr); vkDestroyImage(dev(), o.img, nullptr); vkFreeMemory(dev(), o.mem, nullptr); });
    im.img = VK_NULL_HANDLE; im.mem = VK_NULL_HANDLE; im.view = VK_NULL_HANDLE; im.att.clear(); im.layout = VK_IMAGE_LAYOUT_UNDEFINED;
}
static void runTrash(Frame& f) { for (auto& t : f.trash) t(); f.trash.clear(); }

// ---- the frame's command buffer and ring ----
static void resetRing(Frame& f) {
    if (f.ring.size() > 1) {   // (grown last time: one chunk the size of them all from now on)
        VkDeviceSize total = 0; for (auto& c : f.ring) { total += c.size; vkDestroyBuffer(dev(), c.buf, nullptr); vkFreeMemory(dev(), c.mem, nullptr); } f.ring.clear();
        Chunk c; c.size = total; makeBuffer(total, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, c.buf, c.mem);
        vkMapMemory(dev(), c.mem, 0, VK_WHOLE_SIZE, 0, (void**)&c.map); f.ring.push_back(c);
    }
    f.chunk = 0; f.off = 0;
}
static void beginCmd() {
    Frame& f = frames[slot];
    check(vkResetCommandPool(dev(), f.pool, 0), "vkResetCommandPool"); if (f.cpool) check(vkResetCommandPool(dev(), f.cpool, 0), "vkResetCommandPool"); seg = 0;
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(f.cmd, &bi), "vkBeginCommandBuffer"); cmd = f.cmd; recording = true; boundPipe = VK_NULL_HANDLE; dynDirty = true;
    if (tsPool) { vkCmdResetQueryPool(cmd, tsPool, slot * 2, 2); vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, tsPool, slot * 2); tsOpen = true; }
    if (gpPool) { vkCmdResetQueryPool(cmd, gpPool, slot * GPMAX, GPMAX); gpCur = 0; }
}
static void rec() {   // (the slot's last use done: its trash freed, its ring reused, its command buffer begun)
    if (recording) return;
    Frame& f = frames[slot]; const uint64_t w0 = SDL_GetPerformanceCounter(); vkWaitForFences(dev(), 1, &f.fence, VK_TRUE, UINT64_MAX); vkResetFences(dev(), 1, &f.fence);
    frameWaitMs += (float)((SDL_GetPerformanceCounter() - w0) * 1000.0 / SDL_GetPerformanceFrequency());
    if (tsPool && tsDone[slot]) { uint64_t t[2] = {}; if (vkGetQueryPoolResults(dev(), tsPool, slot * 2, 2, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS && t[1] > t[0]) gpuFrameMs = gpuFrameMs * 0.9f + (float)((t[1] - t[0]) * (double)vkp::d.props.limits.timestampPeriod / 1e6) * 0.1f; tsDone[slot] = false; }
    if (gpPool && gpCount[slot] > 1) {   // (the last frame's pass spans, smoothed into the named slots)
        uint64_t t[GPMAX];
        if (vkGetQueryPoolResults(dev(), gpPool, slot * GPMAX, gpCount[slot], sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
            double per = (double)vkp::d.props.limits.timestampPeriod / 1e6;
            for (int i = 0; i + 1 < gpCount[slot]; i++) if (t[i + 1] > t[i]) {
                const char* nm = gpName[slot][i]; int s = 0; while (s < nGpuPass && strcmp(gpuPass[s].name, nm)) s++;
                if (s == nGpuPass && nGpuPass < GPMAX) { gpuPass[nGpuPass] = { nm, 0 }; nGpuPass++; }
                if (s < nGpuPass) gpuPass[s].ms = gpuPass[s].ms * 0.9f + (float)((t[i + 1] - t[i]) * per) * 0.1f;
            }
        }
        gpCount[slot] = 0;
    }
    runTrash(f); resetRing(f); epoch++; pendingStaging = 0;
    beginCmd();
}
struct Alloc { VkBuffer buf; VkDeviceSize off; uint8_t* p; };
static Alloc ring(VkDeviceSize size, VkDeviceSize align) {
    rec(); Frame& f = frames[slot];
    for (;;) {
        if (f.chunk < f.ring.size()) {
            Chunk& c = f.ring[f.chunk]; VkDeviceSize o = (f.off + align - 1) / align * align;
            if (o + size <= c.size) { f.off = o + size; return { c.buf, o, c.map + o }; }
            f.chunk++; f.off = 0; continue;
        }
        Chunk c; c.size = std::max<VkDeviceSize>(f.ring.empty() ? 16u << 20 : f.ring.back().size * 2, size + align);
        makeBuffer(c.size, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, c.buf, c.mem);
        vkMapMemory(dev(), c.mem, 0, VK_WHOLE_SIZE, 0, (void**)&c.map); f.ring.push_back(c); f.chunk = f.ring.size() - 1; f.off = 0;
    }
}
// staging for an upload: the ring when small, else a buffer of its own freed with the frame
static Alloc staging(VkDeviceSize size) {
    if (size <= (4u << 20)) return ring(size, 16);
    rec(); VkBuffer b; VkDeviceMemory m;
    makeBuffer(size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, b, m);
    uint8_t* p = nullptr; vkMapMemory(dev(), m, 0, VK_WHOLE_SIZE, 0, (void**)&p); pendingStaging += size;
    later([b, m] { vkDestroyBuffer(dev(), b, nullptr); vkFreeMemory(dev(), m, nullptr); });
    return { b, 0, p };
}
static void endRendering() { if (rendering) { vkCmdEndRendering(cmd); rendering = false; } }
static void flushWait();

// ---- barriers: whole images, everything before against everything after (simple and safe; finer later) ----
static void barrierImg(Img& im, VkImageLayout to, int level0 = 0, int nlevels = -1, VkImageLayout from = VK_IMAGE_LAYOUT_MAX_ENUM) {
    VkImageMemoryBarrier2 b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
    b.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; b.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
    b.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; b.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
    b.oldLayout = from == VK_IMAGE_LAYOUT_MAX_ENUM ? im.layout : from; b.newLayout = to;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = im.img;
    b.subresourceRange = { (VkImageAspectFlags)(im.depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), (uint32_t)level0, nlevels < 0 ? VK_REMAINING_MIP_LEVELS : (uint32_t)nlevels, 0, VK_REMAINING_ARRAY_LAYERS };
    VkDependencyInfo di = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; di.imageMemoryBarrierCount = 1; di.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cmd, &di); if (nlevels < 0 && level0 == 0) im.layout = to;
}
static void barrierMem() {
    VkMemoryBarrier2 b = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 };
    b.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; b.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
    b.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; b.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
    VkDependencyInfo di = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; di.memoryBarrierCount = 1; di.pMemoryBarriers = &b; vkCmdPipelineBarrier2(cmd, &di);
}

// ---- images ----
static VkFormat vkFmt(Fmt f) {
    switch (f) { case R8: return VK_FORMAT_R8_UNORM; case R16F: return VK_FORMAT_R16_SFLOAT; case RGB8: case RGBA8: return VK_FORMAT_R8G8B8A8_UNORM;
    case RGBA16F: return VK_FORMAT_R16G16B16A16_SFLOAT; case RGBA32F: return VK_FORMAT_R32G32B32A32_SFLOAT; default: return depthFmt; }
}
static int bpp(Fmt f) { return f == R8 ? 1 : f == R16F ? 2 : f == RGBA16F ? 8 : f == RGBA32F ? 16 : 4; }
static uint16_t half(float v) {
    uint32_t x; memcpy(&x, &v, 4); uint32_t s = (x >> 16) & 0x8000; int e = (int)((x >> 23) & 0xff) - 127 + 15; uint32_t m = x & 0x7fffff;
    if (((x >> 23) & 0xff) == 0xff) return (uint16_t)(s | 0x7c00 | (m ? 0x200 : 0));
    if (e >= 31) return (uint16_t)(s | 0x7c00);
    if (e <= 0) { if (e < -10) return (uint16_t)s; m |= 0x800000; uint32_t t = 14 - e; uint32_t hm = m >> t; if ((m >> (t - 1)) & 1) hm++; return (uint16_t)(s | hm); }
    uint32_t h = s | ((uint32_t)e << 10) | (m >> 13); if (m & 0x1000) h++; return (uint16_t)h;
}
static void convert(Fmt f, const void* px, size_t n, uint8_t* out) {   // n pixels, gfx.h's layout to the image's
    if (f == RGB8) { const uint8_t* s = (const uint8_t*)px; for (size_t i = 0; i < n; i++) { out[i * 4] = s[i * 3]; out[i * 4 + 1] = s[i * 3 + 1]; out[i * 4 + 2] = s[i * 3 + 2]; out[i * 4 + 3] = 255; } }
    else if (f == R16F || f == RGBA16F) { const float* s = (const float*)px; size_t c = f == R16F ? n : n * 4; uint16_t* o = (uint16_t*)out; for (size_t i = 0; i < c; i++) o[i] = half(s[i]); }
    else memcpy(out, px, n * bpp(f));
}
static bool fmtCan(VkFormat f, VkFormatFeatureFlags want) { VkFormatProperties p; vkGetPhysicalDeviceFormatProperties(vkp::d.phys, f, &p); return (p.optimalTilingFeatures & want) == want; }
static void makeImage(Img& im, Fmt f, Kind k, int w, int h, int layers, int levels, int samples) {
    dropImage(im);
    im.gf = f; im.fmt = vkFmt(f); im.kind = k; im.depth = f == DEPTH24; im.w = w; im.h = h; im.layers = layers; im.levels = levels; im.samples = std::max(1, samples);
    VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = im.fmt; ci.extent = { (uint32_t)w, (uint32_t)h, 1 };
    ci.mipLevels = levels; ci.arrayLayers = layers; ci.samples = (VkSampleCountFlagBits)im.samples; ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (im.samples == 1) ci.usage |= VK_IMAGE_USAGE_SAMPLED_BIT;
    if (im.depth) ci.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    else if (fmtCan(im.fmt, VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT)) ci.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (k == K_CUBE) ci.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    check(vkCreateImage(dev(), &ci, nullptr, &im.img), "vkCreateImage");
    VkMemoryRequirements r; vkGetImageMemoryRequirements(dev(), im.img, &r);
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    check(vkAllocateMemory(dev(), &ai, nullptr, &im.mem), "vkAllocateMemory"); vkBindImageMemory(dev(), im.img, im.mem, 0);
    VkImageAspectFlags asp = im.depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = im.img; vi.format = im.fmt;
    if (im.samples == 1) {
        vi.viewType = k == K_CUBE ? VK_IMAGE_VIEW_TYPE_CUBE : k == K_ARRAY ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;
        vi.subresourceRange = { asp, 0, (uint32_t)levels, 0, (uint32_t)layers }; check(vkCreateImageView(dev(), &vi, nullptr, &im.view), "vkCreateImageView");
    }
    if (ci.usage & (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)) {
        im.att.resize(layers);
        for (int l = 0; l < layers; l++) { vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.subresourceRange = { asp, 0, 1, (uint32_t)l, 1 }; check(vkCreateImageView(dev(), &vi, nullptr, &im.att[l]), "vkCreateImageView"); }
    }
    im.layout = VK_IMAGE_LAYOUT_UNDEFINED;
}
static int fullLevels(int w, int h) { int n = 1; while ((w | h) >> n) n++; return n; }
static void genMips(Img& im) {
    if (im.levels <= 1 || !im.img) return; endRendering(); rec();
    barrierImg(im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, 0, 1);
    barrierImg(im, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, im.levels - 1);
    VkImageAspectFlags asp = im.depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    for (int l = 1; l < im.levels; l++) {
        VkImageBlit b = {}; b.srcSubresource = { asp, (uint32_t)(l - 1), 0, (uint32_t)im.layers }; b.dstSubresource = { asp, (uint32_t)l, 0, (uint32_t)im.layers };
        b.srcOffsets[1] = { std::max(1, im.w >> (l - 1)), std::max(1, im.h >> (l - 1)), 1 }; b.dstOffsets[1] = { std::max(1, im.w >> l), std::max(1, im.h >> l), 1 };
        vkCmdBlitImage(cmd, im.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, im.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);
        barrierImg(im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, l, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    }
    im.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;   // (every level is now)
    barrierImg(im, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}
static void upload(Img& im, const void* px, int layers) {   // level 0 of every layer, from gfx.h's layout
    endRendering(); size_t n = (size_t)im.w * im.h * layers; int ob = im.gf == RGB8 ? 4 : bpp(im.gf);
    Alloc a = staging(n * ob); convert(im.gf, px, n, a.p);
    barrierImg(im, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkBufferImageCopy c = {}; c.bufferOffset = a.off; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, (uint32_t)layers }; c.imageExtent = { (uint32_t)im.w, (uint32_t)im.h, 1 };
    vkCmdCopyBufferToImage(cmd, a.buf, im.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    if (im.s.mips && im.levels > 1) genMips(im); else barrierImg(im, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (pendingStaging > (256u << 20)) flushWait();   // (a track's worth of uploads: done now, their staging let go)
}
static Tex newTex() { tex.push_back(Img()); return (Tex)(tex.size() - 1); }
static VkSampler samplerFor(const Img& im, bool compare) {
    const Sampler& s = im.s; int an = vkp::d.aniso ? std::max(1, im.aniso) : 1;
    uint64_t k = (uint64_t)s.linear | (uint64_t)s.mips << 1 | (uint64_t)s.repeat << 2 | (uint64_t)compare << 3 | (uint64_t)an << 4;
    auto it = samplers.find(k); if (it != samplers.end()) return it->second;
    VkSamplerCreateInfo si = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    si.magFilter = si.minFilter = s.linear || compare ? VK_FILTER_LINEAR : VK_FILTER_NEAREST; si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    if (s.mips) si.minFilter = VK_FILTER_LINEAR;
    si.addressModeU = si.addressModeV = si.addressModeW = s.repeat ? VK_SAMPLER_ADDRESS_MODE_REPEAT : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    si.maxLod = s.mips ? VK_LOD_CLAMP_NONE : 0.0f; si.anisotropyEnable = an > 1; si.maxAnisotropy = (float)std::min<float>((float)an, vkp::d.props.limits.maxSamplerAnisotropy);
    si.compareEnable = compare; si.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; si.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
    VkSampler smp; check(vkCreateSampler(dev(), &si, nullptr, &smp), "vkCreateSampler"); samplers[k] = smp; return smp;
}

// ---- programs and pipelines ----
static VkShaderStageFlags stagesOf(uint8_t m) {
    VkShaderStageFlags f = 0; if (m & 1) f |= VK_SHADER_STAGE_VERTEX_BIT; if (m & 2) f |= VK_SHADER_STAGE_FRAGMENT_BIT;
    if (m & 4) f |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT | VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT; if (m & 8) f |= VK_SHADER_STAGE_COMPUTE_BIT; return f;
}
static VkShaderModule module(const vksh::Stage& s) {
    if (!s.words) return VK_NULL_HANDLE; VkShaderModuleCreateInfo ci = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; ci.codeSize = s.words * 4; ci.pCode = s.code;
    VkShaderModule m; check(vkCreateShaderModule(dev(), &ci, nullptr, &m), "vkCreateShaderModule"); return m;
}
static int makeProgObj(const char* what, const char* const* parts, int n) {
    uint64_t key = progKey(parts, n); const vksh::ProgDesc* d = nullptr;
    for (int i = 0; i < vksh::NPROGS; i++) if (vksh::PROGS[i].key == key) { d = &vksh::PROGS[i]; break; }
    ProgObj p;
    if (!d) {
        char b[200]; snprintf(b, sizeof b, "program %s (key %016llx) is not in vk_shaders.h: run make vk-shaders", what, (unsigned long long)key);
#ifdef FCF_VK_STUB
        fprintf(stderr, "vk: %s (stub: not drawn)\n", b); progs.push_back(p); return (int)progs.size() - 1;
#else
        fatal("The Vulkan renderer is missing a shader:", b);
#endif
    }
    p.d = d; p.compute = d->cs.words > 0; p.tess = d->tcs.words > 0;
    const vksh::Stage* st[5] = { &d->vs, &d->tcs, &d->tes, &d->fs, &d->cs }; for (int i = 0; i < 5; i++) p.mods[i] = module(*st[i]);
    p.block.assign(d->blockSize, 0);
    for (int i = 0; i < d->nUni; i++) p.uni[d->uni[i].name] = i;
    p.unit.assign(d->nSmp, 0);
    for (int i = 0; i < d->nSmp; i++) {
        p.smp[d->smp[i].name] = i;
        if (!strcmp(d->smp[i].name, "uFacade")) p.unit[i] = 10;   // (as gfx_gl.h's makeProg: these two have units of their own from the start)
        if (!strcmp(d->smp[i].name, "uHideMap")) p.unit[i] = 18; if (!strcmp(d->smp[i].name, "uHideTab")) p.unit[i] = 19;   // (6.9.7)
        if (!strcmp(d->smp[i].name, "uPose")) p.unit[i] = 17;   // (6.9.6)
        if (!strcmp(d->smp[i].name, "uSim")) p.unit[i] = 15;
        if (!strcmp(d->smp[i].name, "uWallPhoto")) p.unit[i] = 16;   // (5.5.1)
    }
    std::vector<VkDescriptorSetLayoutBinding> b;
    if (d->blockSize) { VkDescriptorSetLayoutBinding x = {}; x.binding = 0; x.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; x.descriptorCount = 1; x.stageFlags = stagesOf(d->blockStages ? d->blockStages : 0xF); b.push_back(x); }
    for (int i = 0; i < d->nSmp; i++) {
        VkDescriptorSetLayoutBinding x = {}; x.binding = d->smp[i].binding; x.descriptorCount = 1; x.stageFlags = stagesOf(d->smp[i].stages ? d->smp[i].stages : 0xF);
        x.descriptorType = d->smp[i].kind == vksh::S_IMAGE2D ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; b.push_back(x);
    }
    VkDescriptorSetLayoutCreateInfo li = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; li.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
    li.bindingCount = (uint32_t)b.size(); li.pBindings = b.data(); check(vkCreateDescriptorSetLayout(dev(), &li, nullptr, &p.dsl), "vkCreateDescriptorSetLayout");
    VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pli.setLayoutCount = 1; pli.pSetLayouts = &p.dsl;
    check(vkCreatePipelineLayout(dev(), &pli, nullptr, &p.pl), "vkCreatePipelineLayout");
    if (p.compute) {
        VkComputePipelineCreateInfo ci = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO }; ci.layout = p.pl;
        ci.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, p.mods[4], "main", nullptr };
        check(vkCreateComputePipelines(dev(), pcache, 1, &ci, nullptr, &p.cpipe), "vkCreateComputePipelines");
    }
    progs.push_back(std::move(p)); return (int)progs.size() - 1;
}
static int colorIdx(VkFormat f) { return f == VK_FORMAT_R8G8B8A8_UNORM ? 1 : f == VK_FORMAT_R16G16B16A16_SFLOAT ? 2 : f == VK_FORMAT_R8_UNORM ? 3 : f == VK_FORMAT_R16_SFLOAT ? 4 : f == VK_FORMAT_R32G32B32A32_SFLOAT ? 5 : 0; }
static const VkFormat COLORS[6] = { VK_FORMAT_UNDEFINED, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT, VK_FORMAT_R8_UNORM, VK_FORMAT_R16_SFLOAT, VK_FORMAT_R32G32B32A32_SFLOAT };   // (5: the ray tracer's positions)
// vl: the vertex layout (3: none, drawFull). key: program 16 bits, layout 2, blend 3, colour format 3, depth 1, samples 5, patches 1, second colour's format 3
static VkPipeline pipeline(int prog, int vl, VkFormat cf, bool hasDepth, int samples, bool patches, VkFormat cf2 = VK_FORMAT_UNDEFINED) {
    uint64_t key = (uint64_t)prog | (uint64_t)vl << 16 | (uint64_t)blendM << 18 | (uint64_t)colorIdx(cf) << 21 | (uint64_t)hasDepth << 24 | (uint64_t)samples << 25 | (uint64_t)patches << 30 | (uint64_t)colorIdx(cf2) << 31 | (uint64_t)(keepA && blendM != B_OFF) << 40;
    auto it = pipes.find(key); if (it != pipes.end()) return it->second;
    ProgObj& p = progs[prog];
    VkPipelineShaderStageCreateInfo st[4]; int ns = 0;
    const VkShaderStageFlagBits SB[4] = { VK_SHADER_STAGE_VERTEX_BIT, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT, VK_SHADER_STAGE_FRAGMENT_BIT };
    for (int i = 0; i < 4; i++) if (p.mods[i] && (patches || (i != 1 && i != 2))) st[ns++] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, SB[i], p.mods[i], "main", nullptr };
    static const int MESH[] = { 3, 3, 3, 2, 1, 0 }, PART[] = { 3, 2, 4, 2, 0 }, UI[] = { 2, 2, 4, 0 };
    VkVertexInputBindingDescription vb = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription va[5]; uint32_t na = 0;
    if (vl < 3) {
        const int* sz = vl == L_MESH ? MESH : vl == L_PART ? PART : UI; vb.stride = vl == L_MESH ? 48 : vl == L_PART ? 44 : 32; uint32_t off = 0;
        static const VkFormat VF[5] = { VK_FORMAT_UNDEFINED, VK_FORMAT_R32_SFLOAT, VK_FORMAT_R32G32_SFLOAT, VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32A32_SFLOAT };
        for (int i = 0; sz[i]; i++) { va[na++] = { (uint32_t)i, 0, VF[sz[i]], off }; off += sz[i] * 4; }
    }
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    if (vl < 3) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &vb; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = va; }
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = patches ? VK_PRIMITIVE_TOPOLOGY_PATCH_LIST : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineTessellationStateCreateInfo ts = { VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO }; ts.patchControlPoints = 3;
    VkPipelineTessellationDomainOriginStateCreateInfo tdo = { VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_DOMAIN_ORIGIN_STATE_CREATE_INFO }; tdo.domainOrigin = VK_TESSELLATION_DOMAIN_ORIGIN_LOWER_LEFT; ts.pNext = &tdo;   // (GL's: Vulkan's upper-left origin turns the tessellator's triangles the other way round, and the culling then kept the car's inside)
    VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vps.viewportCount = 1; vps.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.frontFace = VK_FRONT_FACE_CLOCKWISE; rs.lineWidth = 1;   // (OpenGL's counter-clockwise, seen through the unflipped y: docs/VULKAN.md section 1)
    VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = (VkSampleCountFlagBits)samples;
    VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    VkPipelineColorBlendAttachmentState ba[2] = {}; ba[0].colorWriteMask = 0xF;
    if (blendM != B_OFF) {
        ba[0].blendEnable = VK_TRUE; ba[0].colorBlendOp = ba[0].alphaBlendOp = VK_BLEND_OP_ADD;
        ba[0].srcColorBlendFactor = ba[0].srcAlphaBlendFactor = blendM == B_ALPHA ? VK_BLEND_FACTOR_SRC_ALPHA : VK_BLEND_FACTOR_ONE;
        ba[0].dstColorBlendFactor = ba[0].dstAlphaBlendFactor = blendM == B_ADD ? VK_BLEND_FACTOR_ONE : blendM == B_FOG ? VK_BLEND_FACTOR_SRC_ALPHA : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        if (keepA) { ba[0].srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; ba[0].dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; }
    }
    ba[1] = ba[0]; const VkFormat cfs[2] = { cf, cf2 }; const uint32_t nc = cf ? (cf2 ? 2 : 1) : 0;   // (as GL: one blend for every colour drawn)
    VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; cb.attachmentCount = nc; cb.pAttachments = ba;
    const VkDynamicState DYN[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_BIAS, VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE,
        VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE };
    VkPipelineDynamicStateCreateInfo dy = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dy.dynamicStateCount = 7; dy.pDynamicStates = DYN;
    VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = nc; ri.pColorAttachmentFormats = cfs;
    ri.depthAttachmentFormat = hasDepth ? depthFmt : VK_FORMAT_UNDEFINED;
    VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = ns; ci.pStages = st;
    ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pTessellationState = patches ? &ts : nullptr; ci.pViewportState = &vps; ci.pRasterizationState = &rs;
    ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &cb; ci.pDynamicState = &dy; ci.layout = p.pl;
    VkPipeline pp; check(vkCreateGraphicsPipelines(dev(), pcache, 1, &ci, nullptr, &pp), "vkCreateGraphicsPipelines"); pipes[key] = pp; return pp;
}

// ---- targets and rendering ----
static Tex color2Of(Target t) { Tex c2 = t ? tgt[t].color2 : 0; return c2 && tex[c2].img ? c2 : 0; }
static void attachments(Target t, Tex& c, int& face, Tex& d) {
    if (t == 0) { c = screenCol; face = 0; d = screenDep; return; }
    c = tgt[t].color; face = std::max(0, tgt[t].face); d = tgt[t].depth;
    if (c && !tex[c].img) c = 0; if (d && !tex[d].img) d = 0;
}
static void beginRendering(bool clearC, bool clearD) {
    rec(); endRendering(); Tex c, d; int face; attachments(cur, c, face, d);
    if (!c && !d) return;
    int w = c ? tex[c].w : tex[d].w, h = c ? tex[c].h : tex[d].h; if (c && d) { w = std::min(w, tex[d].w); h = std::min(h, tex[d].h); }
    VkRenderingAttachmentInfo ca[2] = { { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO } }, da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
    Tex c2 = c ? color2Of(cur) : 0; int nc = c ? (c2 ? 2 : 1) : 0;
    for (int k = 0; k < nc; k++) {
        Img& ci = tex[k ? c2 : c]; barrierImg(ci, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);   // (always: orders this pass after whatever wrote it before)
        ca[k].imageView = ci.att[k ? 0 : std::min(face, (int)ci.att.size() - 1)]; ca[k].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca[k].loadOp = clearC ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD; ca[k].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    }
    if (d) {
        barrierImg(tex[d], VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        da.imageView = tex[d].att[0]; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = clearD ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil = { 1.0f, 0 };
    }
    VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea = { { 0, 0 }, { (uint32_t)w, (uint32_t)h } }; ri.layerCount = 1;
    ri.colorAttachmentCount = (uint32_t)nc; ri.pColorAttachments = ca; ri.pDepthAttachment = d ? &da : nullptr;
    vkCmdBeginRendering(cmd, &ri); rendering = true;
    VkViewport vp = { 0, 0, (float)vpW, (float)vpH, 0, 1 }; vkCmdSetViewport(cmd, 0, 1, &vp);
    VkRect2D sc = { { 0, 0 }, { (uint32_t)w, (uint32_t)h } }; vkCmdSetScissor(cmd, 0, 1, &sc); dynDirty = true;
}
static bool isAttachment(Tex t) { if (!t) return false; Tex c, d; int f; attachments(cur, c, f, d); return t == c || t == d || (c && t == color2Of(cur)); }

// before a draw: the program's samplers' images readable (which may end this pass), the pass begun, the pipeline and
// descriptors bound. False: nothing to draw with. cap: capture the bound state instead of recording it on the frame's
// buffer (the barriers, the pass and the uniform copy still happen here; the binds go into the secondary buffers).
static bool prepare(int vl, bool patches, BoundState* cap = nullptr) {
    if (!curProg || !progs[curProg].d || progs[curProg].compute) return false;
    rec(); ProgObj& p = progs[curProg]; const vksh::ProgDesc* d = p.d;
    Tex use[64]; int ns = std::min<int>(d->nSmp, 64);
    for (int i = 0; i < ns; i++) {
        uint8_t k = d->smp[i].kind; int u = p.unit[i]; Tex t = u >= 0 && u < NUNITS ? units[u] : 0;
        if (t && (!tex[t].img || tex[t].samples > 1 || isAttachment(t))) t = 0;
        if (t) {
            const Img& im = tex[t];
            bool ok = k == vksh::S_2D ? im.kind == K_2D : k == vksh::S_CUBE ? im.kind == K_CUBE : k == vksh::S_2D_SHADOW ? (im.kind == K_2D && im.depth) : k == vksh::S_2D_ARRAY ? im.kind == K_ARRAY : false;
            if (!ok) t = 0;
        }
        if (!t) t = ph[k < 6 ? k : 0];
        use[i] = t;
        if (tex[t].layout != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL && k != vksh::S_IMAGE2D) { endRendering(); barrierImg(tex[t], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL); }
    }
    if (!rendering) beginRendering(false, false);
    if (!rendering) return false;
    Tex c, dp; int face; attachments(cur, c, face, dp);
    Tex c2 = c ? color2Of(cur) : 0;
    VkPipeline pp = pipeline(curProg, vl, c ? tex[c].fmt : VK_FORMAT_UNDEFINED, dp != 0, c ? tex[c].samples : tex[dp].samples, patches, c2 ? tex[c2].fmt : VK_FORMAT_UNDEFINED);
    bool dtest = dTest && dp, dwrite = dTest && dWrite && dp, off = offF != 0 || offU != 0;
    if (!cap) {
        if (pp != boundPipe) { vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pp); boundPipe = pp; }
        if (dynDirty) {
            vkCmdSetCullMode(cmd, cullOn ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE);
            vkCmdSetDepthTestEnable(cmd, dtest); vkCmdSetDepthWriteEnable(cmd, dwrite);   // (GL writes no depth with the test off)
            vkCmdSetDepthBiasEnable(cmd, off); vkCmdSetDepthBias(cmd, offU, 0, offF);
            dynDirty = false;
        }
    }
    VkWriteDescriptorSet w[65]; VkDescriptorBufferInfo bi; VkDescriptorImageInfo ii[64]; int nw = 0;
    if (d->blockSize) {
        if (p.dirty || p.epoch != epoch) { Alloc a = ring(d->blockSize, uboAlign); memcpy(a.p, p.block.data(), d->blockSize); p.ubuf = a.buf; p.uoff = a.off; p.epoch = epoch; p.dirty = false; }
        bi = { p.ubuf, p.uoff, d->blockSize };
        w[nw] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[nw].dstBinding = 0; w[nw].descriptorCount = 1; w[nw].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w[nw].pBufferInfo = &bi; nw++;
    }
    for (int i = 0; i < ns; i++) {
        uint8_t k = d->smp[i].kind; const Img& im = tex[use[i]];
        ii[i] = { samplerFor(im, k == vksh::S_2D_SHADOW), im.view, k == vksh::S_IMAGE2D ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        w[nw] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[nw].dstBinding = d->smp[i].binding; w[nw].descriptorCount = 1;
        w[nw].descriptorType = k == vksh::S_IMAGE2D ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[nw].pImageInfo = &ii[i]; nw++;
    }
    if (cap) {
        cap->pipe = pp; cap->pl = p.pl; cap->bi = bi; cap->nw = nw;
        for (int i = 0; i < ns; i++) cap->ii[i] = ii[i];
        for (int j = 0; j < nw; j++) { cap->w[j] = w[j]; if (w[j].pBufferInfo) cap->w[j].pBufferInfo = &cap->bi; if (w[j].pImageInfo) cap->w[j].pImageInfo = &cap->ii[(int)(w[j].pImageInfo - ii)]; }
        cap->cull = cullOn; cap->dtest = dtest; cap->dwrite = dwrite; cap->biasEn = off; cap->offF = offF; cap->offU = offU;
        cap->vp = { 0, 0, (float)vpW, (float)vpH, 0, 1 };
        int ww = c ? tex[c].w : tex[dp].w, hh = c ? tex[c].h : tex[dp].h; if (c && dp) { ww = std::min(ww, tex[dp].w); hh = std::min(hh, tex[dp].h); }
        cap->sc = { { 0, 0 }, { (uint32_t)ww, (uint32_t)hh } };
        cap->cf[0] = c ? tex[c].fmt : VK_FORMAT_UNDEFINED; cap->cf[1] = c2 ? tex[c2].fmt : VK_FORMAT_UNDEFINED; cap->nc = c ? (c2 ? 2 : 1) : 0;
        cap->df = dp ? depthFmt : VK_FORMAT_UNDEFINED; cap->samples = (VkSampleCountFlagBits)(c ? tex[c].samples : tex[dp].samples);
    } else if (nw) vkp::d.pushDescriptors(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p.pl, 0, nw, w);
    return true;
}
// record a captured bind and a run of indexed draws into any command buffer (the frame's, or a secondary's)
static void recordBound(VkCommandBuffer cb, const BoundState& s, const Range* r, int n) {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, s.pipe);
    vkCmdSetViewport(cb, 0, 1, &s.vp); vkCmdSetScissor(cb, 0, 1, &s.sc);
    vkCmdSetCullMode(cb, s.cull ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE);
    vkCmdSetDepthTestEnable(cb, s.dtest); vkCmdSetDepthWriteEnable(cb, s.dwrite);
    vkCmdSetDepthBiasEnable(cb, s.biasEn); vkCmdSetDepthBias(cb, s.offU, 0, s.offF);
    if (s.nw) vkp::d.pushDescriptors(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, s.pl, 0, s.nw, s.w);
    vkCmdBindVertexBuffers(cb, 0, 1, &s.vb, &s.voff);
    vkCmdBindIndexBuffer(cb, s.ib, 0, VK_INDEX_TYPE_UINT32);
    for (int i = 0; i < n; i++) if (r[i].count > 0) vkCmdDrawIndexed(cb, (uint32_t)r[i].count, 1, (uint32_t)r[i].first, 0, 0);
}
static void bindVerts(BufObj& b) {
    if (b.stream && b.epoch != epoch && !b.shadow.empty()) {   // (drawn again in a later frame: the ring's copy is gone, so from the kept one)
        Alloc a = ring(b.shadow.size(), 16); memcpy(a.p, b.shadow.data(), b.shadow.size()); b.vb = a.buf; b.vOff = a.off; b.epoch = epoch;
    }
    vkCmdBindVertexBuffers(cmd, 0, 1, &b.vb, &b.vOff);
}

// ---- the frame (plat::beginFrame / endFrame) and waiting ----
static void makeScreen(int w, int h) {
    w = std::max(1, w); h = std::max(1, h);
    if (screenCol && tex[screenCol].w == w && tex[screenCol].h == h) return;
    endRendering(); if (!screenCol) { screenCol = newTex(); screenDep = newTex(); }
    Img& c = tex[screenCol]; c.s = Sampler(); makeImage(c, RGBA8, K_2D, w, h, 1, 1, 1);
    Img& d = tex[screenDep]; makeImage(d, DEPTH24, K_RB, w, h, 1, 1, 1);
}
static void beginOne(VkCommandBuffer c) {   // (5.2.0 the next command buffer of a split frame)
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(c, &bi), "vkBeginCommandBuffer"); cmd = c; boundPipe = VK_NULL_HANDLE; dynDirty = true;
}
// 5.2.0 the ray tracing onto the compute queue: what is recorded so far closed (it signals semA), the ray tracer's
// commands into cmdC from here. false: not split (no compute queue, or a frame already split)
static bool asyncBegin() {
    if (!vkp::d.async || seg != 0 || !recording) return false;
    endRendering(); Frame& f = frames[slot]; check(vkEndCommandBuffer(f.cmd), "vkEndCommandBuffer"); beginOne(f.cmdC); seg = 1; return true;
}
static void asyncEnd() {   // (the ray tracing recorded: the graphics queue's work carries on in cmd2[0], not waiting for it)
    if (seg != 1) return; Frame& f = frames[slot]; check(vkEndCommandBuffer(f.cmdC), "vkEndCommandBuffer"); beginOne(f.cmd2[0]); seg = 2;
}
static void asyncJoin() {   // (the main pass next: from here the graphics queue waits for the ray tracing)
    if (seg != 2) return; endRendering(); Frame& f = frames[slot]; check(vkEndCommandBuffer(f.cmd2[0]), "vkEndCommandBuffer"); beginOne(f.cmd2[1]); seg = 3;
}
static void submit(VkSemaphore wait, VkSemaphore signal) {
    if (seg == 1) asyncEnd();
    endRendering(); if (tsOpen) { vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, tsPool, slot * 2 + 1); tsOpen = false; tsDone[slot] = true; }
    if (gpPool) gpCount[slot] = gpCur;
    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer"); recording = false;
    if (seg) {   // 5.2.0 the split frame: cmd (signals A) | the ray tracing on the compute queue (waits A, signals B) | cmd2[0] | cmd2[1] (waits B)
        Frame& f = frames[slot]; const bool joined = seg == 3; seg = 0; asyncFrames++;
        auto cbi = [](VkCommandBuffer c) { VkCommandBufferSubmitInfo x = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; x.commandBuffer = c; return x; };
        auto smi = [](VkSemaphore q) { VkSemaphoreSubmitInfo x = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; x.semaphore = q; x.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; return x; };
        VkCommandBufferSubmitInfo c1 = cbi(f.cmd), cc = cbi(f.cmdC), c2a = cbi(f.cmd2[0]), c2b = cbi(f.cmd2[1]);
        VkSemaphoreSubmitInfo sA = smi(f.semA), sB = smi(f.semB), wl[2] = { sB, smi(wait) }, sl = smi(signal);
        VkSubmitInfo2 s1 = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; s1.commandBufferInfoCount = 1; s1.pCommandBufferInfos = &c1; s1.signalSemaphoreInfoCount = 1; s1.pSignalSemaphoreInfos = &sA;
        VkSubmitInfo2 s2 = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; s2.commandBufferInfoCount = 1; s2.pCommandBufferInfos = &cc; s2.waitSemaphoreInfoCount = 1; s2.pWaitSemaphoreInfos = &sA; s2.signalSemaphoreInfoCount = 1; s2.pSignalSemaphoreInfos = &sB;
        VkSubmitInfo2 g[2] = { { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }, { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 } }; int ng = 0;
        if (joined) { g[ng].commandBufferInfoCount = 1; g[ng].pCommandBufferInfos = &c2a; ng++; }
        g[ng].commandBufferInfoCount = 1; g[ng].pCommandBufferInfos = joined ? &c2b : &c2a; g[ng].waitSemaphoreInfoCount = wait ? 2 : 1; g[ng].pWaitSemaphoreInfos = wl;
        if (signal) { g[ng].signalSemaphoreInfoCount = 1; g[ng].pSignalSemaphoreInfos = &sl; } ng++;
        check(vkQueueSubmit2(vkp::d.queue, 1, &s1, VK_NULL_HANDLE), "vkQueueSubmit2");
        check(vkQueueSubmit2(vkp::d.cqueue, 1, &s2, VK_NULL_HANDLE), "vkQueueSubmit2 (compute)");
        check(vkQueueSubmit2(vkp::d.queue, (uint32_t)ng, g, f.fence), "vkQueueSubmit2");
        cmd = f.cmd; return;
    }
    VkCommandBufferSubmitInfo cs = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cs.commandBuffer = cmd;
    VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO };
    ws.semaphore = wait; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = signal; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &cs;
    if (wait) { si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; } if (signal) { si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; }
    check(vkQueueSubmit2(vkp::d.queue, 1, &si, frames[slot].fence), "vkQueueSubmit2");
}
// everything recorded so far run to the end; recording goes on in the same frame (readRGBA, finish, big uploads)
static void flushWait() {
    if (!recording) return; submit(VK_NULL_HANDLE, VK_NULL_HANDLE); vkQueueWaitIdle(vkp::d.queue); if (vkp::d.cqueue && vkp::d.cqueue != vkp::d.queue) vkQueueWaitIdle(vkp::d.cqueue);
    Frame& f = frames[slot]; vkResetFences(dev(), 1, &f.fence);
    for (auto& fr : frames) runTrash(fr);   // (the queue is idle: nothing in flight uses them)
    resetRing(f); epoch++; pendingStaging = 0; beginCmd();
}
}   // namespace vk

static bool vkInit() {
    using namespace vk;
    VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = vkp::d.family; pi.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    for (auto& f : frames) {
        if (vkCreateCommandPool(dev(), &pi, nullptr, &f.pool) != VK_SUCCESS) return false;
        VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ai.commandPool = f.pool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 1;
        if (vkAllocateCommandBuffers(dev(), &ai, &f.cmd) != VK_SUCCESS || vkCreateFence(dev(), &fi, nullptr, &f.fence) != VK_SUCCESS || vkCreateSemaphore(dev(), &si, nullptr, &f.acquire) != VK_SUCCESS) return false;
        if (vkp::d.async) {   // 5.2.0 the split frame's command buffers and semaphores
            ai.commandBufferCount = 2; if (vkAllocateCommandBuffers(dev(), &ai, f.cmd2) != VK_SUCCESS) return false;
            VkCommandPoolCreateInfo cp = pi; cp.queueFamilyIndex = vkp::d.cfamily; if (vkCreateCommandPool(dev(), &cp, nullptr, &f.cpool) != VK_SUCCESS) return false;
            VkCommandBufferAllocateInfo ca = ai; ca.commandPool = f.cpool; ca.commandBufferCount = 1; if (vkAllocateCommandBuffers(dev(), &ca, &f.cmdC) != VK_SUCCESS) return false;
            if (vkCreateSemaphore(dev(), &si, nullptr, &f.semA) != VK_SUCCESS || vkCreateSemaphore(dev(), &si, nullptr, &f.semB) != VK_SUCCESS) return false;
        }
    }
    VkPipelineCacheCreateInfo ci = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO }; vkCreatePipelineCache(dev(), &ci, nullptr, &pcache);
    uboAlign = std::max<VkDeviceSize>(16, vkp::d.props.limits.minUniformBufferOffsetAlignment);
    if (vkp::d.props.limits.timestampComputeAndGraphics) { VkQueryPoolCreateInfo qi = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qi.queryType = VK_QUERY_TYPE_TIMESTAMP; qi.queryCount = NFRAMES * 2; if (vkCreateQueryPool(dev(), &qi, nullptr, &tsPool) != VK_SUCCESS) tsPool = VK_NULL_HANDLE;
        VkQueryPoolCreateInfo gi = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; gi.queryType = VK_QUERY_TYPE_TIMESTAMP; gi.queryCount = NFRAMES * GPMAX; if (vkCreateQueryPool(dev(), &gi, nullptr, &gpPool) != VK_SUCCESS) gpPool = VK_NULL_HANDLE; }
    const VkFormatFeatureFlags dw = VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    depthFmt = fmtCan(VK_FORMAT_X8_D24_UNORM_PACK32, dw) ? VK_FORMAT_X8_D24_UNORM_PACK32 : VK_FORMAT_D32_SFLOAT;   // (24 bits as GL's, so offset()'s units mean the same)
    makeScreen((int)vkp::d.swapExtent.width, (int)vkp::d.swapExtent.height);
    // placeholders, one a sampler kind: what an unbound unit reads (GL: black, alpha 1; a shadow map: lit)
    const Kind PK[6] = { K_2D, K_CUBE, K_2D, K_ARRAY, K_2D, K_2D };
    for (int k = 0; k < 6; k++) {
        ph[k] = newTex(); Img& im = tex[ph[k]]; im.s = Sampler();
        makeImage(im, k == vksh::S_2D_SHADOW ? DEPTH24 : RGBA8, PK[k], 1, 1, PK[k] == K_CUBE ? 6 : 1, 1, 1);
        rec(); barrierImg(im, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageSubresourceRange r = { (VkImageAspectFlags)(im.depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0, 1, 0, (uint32_t)im.layers };
        if (im.depth) { VkClearDepthStencilValue v = { 1, 0 }; vkCmdClearDepthStencilImage(cmd, im.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &v, 1, &r); }
        else { VkClearColorValue v = { { 0, 0, 0, 1 } }; vkCmdClearColorImage(cmd, im.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &v, 1, &r); }
        barrierImg(im, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    return true;
}
static void vkBeginFrame(int w, int h) {
    using namespace vk; rec();
    if (vkp::d.wantRecreate || (w > 0 && h > 0 && ((int)vkp::d.swapExtent.width != w || (int)vkp::d.swapExtent.height != h))) { if (w > 0 && h > 0) vkp::makeSwapchain(w, h); }
    if (w > 0 && h > 0) makeScreen(w, h);
}
static void vkEndFrame() {
    using namespace vk; rec(); endRendering(); Frame& f = frames[slot];
    int image = vkp::acquire(f.acquire);
    if (image >= 0) {
        Img& s = tex[screenCol]; barrierImg(s, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        Img sw; sw.img = vkp::d.swapImages[image]; sw.layout = VK_IMAGE_LAYOUT_UNDEFINED; barrierImg(sw, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        int dw = (int)vkp::d.swapExtent.width, dh = (int)vkp::d.swapExtent.height;
        VkImageBlit b = {}; b.srcSubresource = b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        b.srcOffsets[1] = { s.w, s.h, 1 }; b.dstOffsets[0] = { 0, dh, 0 }; b.dstOffsets[1] = { dw, 0, 1 };   // (flipped: the screen's row 0 is the bottom one)
        vkCmdBlitImage(cmd, s.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, sw.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, s.w == dw && s.h == dh ? VK_FILTER_NEAREST : VK_FILTER_LINEAR);
        barrierImg(sw, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
        submit(f.acquire, vkp::d.swapDone[image]); vkp::present(image);
    } else submit(VK_NULL_HANDLE, VK_NULL_HANDLE);
    slot = (slot + 1) % NFRAMES;
}

static void init() {}
static int maxSamples() {
    VkSampleCountFlags c = vkp::d.props.limits.framebufferColorSampleCounts & vkp::d.props.limits.framebufferDepthSampleCounts;
    int n = 0; for (int s = 1; s <= 64; s <<= 1) if (c & s) n = s; return n > 1 ? n : 0;
}
static int maxAniso() { return vkp::d.aniso ? (int)vkp::d.props.limits.maxSamplerAnisotropy : 1; }

// ---- textures ----
static void tex2D(Tex& t, Fmt f, int w, int h, const void* px, Sampler s) {
    using namespace vk; if (!t) t = newTex(); Img& im = tex[t];
    int levels = s.mips ? fullLevels(w, h) : 1;
    if (!im.img || im.gf != f || im.w != w || im.h != h || im.levels != levels || im.kind != K_2D || im.samples != 1) { rec(); endRendering(); makeImage(im, f, K_2D, w, h, 1, levels, 1); }
    im.s = s;
    if (px && f != DEPTH24) upload(im, px, 1);
}
static void tex2DArray(Tex& t, int w, int h, int layers, const void* rgba8, Sampler s) {
    using namespace vk; if (!t) t = newTex(); Img& im = tex[t]; rec(); endRendering();
    makeImage(im, RGBA8, K_ARRAY, w, h, layers, s.mips ? fullLevels(w, h) : 1, 1); im.s = s;
    if (rgba8) upload(im, rgba8, layers);
}
static void texCube(Tex& t, Fmt f, int size, Sampler s) {
    using namespace vk; if (!t) t = newTex(); Img& im = tex[t]; rec(); endRendering();
    makeImage(im, f, K_CUBE, size, size, 6, s.mips ? fullLevels(size, size) : 1, 1); im.s = s;
}
static void renderbuffer(Tex& t, Fmt f, int w, int h, int samples) {
    using namespace vk; if (!t) t = newTex(); Img& im = tex[t]; int n = std::max(1, samples);
    if (im.img && im.gf == f && im.w == w && im.h == h && im.samples == n) return;
    rec(); endRendering(); makeImage(im, f, K_RB, w, h, 1, 1, n);
}
static void aniso(Tex t, int n) { if (t) vk::tex[t].aniso = n; }
static void mips(Tex t) { if (t) vk::genMips(vk::tex[t]); }
static void bind(int unit, Tex t) { if (unit >= 0 && unit < vk::NUNITS) vk::units[unit] = t; }

// ---- targets ----
static void target(Target& t, Tex color, int face, Tex depth) {
    using namespace vk; if (!t) { tgt.push_back(TargetObj()); t = (Target)(tgt.size() - 1); }
    endRendering(); tgt[t] = { color, face, depth }; cur = t;   // (as GL: the target is now the one drawn into)
}
// 5.1 two colours drawn at once (the fragment shader's locations 0 and 1) and a depth: the ray tracer's G-buffer (rt_vk.h)
static void target2(Target& t, Tex color, Tex color2, Tex depth) { target(t, color, -1, depth); vk::tgt[t].color2 = color2; }
static void use(Target t, int w, int h) {
    using namespace vk;
    if (t != cur) endRendering();
    cur = t; vpW = w; vpH = h;
    if (rendering) { VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; vkCmdSetViewport(cmd, 0, 1, &vp); }
}
static void clear(bool color, bool depth) {
    using namespace vk; rec(); Tex c, d; int f; attachments(cur, c, f, d);
    if (!rendering) { beginRendering(color, depth); return; }
    VkClearAttachment a[3]; uint32_t n = 0;
    if (color && c) { a[n] = {}; a[n].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; a[n].colorAttachment = 0; n++; }
    if (color && c && color2Of(cur)) { a[n] = {}; a[n].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; a[n].colorAttachment = 1; n++; }
    if (depth && d) { a[n] = {}; a[n].aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT; a[n].clearValue.depthStencil = { 1, 0 }; n++; }
    int w = c ? tex[c].w : d ? tex[d].w : 0, h = c ? tex[c].h : d ? tex[d].h : 0; if (c && d) { w = std::min(w, tex[d].w); h = std::min(h, tex[d].h); }
    VkClearRect r = { { { 0, 0 }, { (uint32_t)w, (uint32_t)h } }, 0, 1 }; if (n) vkCmdClearAttachments(cmd, n, a, 1, &r);
}
namespace vk {
// colour (resolved when multisampled) from one image to another, w x h from the corner
static void copyColor(Img& s, Img& d, int w, int h, int dLayer) {
    barrierImg(s, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL); barrierImg(d, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    w = std::min(w, std::min(s.w, d.w)); h = std::min(h, std::min(s.h, d.h));
    VkImageSubresourceLayers sl = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }, dl = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (uint32_t)dLayer, 1 };
    if (s.samples > 1 && s.fmt == d.fmt) { VkImageResolve r = {}; r.srcSubresource = sl; r.dstSubresource = dl; r.extent = { (uint32_t)w, (uint32_t)h, 1 }; vkCmdResolveImage(cmd, s.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, d.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r); }
    else if (s.samples == d.samples && s.fmt == d.fmt) { VkImageCopy c = {}; c.srcSubresource = sl; c.dstSubresource = dl; c.extent = { (uint32_t)w, (uint32_t)h, 1 }; vkCmdCopyImage(cmd, s.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, d.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c); }
    else if (s.samples == 1 && d.samples == 1) { VkImageBlit b = {}; b.srcSubresource = sl; b.dstSubresource = dl; b.srcOffsets[1] = b.dstOffsets[1] = { w, h, 1 }; vkCmdBlitImage(cmd, s.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, d.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST); }
}
static void copyDepthImg(Tex sT, Tex dT, int w, int h) {
    Img& s = tex[sT]; Img& d = tex[dT];
    w = std::min(w, std::min(s.w, d.w)); h = std::min(h, std::min(s.h, d.h));
    if (s.samples > 1 && d.samples == 1) {   // (a depth resolve: a pass that draws nothing, sample 0 of each pixel kept)
        barrierImg(s, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL); barrierImg(d, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = s.att[0]; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.resolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT; da.resolveImageView = d.att[0]; da.resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea = { { 0, 0 }, { (uint32_t)w, (uint32_t)h } }; ri.layerCount = 1; ri.pDepthAttachment = &da;
        vkCmdBeginRendering(cmd, &ri); vkCmdEndRendering(cmd); return;
    }
    if (s.samples != d.samples) return;
    barrierImg(s, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL); barrierImg(d, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkImageCopy c = {}; c.srcSubresource = c.dstSubresource = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 0, 1 }; c.extent = { (uint32_t)w, (uint32_t)h, 1 };
    vkCmdCopyImage(cmd, s.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, d.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
}
}   // namespace vk
static void resolve(Target from, Target to, int w, int h) {
    using namespace vk; rec(); endRendering(); Tex sc, sd, dc, dd; int sf, df; attachments(from, sc, sf, sd); attachments(to, dc, df, dd);
    if (sc && dc) copyColor(tex[sc], tex[dc], w, h, df);
}

// ---- geometry ----
static void buffer(Buf& b, Layout l) { vk::BufObj o; o.layout = l; vk::buf.push_back(o); b = (Buf)(vk::buf.size() - 1); }
static void data(Buf b, const void* p, size_t bytes, bool stream) {
    using namespace vk; BufObj& o = buf[b];
    if (stream) {
        if (o.vb && !o.stream) dropBuffer(o.vb, o.vm);
        o.stream = true; Alloc a = ring(bytes, 16); memcpy(a.p, p, bytes); o.vb = a.buf; o.vOff = a.off; o.epoch = epoch;
        o.shadow.assign((const uint8_t*)p, (const uint8_t*)p + bytes); return;
    }
    rec(); if (o.vb && !o.stream) dropBuffer(o.vb, o.vm);   // (still read by frames in flight: freed after them)
    o.stream = false; o.shadow.clear();
    makeBuffer(bytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, o.vb, o.vm); o.vOff = 0;
    void* m; vkMapMemory(dev(), o.vm, 0, VK_WHOLE_SIZE, 0, &m); memcpy(m, p, bytes); vkUnmapMemory(dev(), o.vm);
}
static void draw(Buf b, int first, int n) {
    using namespace vk; if (n <= 0 || !buf[b].vb || skipDraw) return;
    if (!prepare(buf[b].layout, false)) return; bindVerts(buf[b]); vkCmdDraw(cmd, (uint32_t)n, 1, (uint32_t)first, 0);
}
static void mesh(Buf& b, const void* v, int nv, const uint32_t* idx, int ni) {
    using namespace vk; if (!b) { BufObj o; o.layout = L_MESH; o.mesh = true; buf.push_back(o); b = (Buf)(buf.size() - 1); }
    BufObj& o = buf[b]; rec(); endRendering(); if (o.stream) { o.vb = VK_NULL_HANDLE; o.vm = VK_NULL_HANDLE; o.shadow.clear(); } dropBuffer(o.vb, o.vm); dropBuffer(o.ib, o.im); o.mesh = true; o.layout = L_MESH; o.stream = false; o.vOff = 0;
    VkDeviceSize vb = (VkDeviceSize)std::max(nv, 1) * 48, ib = (VkDeviceSize)std::max(ni, 1) * 4;
    makeBuffer(vb, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, o.vb, o.vm);
    makeBuffer(ib, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, o.ib, o.im);
    Alloc a = staging(vb + ib); if (nv) memcpy(a.p, v, (size_t)nv * 48); if (ni) memcpy(a.p + vb, idx, (size_t)ni * 4);
    VkBufferCopy c1 = { a.off, 0, vb }, c2 = { a.off + vb, 0, ib };
    vkCmdCopyBuffer(cmd, a.buf, o.vb, 1, &c1); vkCmdCopyBuffer(cmd, a.buf, o.ib, 1, &c2); barrierMem();
    if (pendingStaging > (256u << 20)) flushWait();
}
// 6.9.4 a mesh whose points move every frame: from the frame's ring, its indices kept while they are as many. mesh() makes new memory and breaks off the pass each time
static void meshStream(Buf& b, const void* v, int nv, const uint32_t* idx, int ni, bool same) {
    using namespace vk; if (nv <= 0 || ni <= 0) return; if (!b || !same) mesh(b, v, nv, idx, ni); data(b, v, (size_t)nv * 48, true); }
// 3.6.5 a mesh in two steps (as gfx_gl.h: preparing keeps a copy; committing is the upload)
struct MeshPrep { std::vector<uint8_t> v; std::vector<uint32_t> i; int nv = 0, ni = 0; };
static void meshPrepare(MeshPrep& out, const void* v, int nv, const uint32_t* idx, int ni) { out.nv = nv; out.ni = ni; out.v.assign((const uint8_t*)v, (const uint8_t*)v + (size_t)nv * 48); out.i.assign(idx, idx + ni); }
static void meshCommit(Buf& b, MeshPrep& p) { mesh(b, p.v.data(), p.nv, p.i.data(), p.ni); p = MeshPrep(); }
static bool tex2DSome(Tex& t, Fmt f, int w, int h, const void* px, Sampler s, int& row, int) { tex2D(t, f, w, h, px, s); row = h; return true; }
static bool meshCommitSome(Buf& b, MeshPrep& p, int) { meshCommit(b, p); return true; }
static void drawMeshRange(Buf b, int first, int ni) {
    using namespace vk; if (ni <= 0 || !buf[b].ib || skipDraw) return;
    if (!prepare(L_MESH, false)) return; bindVerts(buf[b]); vkCmdBindIndexBuffer(cmd, buf[b].ib, 0, VK_INDEX_TYPE_UINT32); vkCmdDrawIndexed(cmd, (uint32_t)ni, 1, (uint32_t)first, 0, 0);
}
static void drawMesh(Buf b, int ni) { drawMeshRange(b, 0, ni); }
// 5.1.4 many ranges of one mesh (the world's visible cells): neighbouring runs joined into one draw, then recorded with a
// single bind. Culling skips the cells outside the view and the merge cuts the draw count; both leave the picture the same.
static void drawMeshRanges(Buf b, const Range* r, int n) {
    using namespace vk; if (n <= 0 || !buf[b].ib || skipDraw) return;
    static std::vector<Range> merged; merged.clear();
    for (int i = 0; i < n; i++) { if (r[i].count <= 0) continue;
        if (!merged.empty() && merged.back().first + merged.back().count == r[i].first) merged.back().count += r[i].count; else merged.push_back(r[i]); }
    int nm = (int)merged.size(); if (!nm) return;
    BoundState cap; if (!prepare(L_MESH, false, &cap)) return;
    bindVerts(buf[b]); cap.vb = buf[b].vb; cap.voff = buf[b].vOff; cap.ib = buf[b].ib;
    recordBound(cmd, cap, merged.data(), nm);
    dynDirty = true; boundPipe = VK_NULL_HANDLE;
}
static void drawFull() { if (!vk::skipDraw && vk::prepare(3, false)) vkCmdDraw(vk::cmd, 3, 1, 0, 0); }

// ---- state (depth test, write, cull and offset are dynamic state; blend is in the pipeline's key) ----
static void depthTest(bool on) { if (vk::dTest != on) { vk::dTest = on; vk::dynDirty = true; } }
static void depthWrite(bool on) { if (vk::dWrite != on) { vk::dWrite = on; vk::dynDirty = true; } }
static void blend(Blend m) { vk::blendM = m; }
static void keepAlpha(bool on) { vk::keepA = on; }
static void offset(float factor, float units) { vk::offF = factor; vk::offU = units; vk::dynDirty = true; }
static void cull(bool on) { if (vk::cullOn != on) { vk::cullOn = on; vk::dynDirty = true; } }
static void readRGBA(int w, int h, unsigned char* out) {   // the screen, bottom row first (its row 0 is: no flip)
    using namespace vk; rec(); endRendering(); Img& s = tex[screenCol]; w = std::min(w, s.w); h = std::min(h, s.h);
    VkDeviceSize need = (VkDeviceSize)w * h * 4;
    if (need > readSize) { if (readBuf) { vkDeviceWaitIdle(dev()); vkDestroyBuffer(dev(), readBuf, nullptr); vkFreeMemory(dev(), readMem, nullptr); }
        makeBuffer(need, VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT, readBuf, readMem); readSize = need; }
    barrierImg(s, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkBufferImageCopy c = {}; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { (uint32_t)w, (uint32_t)h, 1 };
    vkCmdCopyImageToBuffer(cmd, s.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readBuf, 1, &c); barrierMem();
    flushWait(); void* m; vkMapMemory(dev(), readMem, 0, need, 0, &m); memcpy(out, m, need); vkUnmapMemory(dev(), readMem);
}
// 5.1 compute (the sea's ripple simulation, watersim.h): an R32F image a compute shader writes and the sea samples,
// cleared to 0; and a dispatch of a compute program with its block, its samplers (by unit, as a draw) and its images by name
namespace vk {
// a 2D image of one level that compute shaders write (storage) and draws sample, in `fmt`; attach: drawn into as well
// (5.1 the ripple simulation's; the ray tracer's G-buffer and results, rt_vk.h). Its layout as made: UNDEFINED
static void storageImage(Tex& t, VkFormat fmt, int w, int h, bool attach) {
    if (!t) t = newTex(); Img& im = tex[t]; rec(); endRendering(); dropImage(im);
    im.gf = R16F; im.fmt = fmt; im.kind = K_2D; im.depth = false; im.w = w; im.h = h; im.layers = 1; im.levels = 1; im.samples = 1; im.s = Sampler();
    VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = im.fmt; ci.extent = { (uint32_t)w, (uint32_t)h, 1 };
    ci.mipLevels = 1; ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT | (attach ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : 0);
    ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE; shared(ci);   // (5.2.0 the ray tracer's images: both queues)
    check(vkCreateImage(dev(), &ci, nullptr, &im.img), "vkCreateImage");
    VkMemoryRequirements r; vkGetImageMemoryRequirements(dev(), im.img, &r);
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    check(vkAllocateMemory(dev(), &ai, nullptr, &im.mem), "vkAllocateMemory"); vkBindImageMemory(dev(), im.img, im.mem, 0);
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = im.img; vi.format = im.fmt; vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; check(vkCreateImageView(dev(), &vi, nullptr, &im.view), "vkCreateImageView");
    if (attach) { im.att.resize(1); check(vkCreateImageView(dev(), &vi, nullptr, &im.att[0]), "vkCreateImageView"); }
    im.layout = VK_IMAGE_LAYOUT_UNDEFINED;
}
}   // namespace vk
static void texStorageR32F(Tex& t, int w, int h) {
    using namespace vk; storageImage(t, VK_FORMAT_R32_SFLOAT, w, h, false); Img& im = tex[t];
    barrierImg(im, VK_IMAGE_LAYOUT_GENERAL); VkClearColorValue z = {}; VkImageSubresourceRange rr = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCmdClearColorImage(cmd, im.img, VK_IMAGE_LAYOUT_GENERAL, &z, 1, &rr); barrierImg(im, VK_IMAGE_LAYOUT_GENERAL);
}
struct ImgArg { const char* name; Tex t; };
static void dispatch(uint32_t prog, int gx, int gy, const ImgArg* imgs, int nImg) {
    using namespace vk; if (!prog || prog >= progs.size() || !progs[prog].compute || !progs[prog].d) return; ProgObj& p = progs[prog]; const vksh::ProgDesc* d = p.d;
    rec(); endRendering(); int ns = std::min<int>(d->nSmp, 64); Tex use[64];
    for (int i = 0; i < ns; i++) { const vksh::Smp& sm = d->smp[i]; Tex t = 0;
        if (sm.kind == vksh::S_IMAGE2D) { for (int k = 0; k < nImg; k++) if (!strcmp(imgs[k].name, sm.name)) t = imgs[k].t; if (!t || !tex[t].img) return; barrierImg(tex[t], VK_IMAGE_LAYOUT_GENERAL); }
        else { int u = p.unit[i]; t = u >= 0 && u < NUNITS ? units[u] : 0; if (!t || !tex[t].img || tex[t].samples > 1) t = ph[sm.kind < 6 ? sm.kind : 0];
            if (tex[t].layout != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) barrierImg(tex[t], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL); }
        use[i] = t; }
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, p.cpipe); boundPipe = VK_NULL_HANDLE;
    VkWriteDescriptorSet w[65]; VkDescriptorBufferInfo bi; VkDescriptorImageInfo ii[64]; int nw = 0;
    if (d->blockSize) { Alloc a = ring(d->blockSize, uboAlign); memcpy(a.p, p.block.data(), d->blockSize); bi = { a.buf, a.off, d->blockSize };
        w[nw] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[nw].dstBinding = 0; w[nw].descriptorCount = 1; w[nw].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w[nw].pBufferInfo = &bi; nw++; }
    for (int i = 0; i < ns; i++) { const vksh::Smp& sm = d->smp[i]; const Img& im = tex[use[i]]; const bool st = sm.kind == vksh::S_IMAGE2D;
        ii[i] = { st ? VK_NULL_HANDLE : samplerFor(im, sm.kind == vksh::S_2D_SHADOW), im.view, st ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        w[nw] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[nw].dstBinding = sm.binding; w[nw].descriptorCount = 1;
        w[nw].descriptorType = st ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[nw].pImageInfo = &ii[i]; nw++; }
    if (nw) vkp::d.pushDescriptors(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, p.pl, 0, nw, w);
    vkCmdDispatch(cmd, (uint32_t)gx, (uint32_t)gy, 1); barrierMem();
}
static void finish() { vk::flushWait(); }
// 5.1.5 mark a pass boundary on the GPU timeline; the span to the next mark is timed under this name (--prof prints it)
static void gpuMark(const char* name) {
    using namespace vk; if (!gpPool || !recording || gpCur >= GPMAX || seg == 1) return;   // (5.2.0 not on the compute queue: its time is the ray tracer's own, RT GPU)
    vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, gpPool, slot * GPMAX + gpCur);
    gpName[slot][gpCur] = name; gpCur++;
}
static void gpuPassPrint() {
    using namespace vk; if (!nGpuPass) return;
    printf("gpu: %.2f ms a frame on the GPU (whole frame %.2f ms)\n", [&]{ float s = 0; for (int i = 0; i < nGpuPass; i++) s += gpuPass[i].ms; return s; }(), gpuFrameMs);
    int idx[GPMAX]; for (int i = 0; i < nGpuPass; i++) idx[i] = i;
    std::sort(idx, idx + nGpuPass, [](int a, int b) { return gpuPass[a].ms > gpuPass[b].ms; });
    for (int j = 0; j < nGpuPass; j++) printf("  %-22s %7.3f ms\n", gpuPass[idx[j]].name, gpuPass[idx[j]].ms);
}
}   // namespace gfx

// ---- shaders (docs/VULKAN.md: each program's uniforms live in its CPU copy of the block U, copied at each draw) ----
struct Prog {
    uint32_t id = 0;   // (an index into gfx::vk::progs; 0: none)
    void use() { gfx::vk::curProg = (int)id; }
    bool has(const char* n) { if (!id) return false; auto& p = gfx::vk::progs[id]; std::string s = base(n); return p.uni.count(s) || p.smp.count(s); }
    void f1(const char* n, float v) { put(n, vksh::T_FLOAT, &v, 4, 1); }
    void f2(const char* n, float a, float b) { float v[2] = { a, b }; put(n, vksh::T_VEC2, v, 8, 1); }
    uint32_t tgt() const { return gfx::vk::curProg ? (uint32_t)gfx::vk::curProg : id; }   // (as glUniform: the program in use takes it, whichever Prog it was set through, so the game draws the same on both)
    void i2(const char* n, int a, int b) { int v[2] = { a, b }; put(n, vksh::T_IVEC2, v, 8, 1); }   // (5.1 the water sim's uShiftCur/uShiftPrev)
    void i1(const char* n, int v) {
        if (!id) return; auto& p = gfx::vk::progs[tgt()]; auto it = p.smp.find(n);
        if (it != p.smp.end()) { p.unit[it->second] = v; return; }
        put(n, vksh::T_INT, &v, 4, 1);
    }
    void v3(const char* n, V3 v) { float f[3] = { v.x, v.y, v.z }; put(n, vksh::T_VEC3, f, 12, 1); }
    void v4(const char* n, float a, float b, float c, float d) { float v[4] = { a, b, c, d }; put(n, vksh::T_VEC4, v, 16, 1); }
    void v4n(const char* n, int count, const float* v) { put(n, vksh::T_VEC4, v, 16, count); }
    void m4(const char* n, const M4& m) { put(n, vksh::T_MAT4, m.m, 64, 1); if (g_rtRec && n[1] == 'M' && !strcmp(n, "uModel")) g_rtModel = m; }
private:
    static std::string base(const char* n) { const char* b = strchr(n, '['); return b ? std::string(n, b - n) : std::string(n); }
    // name, or name[i]: count elements of size bytes at the member's offset (+ i strides); the wrong type is ignored, as GL
    void put(const char* n, uint8_t type, const void* v, int size, int count) {
        if (!id) return; auto& p = gfx::vk::progs[tgt()]; if (!p.d) return;
        const char* br = strchr(n, '['); int idx = br ? atoi(br + 1) : 0;
        auto it = p.uni.find(br ? std::string(n, br - n) : std::string(n)); if (it == p.uni.end()) return;
        const vksh::Uni& u = p.d->uni[it->second]; if (u.type != type || idx < 0 || idx >= u.count) return;
        int stride = u.count > 1 ? u.stride : size; count = std::min(count, (int)u.count - idx);
        for (int i = 0; i < count; i++) {
            size_t o = u.off + (size_t)(idx + i) * stride; if (o + size > p.block.size()) break;
            memcpy(p.block.data() + o, (const uint8_t*)v + (size_t)i * size, size);
        }
        p.dirty = true;
    }
};
static Prog makeProg(const char* name, const char* vs, const char* fsCommon, const char* fs) { const char* parts[3] = { vs, fsCommon, fs }; Prog p; p.id = (uint32_t)gfx::vk::makeProgObj(name, parts, 3); return p; }
static Prog makeProgTess(const char* vs, const char* tcs, const char* tes, const char* fsCommon, const char* fs) { const char* parts[5] = { vs, tcs, tes, fsCommon, fs }; Prog p; p.id = (uint32_t)gfx::vk::makeProgObj("(tessellated)", parts, 5); return p; }
static Prog makeCompute(const char* src) { const char* parts[1] = { src }; Prog p; p.id = (uint32_t)gfx::vk::makeProgObj("(compute)", parts, 1); return p; }
static void copyDepth(gfx::Target from, gfx::Target to, int w, int h) {
    using namespace gfx::vk; rec(); endRendering(); gfx::Tex sc, sd, dc, dd; int sf, df; attachments(from, sc, sf, sd); attachments(to, dc, df, dd);
    if (sd && dd) copyDepthImg(sd, dd, w, h);
}
static void copyTarget(gfx::Target from, gfx::Target to, int w, int h) {
    using namespace gfx::vk; rec(); endRendering(); gfx::Tex sc, sd, dc, dd; int sf, df; attachments(from, sc, sf, sd); attachments(to, dc, df, dd);
    if (sc && dc) copyColor(tex[sc], tex[dc], w, h, df);
    if (sd && dd) copyDepthImg(sd, dd, w, h);
}
static void drawMeshPatches(gfx::Buf b, int ni) {
    using namespace gfx::vk; if (ni <= 0 || !buf[b].ib || !curProg || !progs[curProg].tess || skipDraw) return;
    if (!prepare(gfx::L_MESH, true)) return; bindVerts(buf[b]); vkCmdBindIndexBuffer(cmd, buf[b].ib, 0, VK_INDEX_TYPE_UINT32); vkCmdDrawIndexed(cmd, (uint32_t)ni, 1, 0, 0, 0);
}
