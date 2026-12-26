// rt_vk.h - the -DFCF_RT implementation of rt.h: Vulkan ray queries feeding the OpenGL renderer.
//
// Per frame (render() in game.cpp):
//   1. the shadow-map pass runs as before; while it draws, Mesh::draw records (mesh, uModel) as ray-tracing
//      instances. So whatever casts a shadow-map shadow casts a ray-traced one, and nothing else.
//   2. beginGbuffer(): GL draws world positions and normals for the visible scene at the trace resolution, into
//      images whose memory belongs to Vulkan (GL_EXT_memory_object).
//   3. trace(): GL hands the images over (GL_EXT_semaphore, or glFinish where the driver has no shared semaphores),
//      Vulkan builds any new BLAS, rebuilds the TLAS from this frame's instances, runs trace.comp and denoise.comp,
//      and hands the visibility image back. GL binds it to unit RT_UNIT_VIS (8) and the positions to RT_UNIT_POS (4).
//   4. the main pass samples them in shadow() (shaders.h).
// 5.1 In the Vulkan build (-DFCF_GFX_VK, docs/VULKAN.md) there is no GL: the same tracer runs on the renderer's own device
// (platform_vk.h turns its extensions on), its images are the renderer's (gfx_vk.h storageImage), the G-buffer is a
// target of two colours the renderer draws, and builds and dispatches go into the frame's command buffer (gfx::vk::cmd)
// between the G-buffer and the main pass, so the queue keeps them in order: no hand-over, no waiting, no CPU copy.
#pragma once
#ifndef FCF_GFX_VK
#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif
#ifdef _WIN32
#define VK_USE_PLATFORM_WIN32_KHR
#endif
#endif
#include <vulkan/vulkan.h>
#include <unordered_map>
#include <array>
#include "../data/rt_spirv.h"

#ifndef APIENTRY
#define APIENTRY
#endif

namespace rt {
namespace detail {

// ---------------------------------------------------------------- entry points
#define RT_VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties)
#define RT_VK_INSTANCE(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceProperties2) \
    X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkEnumerateDeviceExtensionProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkGetPhysicalDeviceImageFormatProperties2) \
    X(vkGetPhysicalDeviceExternalSemaphoreProperties)
#define RT_VK_DEVICE(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) \
    X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkQueueSubmit) X(vkDeviceWaitIdle) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) \
    X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) \
    X(vkAllocateMemory) X(vkFreeMemory) X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) \
    X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateShaderModule) \
    X(vkDestroyShaderModule) X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreatePipelineLayout) \
    X(vkDestroyPipelineLayout) X(vkCreateComputePipelines) X(vkDestroyPipeline) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) \
    X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdPushConstants) \
    X(vkCmdDispatch) X(vkCmdPipelineBarrier) X(vkCmdCopyImage) X(vkCmdClearColorImage) X(vkCmdWriteTimestamp) X(vkCmdResetQueryPool) \
    X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkGetQueryPoolResults) X(vkGetBufferDeviceAddress) \
    X(vkCreateAccelerationStructureKHR) X(vkDestroyAccelerationStructureKHR) X(vkGetAccelerationStructureBuildSizesKHR) \
    X(vkCmdBuildAccelerationStructuresKHR) X(vkGetAccelerationStructureDeviceAddressKHR)
#if defined(FCF_GFX_VK)
static const int RT_NF = gfx::vk::NFRAMES;   // (5.1 the renderer's frames in flight: what the CPU writes a frame (instances, lights, a body's pose) one copy each)
#elif defined(_WIN32)
#define RT_VK_EXPORT(X) X(vkGetMemoryWin32HandleKHR)
#define RT_VK_SEMEXPORT(X) X(vkGetSemaphoreWin32HandleKHR)
static const char* RT_EXT_MEM = VK_KHR_EXTERNAL_MEMORY_WIN32_EXTENSION_NAME, * RT_EXT_SEM = VK_KHR_EXTERNAL_SEMAPHORE_WIN32_EXTENSION_NAME;
static const VkExternalMemoryHandleTypeFlagBits RT_MEM_HANDLE = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
static const VkExternalSemaphoreHandleTypeFlagBits RT_SEM_HANDLE = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT;
static const char* RT_GL_MEM = "GL_EXT_memory_object_win32", * RT_GL_SEM = "GL_EXT_semaphore_win32";
#else
#define RT_VK_EXPORT(X) X(vkGetMemoryFdKHR)
#define RT_VK_SEMEXPORT(X) X(vkGetSemaphoreFdKHR)
static const char* RT_EXT_MEM = VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME, * RT_EXT_SEM = VK_KHR_EXTERNAL_SEMAPHORE_FD_EXTENSION_NAME;
static const VkExternalMemoryHandleTypeFlagBits RT_MEM_HANDLE = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
static const VkExternalSemaphoreHandleTypeFlagBits RT_SEM_HANDLE = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT;
static const char* RT_GL_MEM = "GL_EXT_memory_object_fd", * RT_GL_SEM = "GL_EXT_semaphore_fd";
#endif
#ifndef FCF_GFX_VK
static const int RT_NF = 2;   // (the frames in flight: the trace's own command buffers)
#endif
#ifndef FCF_GFX_VK   // (5.1 the Vulkan build calls vk_loader.h's, the renderer's: its FCF_VK_DEVICE and FCF_VK_DEVICE_RT lists)
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr = nullptr;
#define X(n) static PFN_##n n = nullptr;
RT_VK_GLOBAL(X) RT_VK_INSTANCE(X) RT_VK_DEVICE(X) RT_VK_EXPORT(X) RT_VK_SEMEXPORT(X)
#undef X
#endif

#ifndef FCF_GFX_VK
// GL_EXT_memory_object / GL_EXT_semaphore. Declared here because older glext.h headers (MinGW) lack them.
#define RT_GL_UUID_SIZE 16
#define RT_GL_TEXTURE_TILING 0x9580
#define RT_GL_DEDICATED_MEMORY_OBJECT 0x9581
#define RT_GL_OPTIMAL_TILING 0x9584
#define RT_GL_HANDLE_TYPE_OPAQUE_FD 0x9586
#define RT_GL_HANDLE_TYPE_OPAQUE_WIN32 0x9587
#define RT_GL_LAYOUT_GENERAL 0x958D
#define RT_GL_NUM_DEVICE_UUIDS 0x9596
#define RT_GL_DEVICE_UUID 0x9597
struct GLfn {
    void (APIENTRY* CreateMemoryObjects)(GLsizei, GLuint*);
    void (APIENTRY* DeleteMemoryObjects)(GLsizei, const GLuint*);
    void (APIENTRY* MemoryObjectParameteriv)(GLuint, GLenum, const GLint*);
    void (APIENTRY* TexStorageMem2D)(GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLuint, GLuint64);
    void (APIENTRY* GetUnsignedBytei_v)(GLenum, GLuint, GLubyte*);
    void (APIENTRY* ImportMemoryFd)(GLuint, GLuint64, GLenum, GLint);
    void (APIENTRY* ImportMemoryWin32Handle)(GLuint, GLuint64, GLenum, void*);
    void (APIENTRY* GenSemaphores)(GLsizei, GLuint*);
    void (APIENTRY* DeleteSemaphores)(GLsizei, const GLuint*);
    void (APIENTRY* ImportSemaphoreFd)(GLuint, GLenum, GLint);
    void (APIENTRY* ImportSemaphoreWin32Handle)(GLuint, GLenum, void*);
    void (APIENTRY* SignalSemaphore)(GLuint, GLuint, const GLuint*, GLuint, const GLuint*, const GLenum*);
    void (APIENTRY* WaitSemaphore)(GLuint, GLuint, const GLuint*, GLuint, const GLuint*, const GLenum*);
    void (APIENTRY* DrawBuffers)(GLsizei, const GLenum*);
};
static GLfn gl = {};
#endif

// ---------------------------------------------------------------- state
#ifdef FCF_GFX_VK
struct Img { VkImage img = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkImageView view = VK_NULL_HANDLE; gfx::Tex tex = 0; };   // (5.1 the renderer's image: img and view copied from it when made; mem its)
#else
struct Img { VkImage img = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkImageView view = VK_NULL_HANDLE; GLuint tex = 0, memObj = 0; };
#endif
struct Buf { VkBuffer buf = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkDeviceSize size = 0; void* map = nullptr; VkDeviceAddress addr = 0; };
struct Blas { std::vector<float> pos; std::vector<uint32_t> idx; Buf in, store; VkAccelerationStructureKHR as = VK_NULL_HANDLE; VkDeviceAddress addr = 0;
               std::vector<uint32_t> mat; uint32_t matOff = 0; bool placed = false;   // (6.9.8 its looks are in S.mats, at matOff)
              
               bool dyn = false, refit = false; uint32_t seen = 0; Buf dynIn[RT_NF]; uint32_t dnv = 0, dni = 0; };   // (3.9.7 dyn: posed every frame (a body): built to be refitted in place, refit: new positions to refit it to, dynIn: their buffers, one a frame in flight)   // (3.7 mat: two words a triangle, its colour and normal, for the bounce light; matOff: where they start in S.mats)
struct Inst { const void* key; float m[12]; };
struct Preset { float scale, tMax, aoDist, sunTan; int feat; float skyDist; };   // (3.7.2 feat 8: the sky's light looks skyDist m for what is overhead; 16: light through the fog)
//   // (3.7 feat: 1 the lamps', neon's and headlights' light traced, 2 the bounce; 3.7.1 4 refraction through the sea)
// SHADOW_CONTRACT.md, "Preset numbers". uSunAngle 0.004 rad on every preset; the trace takes its tangent.
static const Preset PRESETS[4] = { { 0, 0, 0, 0, 0 }, { 0.5f, 400, 0, 0.004f, 0, 0 }, { 1.0f, 400, 1.5f, 0.010f, 1 | 4 | 8 | 16, 25 }, { 1.0f, 600, 2.0f, 0.010f, 3 | 4 | 8 | 16, 40 } };   // (3.7.2 Medium and High: the sun's disc 0.010, from 0.004: a shadow pin-sharp where a pole meets the ground and softer the further it falls)
//   // (3.7.1 4: the sea's refraction)
static const int RT_LBLOCK = 68;   // (3.7.2 68: then the camera's inverse matrix, for the fog's rays through the sky's pixels)
// was 66:   // (3.7.1 a frame's block in the lights buffer, in lights: 64 lights, then 6 vec4 of fallen buildings' lots)
static const int RT_MAXL = 64;   // (3.7 the lights traced a frame: the nearest that matter, picked on the CPU)

static struct State {
    bool deep = false; bool tried = false, ok = false; char why[200] = "NOT STARTED"; char gpu[256] = "";
    void* lib = nullptr; bool discrete = false;
    VkInstance inst = VK_NULL_HANDLE; VkPhysicalDevice pd = VK_NULL_HANDLE; VkDevice dev = VK_NULL_HANDLE; VkQueue q = VK_NULL_HANDLE; uint32_t qf = 0;
    VkPhysicalDeviceMemoryProperties memProps = {}; VkDeviceSize scratchAlign = 256; float tsPeriod = 0; bool timestamps = false;
#ifndef FCF_GFX_VK
    bool glSem = false; VkSemaphore semGL = VK_NULL_HANDLE, semVK = VK_NULL_HANDLE; GLuint glSemGL = 0, glSemVK = 0;
#endif
    VkCommandPool pool = VK_NULL_HANDLE; VkCommandBuffer cmd[RT_NF] = {}; VkFence fence[RT_NF] = {}; Buf instBuf[RT_NF]; bool slotUsed[RT_NF] = {};   // (5.1 the Vulkan build: no pool, command buffers or fences of its own; instBuf one a renderer's frame in flight)
    VkQueryPool qpool = VK_NULL_HANDLE;
    VkDescriptorSetLayout dslT = VK_NULL_HANDLE, dslD = VK_NULL_HANDLE; VkPipelineLayout plT = VK_NULL_HANDLE, plD = VK_NULL_HANDLE;
    VkPipeline pT = VK_NULL_HANDLE, pD = VK_NULL_HANDLE, pS = VK_NULL_HANDLE; float spatial = 1.0f; VkDescriptorPool dpool = VK_NULL_HANDLE; VkDescriptorSet dsT = VK_NULL_HANDLE, dsD[2] = {};
    Img gPos, gNrm, vis, raw, hist[2], prevPos; int w = 0, h = 0;
#ifdef FCF_GFX_VK
    gfx::Target fbo = 0; gfx::Tex depthRb = 0;   // (5.1 the G-buffer: a target of the renderer's, gPos and gNrm its two colours)
#else
    GLuint fbo = 0, depthRb = 0;
#endif
    Img rawB, histB[2];   // 4.2 the bounce on its own: traced a quarter of the pixels a frame (rawB), kept long (histB)
    Img lit, rawL, histL[2];   // 3.7 the traced lamps', neon's and headlights' light plus the bounce (rgb): shared with GL as lit
    bool night = false;   // 3.7.2 the fog's light: the lamps' and beams' (night) or the sun's
    float hide[24] = {}; int nHide = 0;   // 3.7.1 the fallen buildings' lots
    Img refr; float sea = 0; bool seaOn = false;   // 3.7.1 what is seen through the sea (trace.comp traceRefr), shared with GL; the sea's level; is there a sea
    Buf lights, mats; bool matDirty = true; size_t matEnd = 0; std::vector<float> lightCPU; int nLights = 0; float sunCol[4] = {}, sky[4] = {};
    Buf tlasBuf, scratch; VkAccelerationStructureKHR tlas = VK_NULL_HANDLE; uint32_t tlasCap = 0;
    std::unordered_map<const void*, Blas> blas; std::vector<Inst> insts;
    int preset = 0, fi = 0, parity = 0, resets = 0, matBuilds = 0; uint32_t frame = 0; bool reset = true; M4 prevVP = ident(); float ms = 0;
    bool joinPending = false;   // (5.2.0 traced this frame, not yet bound for the main pass)
} S;

static bool fail(const char* fmt, const char* arg = "") { snprintf(S.why, sizeof S.why, fmt, arg); fprintf(stderr, "RT: %s\n", S.why); { char m[240]; snprintf(m, sizeof m, "RT: %s", S.why); plat::logLine(m); } return false; }   // (4.5.2 into the log too: the user's 3060 refused it, and said nothing why)
#define VKCHECK(call) do { VkResult r_ = (call); if (r_ != VK_SUCCESS) { char b_[160]; snprintf(b_, sizeof b_, "%s FAILED (%d)", #call, (int)r_); return fail("%s", b_); } } while (0)

static uint32_t memType(uint32_t bits, VkMemoryPropertyFlags want) {
    for (uint32_t i = 0; i < S.memProps.memoryTypeCount; i++) if ((bits >> i & 1) && (S.memProps.memoryTypes[i].propertyFlags & want) == want) return i;
    return UINT32_MAX;
}

// ---------------------------------------------------------------- buffers
static bool makeBuf(Buf& b, VkDeviceSize size, VkBufferUsageFlags usage, bool host, bool fast = false) {   // (6.9.8 fast: on the card, yet written from here, where there is such memory: what the rays read over and over)
    usage |= VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT; b.size = size;
    VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = size; bi.usage = usage; bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
#ifdef FCF_GFX_VK
    gfx::vk::shared(bi);   // (5.2.0 written on the graphics queue (a body's pose), read on the compute queue)
#endif
    VKCHECK(vkCreateBuffer(S.dev, &bi, nullptr, &b.buf));
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(S.dev, b.buf, &mr);
    VkMemoryAllocateFlagsInfo fl = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO }; fl.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &fl }; ai.allocationSize = mr.size;
    ai.memoryTypeIndex = memType(mr.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (host && fast) { const uint32_t t = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); if (t != UINT32_MAX) { const uint32_t was = ai.memoryTypeIndex; ai.memoryTypeIndex = t; if (vkAllocateMemory(S.dev, &ai, nullptr, &b.mem) != VK_SUCCESS) { b.mem = VK_NULL_HANDLE; ai.memoryTypeIndex = was; } } }
    if (ai.memoryTypeIndex == UINT32_MAX && !host) ai.memoryTypeIndex = memType(mr.memoryTypeBits, 0);
    if (ai.memoryTypeIndex == UINT32_MAX) return fail("NO MEMORY TYPE FOR A BUFFER");
    if (!b.mem) VKCHECK(vkAllocateMemory(S.dev, &ai, nullptr, &b.mem)); VKCHECK(vkBindBufferMemory(S.dev, b.buf, b.mem, 0));
    if (host) VKCHECK(vkMapMemory(S.dev, b.mem, 0, VK_WHOLE_SIZE, 0, &b.map));
    VkBufferDeviceAddressInfo da = { VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO }; da.buffer = b.buf; b.addr = vkGetBufferDeviceAddress(S.dev, &da);
    return true;
}
#ifdef FCF_GFX_VK
// 5.1 let go once the renderer's frames in flight are done, and the frame being recorded too (it may hold this frame's
// builds and trace): gfx_vk.h's trash, run when this frame's slot comes round again
static void freeBuf(Buf& b) {
    if (b.buf || b.mem) { VkDevice dv = S.dev; VkBuffer bb = b.buf; VkDeviceMemory mm = b.mem; gfx::vk::rec(); gfx::vk::later([dv, bb, mm] { if (bb) vkDestroyBuffer(dv, bb, nullptr); if (mm) vkFreeMemory(dv, mm, nullptr); }); }
    b = Buf();
}
static void dropAS(VkAccelerationStructureKHR& a) { if (a) { VkDevice dv = S.dev; VkAccelerationStructureKHR x = a; gfx::vk::rec(); gfx::vk::later([dv, x] { vkDestroyAccelerationStructureKHR(dv, x, nullptr); }); } a = VK_NULL_HANDLE; }
#else
static void freeBuf(Buf& b) { if (b.buf) vkDestroyBuffer(S.dev, b.buf, nullptr); if (b.mem) vkFreeMemory(S.dev, b.mem, nullptr); b = Buf(); }
static void dropAS(VkAccelerationStructureKHR& a) { if (a) vkDestroyAccelerationStructureKHR(S.dev, a, nullptr); a = VK_NULL_HANDLE; }
#endif
static void freeBlas(Blas& b) { dropAS(b.as); b.addr = 0; freeBuf(b.in); freeBuf(b.store); for (Buf& d : b.dynIn) freeBuf(d); b.refit = false; }
static VkDeviceSize alignUp(VkDeviceSize v, VkDeviceSize a) { return (v + a - 1) / a * a; }
// 6.9.8 (the user, on low: "is there a way of improving RT?") the renderer's build lets things go only once no frame in flight has them (freeBuf,
// dropAS), so nothing need stop for it: every mesh streamed in or out as you moved had stopped the card till it was idle
#ifdef FCF_GFX_VK
static void idle() {}
#else
static void idle() { vkDeviceWaitIdle(S.dev); }
#endif
static bool looksUsed() { return (PRESETS[S.preset].feat & (2 | 4)) != 0; }   // (the bounce and the sea's refraction read what a triangle looks like; Low never does)
static bool ensureScratch(VkDeviceSize need) {
    need += S.scratchAlign;
    if (S.scratch.size >= need) return true;
    idle(); freeBuf(S.scratch);
    return makeBuf(S.scratch, std::max<VkDeviceSize>(need, 8u << 20), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
}
static VkDeviceAddress scratchAddr() { return alignUp(S.scratch.addr, S.scratchAlign); }

// ---------------------------------------------------------------- images
#ifdef FCF_GFX_VK
// 5.1 one of the renderer's images (gfx_vk.h storageImage: storage, sampled, copied; attach: drawn into, the G-buffer's),
// sampled NEAREST as the GL path's. Made again in the same Tex when the size changes
static bool makeImg(Img& m, VkFormat fmt, bool attach) {
    gfx::vk::storageImage(m.tex, fmt, S.w, S.h, attach); gfx::vk::Img& im = gfx::vk::tex[m.tex]; im.s.linear = false;
    m.img = im.img; m.view = im.view; return m.img != VK_NULL_HANDLE;
}
static void freeImg(Img& m) { if (m.tex && gfx::vk::tex[m.tex].img) { gfx::vk::rec(); gfx::vk::endRendering(); gfx::vk::dropImage(gfx::vk::tex[m.tex]); } m.img = VK_NULL_HANDLE; m.view = VK_NULL_HANDLE; }   // (the Tex kept, to be made again; dropImage frees it after the frames in flight)
#else
static bool makeImg(Img& m, VkFormat fmt, GLenum glFmt, bool shared) {
    VkExternalMemoryImageCreateInfo ext = { VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO }; ext.handleTypes = RT_MEM_HANDLE;
    VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, shared ? &ext : nullptr }; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = fmt;
    ii.extent = { (uint32_t)S.w, (uint32_t)S.h, 1 }; ii.mipLevels = 1; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | (shared ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : 0);
    ii.sharingMode = VK_SHARING_MODE_EXCLUSIVE; ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VKCHECK(vkCreateImage(S.dev, &ii, nullptr, &m.img));
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(S.dev, m.img, &mr);
    VkMemoryDedicatedAllocateInfo ded = { VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO }; ded.image = m.img;
#ifdef _WIN32
    VkExportMemoryWin32HandleInfoKHR w32 = { VK_STRUCTURE_TYPE_EXPORT_MEMORY_WIN32_HANDLE_INFO_KHR }; w32.dwAccess = GENERIC_ALL; ded.pNext = &w32;
#endif
    VkExportMemoryAllocateInfo exp = { VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO, &ded }; exp.handleTypes = RT_MEM_HANDLE;
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, shared ? (void*)&exp : nullptr }; ai.allocationSize = mr.size;
    ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (ai.memoryTypeIndex == UINT32_MAX) ai.memoryTypeIndex = memType(mr.memoryTypeBits, 0);
    VKCHECK(vkAllocateMemory(S.dev, &ai, nullptr, &m.mem)); VKCHECK(vkBindImageMemory(S.dev, m.img, m.mem, 0));
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = fmt;
    vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    VKCHECK(vkCreateImageView(S.dev, &vi, nullptr, &m.view));
    if (!shared) return true;
    // hand the same memory to GL
    gl.CreateMemoryObjects(1, &m.memObj); GLint yes = GL_TRUE; gl.MemoryObjectParameteriv(m.memObj, RT_GL_DEDICATED_MEMORY_OBJECT, &yes);
#ifdef _WIN32
    VkMemoryGetWin32HandleInfoKHR gh = { VK_STRUCTURE_TYPE_MEMORY_GET_WIN32_HANDLE_INFO_KHR }; gh.memory = m.mem; gh.handleType = RT_MEM_HANDLE; HANDLE hd = nullptr;
    VKCHECK(vkGetMemoryWin32HandleKHR(S.dev, &gh, &hd)); gl.ImportMemoryWin32Handle(m.memObj, mr.size, RT_GL_HANDLE_TYPE_OPAQUE_WIN32, hd); CloseHandle(hd);
#else
    VkMemoryGetFdInfoKHR gf = { VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR }; gf.memory = m.mem; gf.handleType = RT_MEM_HANDLE; int fd = -1;
    VKCHECK(vkGetMemoryFdKHR(S.dev, &gf, &fd)); gl.ImportMemoryFd(m.memObj, mr.size, RT_GL_HANDLE_TYPE_OPAQUE_FD, fd);   // GL owns the fd now
#endif
    { GLenum e0 = glGetError(); if (e0 != GL_NO_ERROR) { char m2[120]; snprintf(m2, sizeof m2, "RT: a GL error (0x%x) was left by something drawn before: not ours", e0); plat::logLine(m2); fprintf(stderr, "%s\n", m2); while (glGetError() != GL_NO_ERROR) {} } }   // (4.5.2 an error left by other code was taken for this one's, and ray tracing turned off)
    glGenTextures(1, &m.tex); glBindTexture(GL_TEXTURE_2D, m.tex);
    glTexParameteri(GL_TEXTURE_2D, RT_GL_TEXTURE_TILING, RT_GL_OPTIMAL_TILING);
    gl.TexStorageMem2D(GL_TEXTURE_2D, 1, glFmt, S.w, S.h, m.memObj, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (glGetError() != GL_NO_ERROR) return fail("GL COULD NOT USE VULKAN MEMORY");
    return true;
}
static void freeImg(Img& m) {
    if (m.tex) glDeleteTextures(1, &m.tex); if (m.memObj) gl.DeleteMemoryObjects(1, &m.memObj);
    if (m.view) vkDestroyImageView(S.dev, m.view, nullptr); if (m.img) vkDestroyImage(S.dev, m.img, nullptr); if (m.mem) vkFreeMemory(S.dev, m.mem, nullptr);
    m = Img();
}

// one-off commands (image setup), waited for on the CPU
template <class F> static bool oneShot(F f) {
    VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = S.pool; ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ca.commandBufferCount = 1;
    VkCommandBuffer c; VKCHECK(vkAllocateCommandBuffers(S.dev, &ca, &c));
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(c, &bi); f(c); vkEndCommandBuffer(c);
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &c;
    VKCHECK(vkQueueSubmit(S.q, 1, &si, VK_NULL_HANDLE)); vkDeviceWaitIdle(S.dev);
    return true;   // the buffer goes back with the pool
}
#endif
static VkImageMemoryBarrier imgBarrier(VkImage img, VkAccessFlags src, VkAccessFlags dst, VkImageLayout from, uint32_t srcQ, uint32_t dstQ) {
    VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.srcAccessMask = src; b.dstAccessMask = dst; b.oldLayout = from; b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
    b.srcQueueFamilyIndex = srcQ; b.dstQueueFamilyIndex = dstQ; b.image = img; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; return b;
}

static void writeDescriptors() {
    VkWriteDescriptorSetAccelerationStructureKHR as = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR }; as.accelerationStructureCount = 1; as.pAccelerationStructures = &S.tlas;
    VkDescriptorImageInfo ii[48]; VkWriteDescriptorSet w[48]; int n = 0;
    auto img = [&](VkDescriptorSet set, uint32_t binding, const Img& m) {
        ii[n] = { VK_NULL_HANDLE, m.view, VK_IMAGE_LAYOUT_GENERAL };
        w[n] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[n].dstSet = set; w[n].dstBinding = binding; w[n].descriptorCount = 1;
        w[n].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; w[n].pImageInfo = &ii[n]; n++;
    };
    w[n] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &as }; w[n].dstSet = S.dsT; w[n].dstBinding = 0; w[n].descriptorCount = 1; w[n].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR; n++;
    img(S.dsT, 1, S.gPos); img(S.dsT, 2, S.gNrm); img(S.dsT, 3, S.raw); img(S.dsT, 4, S.rawL); img(S.dsT, 7, S.refr); img(S.dsT, 8, S.rawB);
    for (int p = 0; p < 2; p++) { img(S.dsD[p], 0, S.raw); img(S.dsD[p], 1, S.gPos); img(S.dsD[p], 2, S.hist[p]); img(S.dsD[p], 3, S.prevPos); img(S.dsD[p], 4, S.vis); img(S.dsD[p], 5, S.hist[p ^ 1]);
                                  img(S.dsD[p], 6, S.rawL); img(S.dsD[p], 7, S.histL[p]); img(S.dsD[p], 8, S.lit); img(S.dsD[p], 9, S.histL[p ^ 1]); img(S.dsD[p], 10, S.gNrm); img(S.dsD[p], 11, S.rawB); img(S.dsD[p], 12, S.histB[p]); img(S.dsD[p], 13, S.histB[p ^ 1]); }
    VkDescriptorBufferInfo bb[2] = { { S.lights.buf, 0, VK_WHOLE_SIZE }, { S.mats.buf, 0, VK_WHOLE_SIZE } };   // (3.7 the lights and the triangles' looks)
    for (int k = 0; k < 2; k++) { w[n] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[n].dstSet = S.dsT; w[n].dstBinding = 5 + k; w[n].descriptorCount = 1; w[n].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[n].pBufferInfo = &bb[k]; n++; }
    vkUpdateDescriptorSets(S.dev, n, w, 0, nullptr);
}

#ifdef FCF_GFX_VK
static void freeTargets() {
    for (Img* m : { &S.gPos, &S.gNrm, &S.vis, &S.raw, &S.hist[0], &S.hist[1], &S.prevPos, &S.lit, &S.rawL, &S.histL[0], &S.histL[1], &S.refr, &S.rawB, &S.histB[0], &S.histB[1] }) freeImg(*m);
    if (S.depthRb && gfx::vk::tex[S.depthRb].img) { gfx::vk::rec(); gfx::vk::endRendering(); gfx::vk::dropImage(gfx::vk::tex[S.depthRb]); }
    S.w = S.h = 0;   // (the target and the Tex handles kept: made again at the new size)
}
// 5.1 (re)make every per-pixel image at w x h, as the GL path's below: the renderer's images, cleared in this frame's
// command buffer, all in GENERAL from here on (the G-buffer's become colour attachments while it is drawn, and what the
// main pass samples read-only while it does: gfx_vk.h keeps each image's layout)
static bool makeTargets(int w, int h) {
    vkDeviceWaitIdle(S.dev);   // (the descriptor sets are written again: no frame in flight may be using them)
    freeTargets(); S.w = w; S.h = h;
    const VkFormat F32 = VK_FORMAT_R32G32B32A32_SFLOAT, F16 = VK_FORMAT_R16G16B16A16_SFLOAT;
    if (!makeImg(S.gPos, F32, true) || !makeImg(S.gNrm, F16, true) || !makeImg(S.vis, F16, false) || !makeImg(S.raw, F16, false) ||
        !makeImg(S.hist[0], F16, false) || !makeImg(S.hist[1], F16, false) || !makeImg(S.prevPos, F32, false) || !makeImg(S.lit, F16, false) ||
        !makeImg(S.rawL, F16, false) || !makeImg(S.histL[0], F16, false) || !makeImg(S.histL[1], F16, false) || !makeImg(S.refr, F32, false) ||
        !makeImg(S.rawB, F16, false) || !makeImg(S.histB[0], F16, false) || !makeImg(S.histB[1], F16, false)) return fail("COULD NOT MAKE THE RAY TRACER'S IMAGES");
    gfx::renderbuffer(S.depthRb, gfx::DEPTH24, w, h, 0); gfx::target2(S.fbo, S.gPos.tex, S.gNrm.tex, S.depthRb);
    gfx::vk::rec(); gfx::vk::endRendering(); VkCommandBuffer c = gfx::vk::cmd;
    for (Img* m : { &S.gPos, &S.gNrm, &S.vis, &S.raw, &S.hist[0], &S.hist[1], &S.prevPos, &S.lit, &S.rawL, &S.histL[0], &S.histL[1], &S.refr, &S.rawB, &S.histB[0], &S.histB[1] }) gfx::vk::barrierImg(gfx::vk::tex[m->tex], VK_IMAGE_LAYOUT_GENERAL);
    VkClearColorValue one = { { 1, 1, 0, 1 } }, zero = { { 0, 0, 0, 0 } }, none = { { 0, 0, 0, -1 } }; VkImageSubresourceRange r = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCmdClearColorImage(c, S.vis.img, VK_IMAGE_LAYOUT_GENERAL, &one, 1, &r); vkCmdClearColorImage(c, S.refr.img, VK_IMAGE_LAYOUT_GENERAL, &none, 1, &r);   // (3.7.1 -1: nothing seen through the sea)
    for (Img* m : { &S.gPos, &S.gNrm, &S.raw, &S.hist[0], &S.hist[1], &S.prevPos, &S.lit, &S.rawL, &S.histL[0], &S.histL[1], &S.rawB, &S.histB[0], &S.histB[1] }) vkCmdClearColorImage(c, m->img, VK_IMAGE_LAYOUT_GENERAL, &zero, 1, &r);
    gfx::vk::barrierMem();   // (the clears before whatever comes next)
    writeDescriptors(); S.reset = true;
    return true;
}
#else
static void freeTargets() {
    if (S.fbo) { glDeleteFramebuffers(1, &S.fbo); S.fbo = 0; } if (S.depthRb) { glDeleteRenderbuffers(1, &S.depthRb); S.depthRb = 0; }
    for (Img* m : { &S.gPos, &S.gNrm, &S.vis, &S.raw, &S.hist[0], &S.hist[1], &S.prevPos, &S.lit, &S.rawL, &S.histL[0], &S.histL[1], &S.refr, &S.rawB, &S.histB[0], &S.histB[1] }) freeImg(*m);
    S.w = S.h = 0;
}
// (re)make every per-pixel image at w x h. Rare (resolution or preset change), so it stalls both APIs.
static bool makeTargets(int w, int h) {
    glFinish(); vkDeviceWaitIdle(S.dev); freeTargets(); S.w = w; S.h = h;
    GLint unit = 0, held = 0; glGetIntegerv(GL_ACTIVE_TEXTURE, &unit); glActiveTexture(gfx::gl::SCRATCH); glGetIntegerv(GL_TEXTURE_BINDING_2D, &held);   // (3.6.10.73 gfx's scratch unit, and what was on it put back: unit 10 is the façades here)
    struct Restore { GLint u, h; ~Restore() { glActiveTexture(gfx::gl::SCRATCH); glBindTexture(GL_TEXTURE_2D, (GLuint)h); glActiveTexture((GLenum)u); } } restore = { unit, held };
    if (!makeImg(S.gPos, VK_FORMAT_R32G32B32A32_SFLOAT, GL_RGBA32F, true) || !makeImg(S.gNrm, VK_FORMAT_R16G16B16A16_SFLOAT, GL_RGBA16F, true) ||
        !makeImg(S.vis, VK_FORMAT_R16G16B16A16_SFLOAT, GL_RGBA16F, true) || !makeImg(S.raw, VK_FORMAT_R16G16B16A16_SFLOAT, 0, false) ||
        !makeImg(S.hist[0], VK_FORMAT_R16G16B16A16_SFLOAT, 0, false) || !makeImg(S.hist[1], VK_FORMAT_R16G16B16A16_SFLOAT, 0, false) ||
        !makeImg(S.prevPos, VK_FORMAT_R32G32B32A32_SFLOAT, 0, false) || !makeImg(S.lit, VK_FORMAT_R16G16B16A16_SFLOAT, GL_RGBA16F, true) ||
        !makeImg(S.rawL, VK_FORMAT_R16G16B16A16_SFLOAT, 0, false) || !makeImg(S.histL[0], VK_FORMAT_R16G16B16A16_SFLOAT, 0, false) || !makeImg(S.histL[1], VK_FORMAT_R16G16B16A16_SFLOAT, 0, false) ||
        !makeImg(S.refr, VK_FORMAT_R32G32B32A32_SFLOAT, GL_RGBA32F, true) || !makeImg(S.rawB, VK_FORMAT_R16G16B16A16_SFLOAT, 0, false) ||
        !makeImg(S.histB[0], VK_FORMAT_R16G16B16A16_SFLOAT, 0, false) || !makeImg(S.histB[1], VK_FORMAT_R16G16B16A16_SFLOAT, 0, false)) return false;
    // everything lives in GENERAL from here on; the shared ones start out released to GL
    if (!oneShot([&](VkCommandBuffer c) {
        VkImageMemoryBarrier b[16]; int n = 0;
        for (Img* m : { &S.gPos, &S.gNrm, &S.vis, &S.raw, &S.hist[0], &S.hist[1], &S.prevPos, &S.lit, &S.rawL, &S.histL[0], &S.histL[1], &S.refr, &S.rawB, &S.histB[0], &S.histB[1] }) b[n++] = imgBarrier(m->img, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED);
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, n, b);
        VkClearColorValue one = { { 1, 1, 0, 1 } }, zero = { { 0, 0, 0, 0 } }; VkImageSubresourceRange r = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCmdClearColorImage(c, S.vis.img, VK_IMAGE_LAYOUT_GENERAL, &one, 1, &r);
        VkClearColorValue none = { { 0, 0, 0, -1 } }; vkCmdClearColorImage(c, S.refr.img, VK_IMAGE_LAYOUT_GENERAL, &none, 1, &r);   // (3.7.1 -1: nothing seen through the sea)
        for (Img* m : { &S.gPos, &S.gNrm, &S.raw, &S.hist[0], &S.hist[1], &S.prevPos, &S.lit, &S.rawL, &S.histL[0], &S.histL[1], &S.rawB, &S.histB[0], &S.histB[1] }) vkCmdClearColorImage(c, m->img, VK_IMAGE_LAYOUT_GENERAL, &zero, 1, &r);
        n = 0; for (Img* m : { &S.gPos, &S.gNrm, &S.vis, &S.lit, &S.refr }) { b[n] = imgBarrier(m->img, VK_ACCESS_TRANSFER_WRITE_BIT, 0, VK_IMAGE_LAYOUT_GENERAL, S.qf, VK_QUEUE_FAMILY_EXTERNAL); n++; }
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, n, b);
    })) return false;
    glGenRenderbuffers(1, &S.depthRb); glBindRenderbuffer(GL_RENDERBUFFER, S.depthRb); glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    glGenFramebuffers(1, &S.fbo); glBindFramebuffer(GL_FRAMEBUFFER, S.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, S.gPos.tex, 0); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, S.gNrm.tex, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, S.depthRb);
    const GLenum db[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 }; gl.DrawBuffers(2, db);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return fail("THE G-BUFFER IS NOT RENDERABLE");
    writeDescriptors(); S.reset = true;
    return true;
}
#endif

// ---------------------------------------------------------------- acceleration structures
static bool makeTlas(uint32_t cap) {
    vkDeviceWaitIdle(S.dev);
    dropAS(S.tlas); freeBuf(S.tlasBuf);
    for (int i = 0; i < RT_NF; i++) { freeBuf(S.instBuf[i]); if (!makeBuf(S.instBuf[i], sizeof(VkAccelerationStructureInstanceKHR) * cap, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR, true, true)) return false; }
    VkAccelerationStructureGeometryKHR g = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR }; g.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    g.geometry.instances = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR }; g.geometry.instances.arrayOfPointers = VK_FALSE;
    VkAccelerationStructureBuildGeometryInfoKHR bi = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR }; bi.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    bi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR; bi.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; bi.geometryCount = 1; bi.pGeometries = &g;
    VkAccelerationStructureBuildSizesInfoKHR sz = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
    vkGetAccelerationStructureBuildSizesKHR(S.dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bi, &cap, &sz);
    if (!makeBuf(S.tlasBuf, sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, false) || !ensureScratch(sz.buildScratchSize)) return false;
    VkAccelerationStructureCreateInfoKHR ci = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR }; ci.buffer = S.tlasBuf.buf; ci.size = sz.accelerationStructureSize; ci.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    VKCHECK(vkCreateAccelerationStructureKHR(S.dev, &ci, nullptr, &S.tlas));
    S.tlasCap = cap; if (S.w) writeDescriptors();
    return true;
}
// record the build of one mesh's BLAS at scratch offset `off`; returns the scratch it used
static VkDeviceSize buildBlas(VkCommandBuffer c, Blas& b, VkDeviceSize off, bool dryRun) {
    uint32_t nv = (uint32_t)(b.pos.size() / 3), nt = (uint32_t)(b.idx.size() / 3);
    VkAccelerationStructureGeometryKHR g = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR }; g.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR; g.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
    auto& t = g.geometry.triangles; t = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR };
    t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT; t.vertexStride = 12; t.maxVertex = nv ? nv - 1 : 0; t.indexType = VK_INDEX_TYPE_UINT32;
    VkAccelerationStructureBuildGeometryInfoKHR bi = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR }; bi.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    bi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR | (b.dyn ? VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR : 0); bi.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; bi.geometryCount = 1; bi.pGeometries = &g;
    VkAccelerationStructureBuildSizesInfoKHR sz = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
    vkGetAccelerationStructureBuildSizesKHR(S.dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bi, &nt, &sz);
    VkDeviceSize used = alignUp(std::max(sz.buildScratchSize, sz.updateScratchSize), S.scratchAlign);
    if (dryRun) return used;
    VkDeviceSize vbytes = b.pos.size() * 4, ibytes = b.idx.size() * 4;
    if (!makeBuf(b.in, vbytes + ibytes + 16, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR, true)) return 0;
    memcpy(b.in.map, b.pos.data(), vbytes); VkDeviceSize ioff = alignUp(vbytes, 16); memcpy((char*)b.in.map + ioff, b.idx.data(), ibytes);
    t.vertexData.deviceAddress = b.in.addr; t.indexData.deviceAddress = b.in.addr + ioff;
    if (!makeBuf(b.store, sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, false)) return 0;
    VkAccelerationStructureCreateInfoKHR ci = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR }; ci.buffer = b.store.buf; ci.size = sz.accelerationStructureSize; ci.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    if (vkCreateAccelerationStructureKHR(S.dev, &ci, nullptr, &b.as) != VK_SUCCESS) return 0;
    VkAccelerationStructureDeviceAddressInfoKHR ai = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR }; ai.accelerationStructure = b.as; b.addr = vkGetAccelerationStructureDeviceAddressKHR(S.dev, &ai);
    bi.dstAccelerationStructure = b.as; bi.scratchData.deviceAddress = scratchAddr() + off;
    VkAccelerationStructureBuildRangeInfoKHR range = { nt, 0, 0, 0 }; const VkAccelerationStructureBuildRangeInfoKHR* pr = &range;
    vkCmdBuildAccelerationStructuresKHR(c, 1, &bi, &pr);
    b.pos.clear(); b.pos.shrink_to_fit(); if (!b.dyn) { b.idx.clear(); b.idx.shrink_to_fit(); }   // the GPU copy is all that is needed now (a moving mesh keeps its triangles' corners, to refit it)
    return used;
}
// 3.9.7 a moving mesh (a body) refitted in place to this frame's positions: the same structure, its triangles' looks where
// they were, so nothing else is rebuilt and the denoiser keeps what it has seen (the user: high "cant be noisy"). Its
// positions go through a buffer of this frame in flight's own
static VkDeviceSize refitBlas(VkCommandBuffer c, Blas& b, VkDeviceSize off, int fi, bool dryRun) {
    uint32_t nv = b.dnv, nt = b.dni / 3;
    VkAccelerationStructureGeometryKHR g = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR }; g.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR; g.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
    auto& t = g.geometry.triangles; t = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR };
    t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT; t.vertexStride = 12; t.maxVertex = nv ? nv - 1 : 0; t.indexType = VK_INDEX_TYPE_UINT32;
    VkAccelerationStructureBuildGeometryInfoKHR bi = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR }; bi.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    bi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR | VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR; bi.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR; bi.geometryCount = 1; bi.pGeometries = &g;
    VkAccelerationStructureBuildSizesInfoKHR sz = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
    vkGetAccelerationStructureBuildSizesKHR(S.dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bi, &nt, &sz);
    VkDeviceSize used = alignUp(std::max(sz.updateScratchSize, (VkDeviceSize)16), S.scratchAlign);
    if (dryRun) return used;
    VkDeviceSize vbytes = (VkDeviceSize)nv * 12, ibytes = (VkDeviceSize)b.dni * 4, ioff = alignUp(vbytes, 16);
    Buf& in = b.dynIn[fi]; if (!in.buf && !makeBuf(in, ioff + ibytes + 16, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR, true)) return 0;
    memcpy(in.map, b.pos.data(), vbytes); memcpy((char*)in.map + ioff, b.idx.data(), ibytes);
    t.vertexData.deviceAddress = in.addr; t.indexData.deviceAddress = in.addr + ioff;
    bi.srcAccelerationStructure = b.as; bi.dstAccelerationStructure = b.as; bi.scratchData.deviceAddress = scratchAddr() + off;
    VkAccelerationStructureBuildRangeInfoKHR range = { nt, 0, 0, 0 }; const VkAccelerationStructureBuildRangeInfoKHR* pr = &range;
    vkCmdBuildAccelerationStructuresKHR(c, 1, &bi, &pr); b.refit = false;
    return used;
}

// ---------------------------------------------------------------- hooks from base.h
static void onUpload(const void* key, const Vtx* v, int nv, const uint32_t* idx, int ni) {   // (3.6.10.73 raw arrays: the world's meshes come here from World::finishGPUStep, already packed for the GPU)
    auto it = S.blas.find(key);
    if (g_rtDynamic && it != S.blas.end() && it->second.dyn && it->second.as && it->second.dnv == (uint32_t)nv && it->second.dni == (uint32_t)ni) {   // 3.9.7 a body's new pose: refitted in trace(), nothing else touched
        Blas& b = it->second; b.pos.resize((size_t)nv * 3); for (int i = 0; i < nv; i++) { b.pos[i * 3] = v[i].px; b.pos[i * 3 + 1] = v[i].py; b.pos[i * 3 + 2] = v[i].pz; } b.refit = true; return; }
    if (it != S.blas.end() && it->second.as) { idle(); freeBlas(it->second); it->second.placed = false; }   // a track (re)load: rare, so a stall is fine (3.7.1 only if rays could use it: the grass's squares, made again as you move, never are)
    Blas& b = S.blas[key]; b.dyn = g_rtDynamic; b.dnv = (uint32_t)nv; b.dni = (uint32_t)ni; b.pos.resize((size_t)nv * 3);
    for (int i = 0; i < nv; i++) { b.pos[i * 3] = v[i].px; b.pos[i * 3 + 1] = v[i].py; b.pos[i * 3 + 2] = v[i].pz; }
    b.idx.assign(idx, idx + ni); b.placed = false;   // (6.9.8 the denoiser's history is kept: each streamed tower or tree had thrown all of it away, a flash of grain over every shadow. It lets go of a changed place by itself: positions, planes, the clamp)   // (3.9.5 not for a body posed every frame: high went noisy, the user, its history thrown away each frame)
    // 3.7 what each triangle looks like to a bounce ray: its colour (rgb8, and 255 in the top byte when it glows: the
    // lamps' and neon's material 6) and its face's normal (two 16-bit octahedral halves), in the mesh's own space
    b.mat.resize((size_t)(ni / 3) * 2);
    for (int t = 0; t < ni / 3; t++) {
        const Vtx &a = v[idx[t * 3]], &bb = v[idx[t * 3 + 1]], &c = v[idx[t * 3 + 2]];
        auto u8 = [](float x) { return (uint32_t)std::max(0, std::min(255, (int)lroundf(x * 255))); };
        bool glow = a.mat > 5.5f && a.mat < 6.5f;
        b.mat[t * 2] = u8((a.r + bb.r + c.r) / 3) | u8((a.g + bb.g + c.g) / 3) << 8 | u8((a.b + bb.b + c.b) / 3) << 16 | (glow ? 255u : 0u) << 24;
        V3 e1(bb.px - a.px, bb.py - a.py, bb.pz - a.pz), e2(c.px - a.px, c.py - a.py, c.pz - a.pz), n = cross(e1, e2); float l = len(n); n = l > 1e-9f ? n * (1 / l) : V3(0, 1, 0);
        float k = 1.0f / (fabsf(n.x) + fabsf(n.y) + fabsf(n.z)); float ox = n.x * k, oy = n.z * k;
        if (n.y < 0) { float tx = (1 - fabsf(oy)) * (ox >= 0 ? 1.f : -1.f), ty = (1 - fabsf(ox)) * (oy >= 0 ? 1.f : -1.f); ox = tx; oy = ty; }
        auto u16 = [](float x) { return (uint32_t)std::max(0, std::min(65535, (int)lroundf((x * 0.5f + 0.5f) * 65535))); };
        b.mat[t * 2 + 1] = u16(ox) | u16(oy) << 16;
    }
    // (3.7.1 the looks go to the GPU when the mesh's BLAS is first built (trace()), not now: most uploads are never traced)
}
static void onFree(const void* key) {   // (3.7.3 a mesh uploaded again: its old triangles are no longer drawn anywhere)
    auto it = S.blas.find(key); if (it == S.blas.end()) return;
    if (it->second.as) idle(); freeBlas(it->second); S.blas.erase(it);
}
static void onDraw(const void* key) {
    auto it = S.blas.find(key); if (it == S.blas.end()) return;
    Inst in; in.key = key; for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) in.m[r * 4 + c] = g_rtModel.m[c * 4 + r];
    S.insts.push_back(in);
}

// ---------------------------------------------------------------- setup
static bool hasExt(const std::vector<VkExtensionProperties>& e, const char* n) { for (auto& x : e) if (!strcmp(x.extensionName, n)) return true; return false; }
#ifdef FCF_GFX_VK
// 5.1 the renderer's device (platform_vk.h made it with the ray tracer's extensions and features where the GPU has them):
// its entry points are vk_loader.h's (the acceleration structures' loaded with the device when vkp::d.rt), which GPU,
// what it can do
static bool startOnRenderer() {
    if (!vkp::d.rt) return fail("%s", vkp::d.rtWhy);
    S.inst = vkp::d.instance; S.pd = vkp::d.phys; S.dev = vkp::d.device; S.q = vkp::d.queue; S.qf = vkp::d.family;
    VkPhysicalDeviceAccelerationStructurePropertiesKHR asp = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR };
    VkPhysicalDeviceProperties2 p2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &asp }; vkGetPhysicalDeviceProperties2(S.pd, &p2);
    S.scratchAlign = std::max<VkDeviceSize>(asp.minAccelerationStructureScratchOffsetAlignment, 1); S.discrete = p2.properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
    snprintf(S.gpu, sizeof S.gpu, "%s", p2.properties.deviceName); vkGetPhysicalDeviceMemoryProperties(S.pd, &S.memProps);
    uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(S.pd, &nq, nullptr); std::vector<VkQueueFamilyProperties> qs(nq); vkGetPhysicalDeviceQueueFamilyProperties(S.pd, &nq, qs.data());
    S.timestamps = S.qf < nq && qs[S.qf].timestampValidBits > 0 && p2.properties.limits.timestampComputeAndGraphics; S.tsPeriod = p2.properties.limits.timestampPeriod;
    // the images: written by the compute shaders, sampled by the main pass; the G-buffer's drawn into
    const VkFormatFeatureFlags st = VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_TRANSFER_SRC_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT;
    for (VkFormat f : { VK_FORMAT_R32G32B32A32_SFLOAT, VK_FORMAT_R16G16B16A16_SFLOAT }) if (!gfx::vk::fmtCan(f, st | VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT)) return fail("THE GPU CANNOT WRITE A FLOAT IMAGE FROM A SHADER");
    return true;
}
#else
template <class T> static bool loadGL(T& p, const char* n) { p = (T)SDL_GL_GetProcAddress(n); return p != nullptr; }
#endif

static bool start() {
#ifdef FCF_GFX_VK
    if (!startOnRenderer()) return false;
#else
    // GL side: can this driver take Vulkan memory, and which GPU is it on?
    if (!SDL_GL_ExtensionSupported("GL_EXT_memory_object") || !SDL_GL_ExtensionSupported(RT_GL_MEM)) return fail("THE OPENGL DRIVER CANNOT SHARE MEMORY WITH VULKAN");
    bool ok = loadGL(gl.CreateMemoryObjects, "glCreateMemoryObjectsEXT") && loadGL(gl.DeleteMemoryObjects, "glDeleteMemoryObjectsEXT") &&
        loadGL(gl.MemoryObjectParameteriv, "glMemoryObjectParameterivEXT") && loadGL(gl.TexStorageMem2D, "glTexStorageMem2DEXT") &&
        loadGL(gl.GetUnsignedBytei_v, "glGetUnsignedBytei_vEXT") && loadGL(gl.DrawBuffers, "glDrawBuffers");
#ifdef _WIN32
    ok = ok && loadGL(gl.ImportMemoryWin32Handle, "glImportMemoryWin32HandleEXT");
#else
    ok = ok && loadGL(gl.ImportMemoryFd, "glImportMemoryFdEXT");
#endif
    if (!ok) return fail("THE OPENGL DRIVER IS MISSING MEMORY-OBJECT FUNCTIONS");
    bool glSem = SDL_GL_ExtensionSupported("GL_EXT_semaphore") && SDL_GL_ExtensionSupported(RT_GL_SEM) && loadGL(gl.GenSemaphores, "glGenSemaphoresEXT") &&
        loadGL(gl.DeleteSemaphores, "glDeleteSemaphoresEXT") && loadGL(gl.SignalSemaphore, "glSignalSemaphoreEXT") && loadGL(gl.WaitSemaphore, "glWaitSemaphoreEXT") &&
#ifdef _WIN32
        loadGL(gl.ImportSemaphoreWin32Handle, "glImportSemaphoreWin32HandleEXT");
#else
        loadGL(gl.ImportSemaphoreFd, "glImportSemaphoreFdEXT");
#endif
    GLint nu = 0; glGetIntegerv(RT_GL_NUM_DEVICE_UUIDS, &nu); std::vector<std::array<GLubyte, RT_GL_UUID_SIZE>> glUuids(std::max(0, nu));
    for (int i = 0; i < nu; i++) gl.GetUnsignedBytei_v(RT_GL_DEVICE_UUID, i, glUuids[i].data());
    if (glUuids.empty()) return fail("THE OPENGL DRIVER DOES NOT SAY WHICH GPU IT IS ON");

    // Vulkan: loaded by hand so a machine without a Vulkan loader still runs the game
#ifdef _WIN32
    const char* libs[] = { "vulkan-1.dll" };
#else
    const char* libs[] = { "libvulkan.so.1", "libvulkan.so" };
#endif
    for (const char* l : libs) if (!S.lib) S.lib = SDL_LoadObject(l);
    if (!S.lib) return fail("NO VULKAN LOADER");
    vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)SDL_LoadFunction(S.lib, "vkGetInstanceProcAddr");
    if (!vkGetInstanceProcAddr) return fail("NO VULKAN LOADER");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr(VK_NULL_HANDLE, #n);
    RT_VK_GLOBAL(X)
#undef X
    auto enumVer = (PFN_vkEnumerateInstanceVersion)vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion");
    uint32_t ver = VK_API_VERSION_1_0; if (enumVer) enumVer(&ver);
    if (ver < VK_API_VERSION_1_2) return fail("THE VULKAN LOADER IS OLDER THAN 1.2");
    VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; app.pApplicationName = "Fog City Fury"; app.apiVersion = VK_API_VERSION_1_2;
    VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &app;
    const char* layer = "VK_LAYER_KHRONOS_validation";
    if (getenv("FCF_RT_VALIDATE")) {   // developers: export FCF_RT_VALIDATE=1 to run under the validation layer
        uint32_t nl = 0; vkEnumerateInstanceLayerProperties(&nl, nullptr); std::vector<VkLayerProperties> ls(nl); vkEnumerateInstanceLayerProperties(&nl, ls.data());
        for (auto& l : ls) if (!strcmp(l.layerName, layer)) { ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &layer; fprintf(stderr, "RT: validation layer on\n"); }
    }
    VKCHECK(vkCreateInstance(&ici, nullptr, &S.inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr(S.inst, #n); if (!n) return fail("VULKAN FUNCTION MISSING: %s", #n);
    RT_VK_INSTANCE(X)
#undef X

    // the physical device GL is running on, with ray queries
    uint32_t np = 0; vkEnumeratePhysicalDevices(S.inst, &np, nullptr); std::vector<VkPhysicalDevice> pds(np); vkEnumeratePhysicalDevices(S.inst, &np, pds.data());
    const char* need[] = { VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME, VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME, RT_EXT_MEM };
    bool sawRt = false, sawGpu = false;
    for (VkPhysicalDevice pd : pds) {
        VkPhysicalDeviceIDProperties idp = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES };
        VkPhysicalDeviceProperties2 p2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &idp }; vkGetPhysicalDeviceProperties2(pd, &p2);
        bool same = false; for (auto& u : glUuids) if (!memcmp(u.data(), idp.deviceUUID, VK_UUID_SIZE)) same = true;
        uint32_t ne = 0; vkEnumerateDeviceExtensionProperties(pd, nullptr, &ne, nullptr); std::vector<VkExtensionProperties> ex(ne); vkEnumerateDeviceExtensionProperties(pd, nullptr, &ne, ex.data());
        bool exts = p2.properties.apiVersion >= VK_API_VERSION_1_2; for (const char* e : need) exts = exts && hasExt(ex, e);
        VkPhysicalDeviceRayQueryFeaturesKHR rq = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
        VkPhysicalDeviceAccelerationStructureFeaturesKHR asf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq };
        VkPhysicalDeviceVulkan12Features v12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &asf };
        VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v12 }; if (exts) vkGetPhysicalDeviceFeatures2(pd, &f2);
        bool rt = exts && rq.rayQuery && asf.accelerationStructure && v12.bufferDeviceAddress;
        sawRt |= rt; sawGpu |= same;
        if (!rt || !same) continue;
        uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, nullptr); std::vector<VkQueueFamilyProperties> qs(nq); vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qs.data());
        int qf = -1; for (uint32_t i = 0; i < nq; i++) if (qs[i].queueFlags & VK_QUEUE_COMPUTE_BIT) { qf = (int)i; if (qs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) break; }
        if (qf < 0) continue;
        S.pd = pd; S.qf = (uint32_t)qf; S.discrete = p2.properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
        S.timestamps = qs[qf].timestampValidBits > 0 && p2.properties.limits.timestampComputeAndGraphics; S.tsPeriod = p2.properties.limits.timestampPeriod;
        snprintf(S.gpu, sizeof S.gpu, "%s", p2.properties.deviceName);
        glSem = glSem && hasExt(ex, RT_EXT_SEM);
        break;
    }
    if (!S.pd) return fail(!sawRt ? "THIS GPU HAS NO VULKAN RAY QUERIES" : !sawGpu ? "OPENGL AND VULKAN ARE ON DIFFERENT GPUS" : "NO USABLE VULKAN QUEUE");
    vkGetPhysicalDeviceMemoryProperties(S.pd, &S.memProps);
    VkPhysicalDeviceAccelerationStructurePropertiesKHR asp = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR };
    VkPhysicalDeviceProperties2 p2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &asp }; vkGetPhysicalDeviceProperties2(S.pd, &p2);
    S.scratchAlign = std::max<VkDeviceSize>(asp.minAccelerationStructureScratchOffsetAlignment, 1);

    // every shared format must be exportable and storable
    for (VkFormat f : { VK_FORMAT_R32G32B32A32_SFLOAT, VK_FORMAT_R16G16B16A16_SFLOAT }) {
        VkPhysicalDeviceExternalImageFormatInfo ei = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_IMAGE_FORMAT_INFO }; ei.handleType = RT_MEM_HANDLE;
        VkPhysicalDeviceImageFormatInfo2 fi = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2, &ei }; fi.format = f; fi.type = VK_IMAGE_TYPE_2D; fi.tiling = VK_IMAGE_TILING_OPTIMAL;
        fi.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        VkExternalImageFormatProperties ep = { VK_STRUCTURE_TYPE_EXTERNAL_IMAGE_FORMAT_PROPERTIES }; VkImageFormatProperties2 fp = { VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2, &ep };
        if (vkGetPhysicalDeviceImageFormatProperties2(S.pd, &fi, &fp) != VK_SUCCESS || !(ep.externalMemoryProperties.externalMemoryFeatures & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT))
            return fail("THE GPU CANNOT SHARE A FLOAT IMAGE WITH OPENGL");
    }

    // device
    float prio = 1; VkDeviceQueueCreateInfo qci = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qci.queueFamilyIndex = S.qf; qci.queueCount = 1; qci.pQueuePriorities = &prio;
    VkPhysicalDeviceRayQueryFeaturesKHR rq = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR }; rq.rayQuery = VK_TRUE;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq }; asf.accelerationStructure = VK_TRUE;
    VkPhysicalDeviceVulkan12Features v12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &asf }; v12.bufferDeviceAddress = VK_TRUE;
    std::vector<const char*> dex(need, need + 4); if (glSem) dex.push_back(RT_EXT_SEM);
    VkDeviceCreateInfo dci = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v12 }; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = (uint32_t)dex.size(); dci.ppEnabledExtensionNames = dex.data();
    VKCHECK(vkCreateDevice(S.pd, &dci, nullptr, &S.dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(S.dev, #n); if (!n) return fail("VULKAN FUNCTION MISSING: %s", #n);
    RT_VK_DEVICE(X) RT_VK_EXPORT(X)
#undef X
#define X(n) n = glSem ? (PFN_##n)vkGetDeviceProcAddr(S.dev, #n) : nullptr; glSem = glSem && n;
    RT_VK_SEMEXPORT(X)
#undef X
    vkGetDeviceQueue(S.dev, S.qf, 0, &S.q);

    // GL <-> Vulkan hand-over. With shared semaphores neither side waits on the CPU; without them, glFinish / a fence.
    if (glSem) {
        VkPhysicalDeviceExternalSemaphoreInfo si = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO }; si.handleType = RT_SEM_HANDLE;
        VkExternalSemaphoreProperties sp = { VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES }; vkGetPhysicalDeviceExternalSemaphoreProperties(S.pd, &si, &sp);
        glSem = (sp.externalSemaphoreFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) != 0;
    }
    if (glSem) {
        for (int k = 0; k < 2 && glSem; k++) {
            VkSemaphore& vs = k ? S.semVK : S.semGL; GLuint& gs = k ? S.glSemVK : S.glSemGL;
            VkExportSemaphoreCreateInfo es = { VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO }; es.handleTypes = RT_SEM_HANDLE;
            VkSemaphoreCreateInfo sci = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, &es }; VKCHECK(vkCreateSemaphore(S.dev, &sci, nullptr, &vs));
            gl.GenSemaphores(1, &gs);
#ifdef _WIN32
            VkSemaphoreGetWin32HandleInfoKHR gh = { VK_STRUCTURE_TYPE_SEMAPHORE_GET_WIN32_HANDLE_INFO_KHR }; gh.semaphore = vs; gh.handleType = RT_SEM_HANDLE; HANDLE hd = nullptr;
            glSem = vkGetSemaphoreWin32HandleKHR(S.dev, &gh, &hd) == VK_SUCCESS; if (glSem) { gl.ImportSemaphoreWin32Handle(gs, RT_GL_HANDLE_TYPE_OPAQUE_WIN32, hd); CloseHandle(hd); }
#else
            VkSemaphoreGetFdInfoKHR gf = { VK_STRUCTURE_TYPE_SEMAPHORE_GET_FD_INFO_KHR }; gf.semaphore = vs; gf.handleType = RT_SEM_HANDLE; int fd = -1;
            glSem = vkGetSemaphoreFdKHR(S.dev, &gf, &fd) == VK_SUCCESS; if (glSem) gl.ImportSemaphoreFd(gs, RT_GL_HANDLE_TYPE_OPAQUE_FD, fd);
#endif
        }
        glSem = glSem && glGetError() == GL_NO_ERROR;
    }
    S.glSem = glSem;

    VkCommandPoolCreateInfo pci = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; pci.queueFamilyIndex = S.qf;
    VKCHECK(vkCreateCommandPool(S.dev, &pci, nullptr, &S.pool));
    VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = S.pool; ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ca.commandBufferCount = 2;
    VKCHECK(vkAllocateCommandBuffers(S.dev, &ca, S.cmd));
    for (int i = 0; i < RT_NF; i++) { VkFenceCreateInfo fc = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fc.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKCHECK(vkCreateFence(S.dev, &fc, nullptr, &S.fence[i])); }
#endif
    if (S.timestamps) { VkQueryPoolCreateInfo qp = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qp.queryType = VK_QUERY_TYPE_TIMESTAMP; qp.queryCount = 2 * RT_NF; VKCHECK(vkCreateQueryPool(S.dev, &qp, nullptr, &S.qpool)); }

    // pipelines
    // (3.7 the trace: 4 the light image, 5 the lights, 6 the triangles' looks; the denoise: 6-9 the light image's. 3.7.1 the trace's 7: through the sea)
    VkDescriptorSetLayoutBinding bt[9], bd[14];   // (4.2 the trace's 8: the bounce; the denoise's 11-13: the bounce's, and its history)   // (3.9.14 the denoise's 10: the normals, for the spatial pass)
    for (int i = 0; i < 9; i++) bt[i] = { (uint32_t)i, i == 0 ? VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR : i == 5 || i == 6 ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    for (int i = 0; i < 14; i++) bd[i] = { (uint32_t)i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
    VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 9; dl.pBindings = bt; VKCHECK(vkCreateDescriptorSetLayout(S.dev, &dl, nullptr, &S.dslT));
    dl.bindingCount = 14; dl.pBindings = bd; VKCHECK(vkCreateDescriptorSetLayout(S.dev, &dl, nullptr, &S.dslD));
    VkPushConstantRange pr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 96 };   // (3.7.1 the trace's 96: the camera and the sea)
    VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pl.setLayoutCount = 1; pl.pSetLayouts = &S.dslT; pl.pushConstantRangeCount = 1; pl.pPushConstantRanges = &pr;
    VKCHECK(vkCreatePipelineLayout(S.dev, &pl, nullptr, &S.plT)); pr.size = 96; pl.pSetLayouts = &S.dslD; VKCHECK(vkCreatePipelineLayout(S.dev, &pl, nullptr, &S.plD));
    auto pipe = [&](const uint32_t* code, size_t bytes, VkPipelineLayout lay, VkPipeline& out) {
        VkShaderModuleCreateInfo sm = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; sm.codeSize = bytes; sm.pCode = code; VkShaderModule mod;
        if (vkCreateShaderModule(S.dev, &sm, nullptr, &mod) != VK_SUCCESS) return false;
        VkComputePipelineCreateInfo cp = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO }; cp.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
        cp.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; cp.stage.module = mod; cp.stage.pName = "main"; cp.layout = lay;
        VkResult r = vkCreateComputePipelines(S.dev, VK_NULL_HANDLE, 1, &cp, nullptr, &out); vkDestroyShaderModule(S.dev, mod, nullptr); return r == VK_SUCCESS;
    };
    if (!pipe(SPV_TRACE, sizeof SPV_TRACE, S.plT, S.pT) || !pipe(SPV_DENOISE, sizeof SPV_DENOISE, S.plD, S.pD) || !pipe(SPV_SPATIAL, sizeof SPV_SPATIAL, S.plD, S.pS)) return fail("THE RAY-TRACING SHADERS DID NOT COMPILE");
    VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1 }, { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 6 + 28 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2 } };
    VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 3; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VKCHECK(vkCreateDescriptorPool(S.dev, &dp, nullptr, &S.dpool));
    VkDescriptorSetLayout lays[3] = { S.dslT, S.dslD, S.dslD }; VkDescriptorSet sets[3];
    VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = S.dpool; da.descriptorSetCount = 3; da.pSetLayouts = lays;
    VKCHECK(vkAllocateDescriptorSets(S.dev, &da, sets)); S.dsT = sets[0]; S.dsD[0] = sets[1]; S.dsD[1] = sets[2];
    if (!makeTlas(256)) return false;
    if (!makeBuf(S.lights, RT_NF * RT_LBLOCK * 48, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true) || !makeBuf(S.mats, 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true)) return false;   // (3.7 a block of lights a frame in flight; the looks, grown when meshes come)
    if (const char* e = getenv("FCF_RT_SPATIAL")) S.spatial = (float)atof(e);   // (3.9.14 0: the spatial pass off, to compare)
#ifdef FCF_GFX_VK
    fprintf(stderr, "RT: ray queries on %s (%s, on the renderer's device)\n", S.gpu, S.discrete ? "discrete" : "integrated or software");
#else
    fprintf(stderr, "RT: ray queries on %s (%s, %s)\n", S.gpu, S.discrete ? "discrete" : "integrated or software", S.glSem ? "GPU-side hand-over" : "CPU-side hand-over: slower");
#endif
    return true;
}

static void stop() {
#ifdef FCF_GFX_VK
    // 5.1 the device is the renderer's: it stays. What is ours goes once the frames in flight are done, and the frame being
    // recorded (a failure mid-trace leaves its builds in it): everything through gfx_vk.h's trash
    if (S.dev) {
        freeTargets(); for (auto& kv : S.blas) freeBlas(kv.second); S.blas.clear();
        dropAS(S.tlas); freeBuf(S.lights); freeBuf(S.mats); freeBuf(S.tlasBuf); freeBuf(S.scratch); for (Buf& b : S.instBuf) freeBuf(b);
        VkDevice dv = S.dev; VkPipeline ps[3] = { S.pT, S.pD, S.pS }; VkPipelineLayout pl[2] = { S.plT, S.plD }; VkDescriptorSetLayout dl[2] = { S.dslT, S.dslD }; VkDescriptorPool dp = S.dpool; VkQueryPool qp = S.qpool;
        gfx::vk::rec(); gfx::vk::later([=] { for (VkPipeline p : ps) if (p) vkDestroyPipeline(dv, p, nullptr); for (VkPipelineLayout l : pl) if (l) vkDestroyPipelineLayout(dv, l, nullptr);
            for (VkDescriptorSetLayout l : dl) if (l) vkDestroyDescriptorSetLayout(dv, l, nullptr); if (dp) vkDestroyDescriptorPool(dv, dp, nullptr); if (qp) vkDestroyQueryPool(dv, qp, nullptr); });
    }
#else
    if (S.dev) vkDeviceWaitIdle(S.dev);
    if (S.dev) {
        freeTargets(); for (auto& kv : S.blas) freeBlas(kv.second); S.blas.clear();
        dropAS(S.tlas); freeBuf(S.lights); freeBuf(S.mats); freeBuf(S.tlasBuf); freeBuf(S.scratch); for (Buf& b : S.instBuf) freeBuf(b);
        if (S.pT) vkDestroyPipeline(S.dev, S.pT, nullptr); if (S.pD) vkDestroyPipeline(S.dev, S.pD, nullptr); if (S.pS) vkDestroyPipeline(S.dev, S.pS, nullptr);
        if (S.plT) vkDestroyPipelineLayout(S.dev, S.plT, nullptr); if (S.plD) vkDestroyPipelineLayout(S.dev, S.plD, nullptr);
        if (S.dslT) vkDestroyDescriptorSetLayout(S.dev, S.dslT, nullptr); if (S.dslD) vkDestroyDescriptorSetLayout(S.dev, S.dslD, nullptr);
        if (S.dpool) vkDestroyDescriptorPool(S.dev, S.dpool, nullptr); if (S.qpool) vkDestroyQueryPool(S.dev, S.qpool, nullptr);
        for (int i = 0; i < RT_NF; i++) if (S.fence[i]) vkDestroyFence(S.dev, S.fence[i], nullptr);
        if (S.pool) vkDestroyCommandPool(S.dev, S.pool, nullptr);
        if (S.semGL) vkDestroySemaphore(S.dev, S.semGL, nullptr); if (S.semVK) vkDestroySemaphore(S.dev, S.semVK, nullptr);
        if (S.glSemGL) gl.DeleteSemaphores(1, &S.glSemGL); if (S.glSemVK) gl.DeleteSemaphores(1, &S.glSemVK);
        vkDestroyDevice(S.dev, nullptr);
    }
    if (S.inst) vkDestroyInstance(S.inst, nullptr);
    if (S.lib) SDL_UnloadObject(S.lib);
#endif
    char why[200]; memcpy(why, S.why, sizeof why); S = State(); S.tried = true; memcpy(S.why, why, sizeof why);
    g_rtUpload = nullptr; g_rtDraw = nullptr; g_rtFree = nullptr; g_rtRec = false;
}

} // namespace detail

// ---------------------------------------------------------------- rt.h interface
inline bool init() {
    using namespace detail;
    if (S.tried) return S.ok; S.tried = true;
    if (getenv("FCF_NO_RT")) { fail("TURNED OFF BY FCF_NO_RT"); return false; }
    S.ok = start(); if (!S.ok) { stop(); return false; }
    g_rtUpload = onUpload; g_rtDraw = onDraw; g_rtFree = onFree;
    return true;
}
inline bool available() { return detail::S.ok; }
inline const char* status() { return detail::S.ok ? detail::S.gpu : detail::S.why; }
inline int autoPreset() { return detail::S.ok && detail::S.discrete ? 1 : 0; }   // Low on a discrete card (6650 XT is the floor); Off on integrated
inline int preset() { return detail::S.ok ? detail::S.preset : 0; }
inline int looks() { return detail::S.matBuilds; }
inline int traceW() { return detail::S.ok && detail::S.preset > 0 ? detail::S.w : 0; }   // (5.0.2 the F3 overlay: the size it traces at)
inline int traceH() { return detail::S.ok && detail::S.preset > 0 ? detail::S.h : 0; }
inline void setPreset(int p) { if (detail::S.ok) { p = p < 0 ? 0 : p > 3 ? 3 : p; if (p != detail::S.preset) detail::S.reset = detail::S.matDirty = true; detail::S.preset = p; } }
inline bool active() { return detail::S.ok && detail::S.preset > 0; }
inline void invalidate() { detail::S.reset = true; }
inline int resets() { return detail::S.resets; }   // 3.9.7 (tests) frames traced with the history thrown away: a frame of noise each
inline float gpuMs() { return detail::S.ms; }
inline void beginInstances() { if (!active()) return; detail::S.insts.clear(); g_rtRec = true; g_rtModel = ident(); }
inline void endInstances() { g_rtRec = false; }
inline void shutdown() { if (detail::S.ok) detail::stop(); }

static float& SCALE = cv::f("rt_scale", 0.0f, 0.0f, 1.0f, "the size the rays are traced at, of the picture; 0: the preset's own (low a half, medium and high all of it)", cv::LOOK);   // (6.9.8 medium at 0.5: its lamps and contact shadows for about a quarter of its rays)
inline bool beginGbuffer(int rw, int rh) {
    using namespace detail;
    if (!active()) return false;
    float sc = SCALE > 0.2f ? SCALE : PRESETS[S.preset].scale; int w = std::max(8, (int)lroundf(rw * sc)), h = std::max(8, (int)lroundf(rh * sc));
    if ((w != S.w || h != S.h) && !makeTargets(w, h)) { stop(); return false; }   // a failure here turns ray tracing off for the session
#ifdef FCF_GFX_VK
    gfx::use(S.fbo, w, h); gfx::clear(true, true);   // (5.1 the renderer clears colours to 0, as below: no surface there)
#else
    glBindFramebuffer(GL_FRAMEBUFFER, S.fbo); glViewport(0, 0, w, h);
    GLfloat cc[4]; glGetFloatv(GL_COLOR_CLEAR_VALUE, cc); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glClearColor(cc[0], cc[1], cc[2], cc[3]);
#endif
    return true;
}

// 3.7 this frame's lights (12 floats each: position, range; colour, kind; aim, cone's start) and the sun's and
// sky's light for the bounce. Copied; they go to the GPU with the next trace()
inline void setLights(const float* l, int n) { using namespace detail; if (!S.ok) return; S.nLights = std::min(n, RT_MAXL); S.lightCPU.assign(l, l + (size_t)S.nLights * 12); }
inline void setSky(V3 sunCol, V3 sky) { using namespace detail; S.sunCol[0] = sunCol.x; S.sunCol[1] = sunCol.y; S.sunCol[2] = sunCol.z; S.sky[0] = sky.x; S.sky[1] = sky.y; S.sky[2] = sky.z; }
inline int features() { using namespace detail; return active() ? PRESETS[S.preset].feat & (S.seaOn ? ~0 : ~4) : 0; }   // 1 the lights traced, 2 the bounce, 4 the sea's refraction
// 3.7.1 the sea's level this frame (the tide), or no sea; and the image of what is seen through it (GL texture, 0: none)
inline void setDeep(bool d) { detail::S.deep = d; }   // 6.7 the camera is in a bunker's level: the bounce carries the lamps' light
inline void setNight(bool n) { detail::S.night = n; }   // 3.7.2
#ifdef FCF_GFX_VK
inline bool bindLit(int unit) { using namespace detail; if (!active() || !S.lit.img || S.joinPending) return false; gfx::bind(unit, S.lit.tex); return true; }   // (5.1 the renderer's image)
#else
inline bool bindLit(int unit) { using namespace detail; if (!active() || !S.lit.tex) return false;
    GLint u = 0; glGetIntegerv(GL_ACTIVE_TEXTURE, &u); glActiveTexture(GL_TEXTURE0 + unit); glBindTexture(GL_TEXTURE_2D, S.lit.tex); glActiveTexture((GLenum)u); return true; }
#endif
inline void setHide(const float* h, int n) { using namespace detail; memcpy(S.hide, h, sizeof S.hide); S.nHide = n; }   // 3.7.1
inline void setSea(bool on, float level) { detail::S.seaOn = on; detail::S.sea = level; }
#ifdef FCF_GFX_VK
inline bool bindRefr(int unit) { using namespace detail; if (!active() || !S.refr.img || S.joinPending) return false; gfx::bind(unit, S.refr.tex); return true; }   // (5.2.0 not while the compute queue may still be writing it)
// 5.2.0 before the main pass: the graphics queue waits for the ray tracing from here, and what it made is bound
inline void joinMain() { using namespace detail; gfx::vk::asyncJoin(); if (!S.joinPending) return; S.joinPending = false;
    gfx::bind(RT_UNIT_VIS, S.vis.tex); gfx::bind(RT_UNIT_POS, S.gPos.tex); gfx::bind(RT_UNIT_LIT, S.lit.tex); }
inline bool asyncOn() { return vkp::d.async != 0 && active(); }   // (5.1 the renderer's image)
#else
inline bool bindRefr(int unit) { using namespace detail; if (!active() || !S.refr.tex) return false;   // (a GL name, not a gfx:: handle: bound here)
    GLint u = 0; glGetIntegerv(GL_ACTIVE_TEXTURE, &u); glActiveTexture(GL_TEXTURE0 + unit); glBindTexture(GL_TEXTURE_2D, S.refr.tex); glActiveTexture((GLenum)u); return true; }
inline void joinMain() {}   // (5.2.0 the GL build: trace binds its images itself)
inline bool asyncOn() { return false; }
#endif
inline void trace(const M4& VP, V3 cam, V3 sun) {
    using namespace detail;
    if (!active() || !S.w) return;
    const Preset& P = PRESETS[S.preset];
#ifdef FCF_GFX_VK
    // 5.1 into the renderer's command buffer, after the G-buffer's pass: the queue orders it after the G-buffer and before
    // the main pass. This frame's slot is the renderer's (its last use done: rec() waited for it)
    gfx::vk::rec(); gfx::vk::endRendering(); int fi = gfx::vk::slot; VkCommandBuffer c = gfx::vk::cmd;
    auto abandon = [](VkCommandBuffer) {};   // (a failure part-way: what is recorded stays in the frame; stop() frees after it)
#else
    GLuint texs[5] = { S.gPos.tex, S.gNrm.tex, S.vis.tex, S.lit.tex, S.refr.tex }; GLenum lays[5] = { RT_GL_LAYOUT_GENERAL, RT_GL_LAYOUT_GENERAL, RT_GL_LAYOUT_GENERAL, RT_GL_LAYOUT_GENERAL, RT_GL_LAYOUT_GENERAL };
    if (S.glSem) { gl.SignalSemaphore(S.glSemGL, 0, nullptr, 5, texs, lays); glFlush(); } else glFinish();

    int fi = S.fi; VkCommandBuffer c = S.cmd[fi];
    auto abandon = [](VkCommandBuffer cb) { vkEndCommandBuffer(cb); };
    vkWaitForFences(S.dev, 1, &S.fence[fi], VK_TRUE, UINT64_MAX);
#endif
    if (S.timestamps && S.slotUsed[fi]) {
        uint64_t ts[2]; if (vkGetQueryPoolResults(S.dev, S.qpool, fi * 2, 2, sizeof ts, ts, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) S.ms = S.ms * 0.9f + (float)((ts[1] - ts[0]) * S.tsPeriod * 1e-6) * 0.1f;
    }
    // meshes seen for the first time: their BLAS goes into this command buffer (3.7.1 found first: their looks must be in the buffer below)
    std::vector<Blas*> fresh; VkDeviceSize scratchNeed = 0;
    for (auto& in : S.insts) { Blas& b = S.blas[in.key]; if (!b.as && !b.idx.empty() && b.seen != S.frame + 1) { b.seen = S.frame + 1; fresh.push_back(&b); scratchNeed += buildBlas(c, b, 0, true); } }
    std::vector<Blas*> refits; for (auto& in : S.insts) { auto it = S.blas.find(in.key); if (it != S.blas.end() && it->second.refit && it->second.as && it->second.seen != S.frame + 1) { it->second.seen = S.frame + 1; refits.push_back(&it->second); scratchNeed += refitBlas(VK_NULL_HANDLE, it->second, 0, fi, true); } }   // (3.9.7 bodies posed this frame)
    // 3.7 new meshes: every traced mesh's triangles' looks into one buffer again (rare: a track loading), each at its offset
    // 6.9.8 a new mesh's go after the last one's, touching nothing a frame in flight reads; all of them again only when there is no room, or the
    // preset has changed. (It had been all of them, and the card stopped, for every mesh streamed in: on Low too, which reads none)
    if (looksUsed() && !S.matDirty) { size_t add = 0; for (Blas* b : fresh) add += b->mat.size(); if (S.mats.size < (S.matEnd + add + 4) * 4) S.matDirty = true;
        else for (Blas* b : fresh) { b->matOff = (uint32_t)(S.matEnd / 2); if (!b->mat.empty()) memcpy((uint32_t*)S.mats.map + S.matEnd, b->mat.data(), b->mat.size() * 4); S.matEnd += b->mat.size(); b->placed = true; } }
    if (S.matDirty && (looksUsed() || !S.mats.buf)) {
        vkDeviceWaitIdle(S.dev); size_t tot = 0; for (auto& kv : S.blas) { bool used = kv.second.as || std::find(fresh.begin(), fresh.end(), &kv.second) != fresh.end(); kv.second.matOff = (uint32_t)(tot / 2); if (used) tot += kv.second.mat.size(); }   // (3.7.1 only the traced ones)
        if (tot / 2 >= (1u << 24)) { fail("TOO MANY TRIANGLES FOR THE BOUNCE LIGHT"); stop(); return; }
        if (S.mats.size < (tot + 4) * 4) { freeBuf(S.mats); if (!makeBuf(S.mats, (tot + 4) * 4 * 3 / 2 + (1u << 20), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true, true)) { stop(); return; } }
        for (auto& kv : S.blas) if (!kv.second.mat.empty() && (kv.second.as || std::find(fresh.begin(), fresh.end(), &kv.second) != fresh.end())) memcpy((uint32_t*)S.mats.map + (size_t)kv.second.matOff * 2, kv.second.mat.data(), kv.second.mat.size() * 4);
        writeDescriptors(); S.matDirty = false; S.matEnd = tot; S.matBuilds++;
    }
    { float* L = (float*)((char*)S.lights.map + (size_t)fi * RT_LBLOCK * 48); int nl = std::min(S.nLights, RT_MAXL); if (nl) memcpy(L, S.lightCPU.data(), (size_t)nl * 48); memcpy(L + RT_MAXL * 12, S.hide, sizeof S.hide); M4 iv = inverse(VP); memcpy(L + (RT_MAXL + 2) * 12, iv.m, 64); }   // (3.7 this frame's lights, in this frame's half)
    // this frame's instances (grow the buffers if there are more than ever before)
    uint32_t ni = 0;
    for (auto& in : S.insts) { auto it = S.blas.find(in.key); if (it != S.blas.end() && (it->second.as || !it->second.idx.empty())) ni++; }
    if (ni > S.tlasCap) { uint32_t cap = S.tlasCap; while (cap < ni) cap *= 2; if (!makeTlas(cap)) { stop(); return; } }
    if ((!fresh.empty() || !refits.empty()) && !ensureScratch(scratchNeed)) { stop(); return; }

    VkMemoryBarrier mb = { VK_STRUCTURE_TYPE_MEMORY_BARRIER }; mb.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT | VK_ACCESS_MEMORY_READ_BIT; mb.dstAccessMask = VK_ACCESS_MEMORY_WRITE_BIT | VK_ACCESS_MEMORY_READ_BIT;
#ifdef FCF_GFX_VK
    if (S.timestamps) vkCmdResetQueryPool(c, S.qpool, fi * 2, 2);
    // every image to GENERAL (the G-buffer's were drawn into, what the main pass sampled was read-only): gfx_vk.h's whole-
    // image barriers, all that came before against all after; and everything earlier frames did to the TLAS, scratch and history
    for (Img* m : { &S.gPos, &S.gNrm, &S.vis, &S.raw, &S.hist[0], &S.hist[1], &S.prevPos, &S.lit, &S.rawL, &S.histL[0], &S.histL[1], &S.refr, &S.rawB, &S.histB[0], &S.histB[1] }) {
        gfx::vk::Img& im = gfx::vk::tex[m->tex]; if (im.layout != VK_IMAGE_LAYOUT_GENERAL) gfx::vk::barrierImg(im, VK_IMAGE_LAYOUT_GENERAL); }
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
    // 5.2.0 (the user: "Run ray tracing alongside the rest of the frame") from here on the compute queue where there is one
    // of its own: the graphics queue goes on to the shadow maps, the cube map and the reflections meanwhile, and waits for
    // this only at the main pass (joinMain). What it reads from here is not left bound for those passes to sample
    gfx::bind(RT_UNIT_VIS, 0); gfx::bind(RT_UNIT_POS, 0); gfx::bind(RT_UNIT_LIT, 0); S.joinPending = false;
    struct AsyncEnd { ~AsyncEnd() { gfx::vk::asyncEnd(); } } asyncEndGuard;   // (however this returns, the graphics queue's commands carry on in their own buffer)
    if (gfx::vk::asyncBegin()) c = gfx::vk::cmd;
    if (S.timestamps) vkCmdWriteTimestamp(c, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, S.qpool, fi * 2);   // (after the barrier: the frame's draws before it not counted)
    VkImageMemoryBarrier acq[5]; int k = 0;
#else
    vkResetFences(S.dev, 1, &S.fence[fi]);
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(c, &bi);
    if (S.timestamps) { vkCmdResetQueryPool(c, S.qpool, fi * 2, 2); vkCmdWriteTimestamp(c, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, S.qpool, fi * 2); }
    // take the shared images back from GL; and wait for everything the previous frame did to the TLAS, scratch and history
    VkImageMemoryBarrier acq[5]; int k = 0;
    for (Img* m : { &S.gPos, &S.gNrm, &S.vis, &S.lit, &S.refr }) acq[k++] = imgBarrier(m->img, 0, VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_QUEUE_FAMILY_EXTERNAL, S.qf);
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &mb, 0, nullptr, 5, acq);
#endif

    VkDeviceSize off = 0; gfx::gpuMark("rt build"); for (Blas* b : fresh) { VkDeviceSize u = buildBlas(c, *b, off, false); if (!u) { abandon(c); stop(); return; } off += u; }
    for (Blas* b : refits) { VkDeviceSize u = refitBlas(c, *b, off, fi, false); if (!u) { abandon(c); stop(); return; } off += u; }
    VkMemoryBarrier asb = { VK_STRUCTURE_TYPE_MEMORY_BARRIER }; asb.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR; asb.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR | VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
    if (!fresh.empty() || !refits.empty()) vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, 0, 1, &asb, 0, nullptr, 0, nullptr);

    // TLAS: one instance per draw the shadow pass made
    if (getenv("FCF_RT_DEBUG") && S.frame % 30 == 2) { fprintf(stderr, "RT: %d instances:", (int)S.insts.size());   // (3.7.3 developers: what the rays can hit)
        for (auto& in : S.insts) { auto it = S.blas.find(in.key); fprintf(stderr, " [%p %s %d tris at %.0f,%.0f,%.0f]", in.key, it == S.blas.end() ? "NONE" : it->second.as ? "ok" : "new", it == S.blas.end() ? 0 : (int)(it->second.mat.size() / 2), in.m[3], in.m[7], in.m[11]); }
        fprintf(stderr, "\n"); }
    auto* ia = (VkAccelerationStructureInstanceKHR*)S.instBuf[fi].map; uint32_t n = 0;
    for (auto& in : S.insts) {
        auto it = S.blas.find(in.key); if (it == S.blas.end() || !it->second.as) continue;
        { static const char* sk = getenv("FCF_RT_SKIP"); if (sk && strtoul(sk, nullptr, 16) == (unsigned long)(uintptr_t)in.key) continue; }   // (developers: leave one mesh out)
        VkAccelerationStructureInstanceKHR& d = ia[n++]; memcpy(d.transform.matrix, in.m, sizeof in.m);
        d.instanceCustomIndex = it->second.matOff & 0xFFFFFF; d.mask = 0xFF; d.instanceShaderBindingTableRecordOffset = 0; d.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;   // (3.7 the custom index: where its triangles' looks start)
        d.accelerationStructureReference = it->second.addr;
    }
    VkAccelerationStructureGeometryKHR g = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR }; g.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    g.geometry.instances = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR }; g.geometry.instances.data.deviceAddress = S.instBuf[fi].addr;
    VkAccelerationStructureBuildGeometryInfoKHR tb = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR }; tb.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    tb.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR; tb.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; tb.geometryCount = 1; tb.pGeometries = &g;
    tb.dstAccelerationStructure = S.tlas; tb.scratchData.deviceAddress = scratchAddr();
    VkAccelerationStructureBuildRangeInfoKHR range = { n, 0, 0, 0 }; const VkAccelerationStructureBuildRangeInfoKHR* pr = &range;
    vkCmdBuildAccelerationStructuresKHR(c, 1, &tb, &pr);
    asb.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR | VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &asb, 0, nullptr, 0, nullptr);

    // trace
    struct { float sun[4], prm[4]; uint32_t frm[4]; float sunCol[4], sky[4], cam[4]; } tp = { { sun.x, sun.y, sun.z, P.sunTan }, { P.tMax, 0.05f, P.aoDist, (float)S.nHide },
        { S.frame, (uint32_t)((P.feat & 1) ? std::min(S.nLights, RT_MAXL) : 0), (uint32_t)(fi * RT_LBLOCK), (uint32_t)((P.feat & (S.seaOn ? ~0 : ~4)) | (S.deep ? 32 : 0)) }, { S.sunCol[0], S.sunCol[1], S.sunCol[2], (P.feat & 8) ? P.skyDist : 0 }, { S.sky[0], S.sky[1], S.sky[2], S.night ? 1.0f : 0.0f },
        { cam.x, cam.y, cam.z, S.sea } };   // (3.7 the lights, the bounce; 3.7.1 the sea, where there is one)
    V3 sn = norm(sun); tp.sun[0] = sn.x; tp.sun[1] = sn.y; tp.sun[2] = sn.z;
    uint32_t gx = (uint32_t)(S.w + 7) / 8, gy = (uint32_t)(S.h + 7) / 8;
    vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, S.pT); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, S.plT, 0, 1, &S.dsT, 0, nullptr);
    gfx::gpuMark("rt trace");
    vkCmdPushConstants(c, S.plT, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof tp, &tp); vkCmdDispatch(c, gx, gy, 1);
    VkMemoryBarrier cb = { VK_STRUCTURE_TYPE_MEMORY_BARRIER }; cb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; cb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &cb, 0, nullptr, 0, nullptr);

    // denoise into the shared visibility image and the next history
    struct { float prevVP[16], cam[4], prm[4]; } dp; memcpy(dp.prevVP, S.prevVP.m, sizeof dp.prevVP);
    dp.cam[0] = cam.x; dp.cam[1] = cam.y; dp.cam[2] = cam.z; dp.cam[3] = S.reset ? 1.0f : 0.0f; dp.prm[0] = 0.12f; dp.prm[1] = 32; dp.prm[2] = 0; dp.prm[3] = S.spatial > 0 ? 1.0f : 0.0f;   // (4.2 w: the spatial pass will add the bounce)
    vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, S.pD); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, S.plD, 0, 1, &S.dsD[S.parity], 0, nullptr);
    gfx::gpuMark("rt denoise");
    vkCmdPushConstants(c, S.plD, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof dp, &dp); vkCmdDispatch(c, gx, gy, 1);
    // 3.9.14 then across the picture: each pixel averaged with its neighbours on the same surface (spatial.comp)
    if (S.spatial > 0) {
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &cb, 0, nullptr, 0, nullptr);
        dp.prm[0] = S.spatial; dp.prm[1] = 4; dp.prm[2] = (P.feat & 2) ? 1.0f : 0.0f; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, S.pS);   // (5.1.5 z: the bounce is traced (High only); Medium skips the bounce taps)
        gfx::gpuMark("rt spatial");
        vkCmdPushConstants(c, S.plD, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof dp, &dp); vkCmdDispatch(c, gx, gy, 1);
    }
    gfx::gpuMark("rt end");

    // keep this frame's positions for next frame's reprojection
    cb.srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT; cb.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &cb, 0, nullptr, 0, nullptr);
    VkImageCopy ic = {}; ic.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; ic.dstSubresource = ic.srcSubresource; ic.extent = { (uint32_t)S.w, (uint32_t)S.h, 1 };
    vkCmdCopyImage(c, S.gPos.img, VK_IMAGE_LAYOUT_GENERAL, S.prevPos.img, VK_IMAGE_LAYOUT_GENERAL, 1, &ic);

#ifdef FCF_GFX_VK
    // what the main pass samples, read-only from here (whole-image barriers: the trace's writes and the copy before any read);
    // on the units it reads them from, as the GL path's below
    if (S.timestamps) vkCmdWriteTimestamp(c, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, S.qpool, fi * 2 + 1);
    for (Img* m : { &S.vis, &S.gPos, &S.lit, &S.refr }) gfx::vk::barrierImg(gfx::vk::tex[m->tex], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    S.slotUsed[fi] = true; (void)acq; (void)k;
    S.joinPending = true;   // (5.2.0 bound for the main pass by joinMain, once the graphics queue waits for this)
#else
    // give the shared images back to GL
    k = 0; for (Img* m : { &S.gPos, &S.gNrm, &S.vis, &S.lit, &S.refr }) acq[k++] = imgBarrier(m->img, VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT, 0, VK_IMAGE_LAYOUT_GENERAL, S.qf, VK_QUEUE_FAMILY_EXTERNAL);
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 5, acq);
    if (S.timestamps) vkCmdWriteTimestamp(c, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, S.qpool, fi * 2 + 1);
    vkEndCommandBuffer(c);

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &c;
    if (S.glSem) { si.waitSemaphoreCount = 1; si.pWaitSemaphores = &S.semGL; si.pWaitDstStageMask = &waitStage; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &S.semVK; }
    if (vkQueueSubmit(S.q, 1, &si, S.fence[fi]) != VK_SUCCESS) { fail("VKQUEUESUBMIT FAILED"); stop(); return; }
    S.slotUsed[fi] = true;
    if (S.glSem) gl.WaitSemaphore(S.glSemVK, 0, nullptr, 5, texs, lays);
    else vkWaitForFences(S.dev, 1, &S.fence[fi], VK_TRUE, UINT64_MAX);

    GLint unit = 0; glGetIntegerv(GL_ACTIVE_TEXTURE, &unit);
    glActiveTexture(GL_TEXTURE0 + RT_UNIT_VIS); glBindTexture(GL_TEXTURE_2D, S.vis.tex); glActiveTexture(GL_TEXTURE0 + RT_UNIT_POS); glBindTexture(GL_TEXTURE_2D, S.gPos.tex);
    glActiveTexture(GL_TEXTURE0 + RT_UNIT_LIT); glBindTexture(GL_TEXTURE_2D, S.lit.tex);   // (3.7)
    glActiveTexture((GLenum)unit);
#endif
    #ifdef FCF_GFX_VK
    for (Blas* b : fresh) freeBuf(b->in);   // (6.9.8 what it was built from: a second copy of the town, kept for nothing)
#endif
    if (S.reset) S.resets++; S.prevVP = VP; S.reset = false; S.parity ^= 1; S.fi = (S.fi + 1) % RT_NF; S.frame++;
}

} // namespace rt
