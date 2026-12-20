// gfx_vk.h — gfx.h on Vulkan 1.3, desktop only. Selected with -DFCF_GFX_VK.
#pragma once
#include <vulkan/vulkan.h>
#include <SDL.h>
#include <SDL_vulkan.h>
#include <vector>
#include <cstring>
#include <cstdio>

namespace gfx {

namespace vkx {

struct Gpu {
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice phys = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t queueFamily = 0;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat swapchainFormat = VK_FORMAT_B8G8R8A8_UNORM;
    VkExtent2D swapchainExtent{ 1280, 720 };
    std::vector<VkImage> swapImages;
    std::vector<VkImageView> swapViews;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    bool rayQuery = false;
    int preset = 0;                 // 0 off, 1 low, 2 med, 3 high
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rtProps{};
};

static Gpu g;

inline bool extSupported(VkPhysicalDevice phys, const char* name) {
    uint32_t n = 0;
    vkEnumerateDeviceExtensionProperties(phys, nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> e(n);
    vkEnumerateDeviceExtensionProperties(phys, nullptr, &n, e.data());
    for (auto& x : e) if (std::strcmp(x.extensionName, name) == 0) return true;
    return false;
}

inline void createSwapchain(int width, int height) {
    if (!g.device || !g.surface) return;
    VkSurfaceCapabilitiesKHR caps{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(g.phys, g.surface, &caps);

    uint32_t nFmt = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(g.phys, g.surface, &nFmt, nullptr);
    std::vector<VkSurfaceFormatKHR> fmts(nFmt);
    vkGetPhysicalDeviceSurfaceFormatsKHR(g.phys, g.surface, &nFmt, fmts.data());

    VkSurfaceFormatKHR chosen = fmts.empty()
        ? VkSurfaceFormatKHR{ VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR }
        : fmts[0];
    for (auto& f : fmts) {
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosen = f;
            break;
        }
    }

    VkExtent2D ext = caps.currentExtent;
    if (ext.width == UINT32_MAX) {
        ext.width = (uint32_t)(width > 0 ? width : 1280);
        ext.height = (uint32_t)(height > 0 ? height : 720);
    }

    uint32_t imgCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && imgCount > caps.maxImageCount) imgCount = caps.maxImageCount;

    VkSwapchainCreateInfoKHR sci{ VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    sci.surface = g.surface;
    sci.minImageCount = imgCount;
    sci.imageFormat = chosen.format;
    sci.imageColorSpace = chosen.colorSpace;
    sci.imageExtent = ext;
    sci.imageArrayLayers = 1;
    sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sci.preTransform = caps.currentTransform;
    sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    sci.clipped = VK_TRUE;
    sci.oldSwapchain = g.swapchain;

    VkSwapchainKHR nextSc = VK_NULL_HANDLE;
    if (vkCreateSwapchainKHR(g.device, &sci, nullptr, &nextSc) != VK_SUCCESS) return;

    for (auto v : g.swapViews) if (v) vkDestroyImageView(g.device, v, nullptr);
    g.swapViews.clear();
    g.swapImages.clear();
    if (g.swapchain) vkDestroySwapchainKHR(g.device, g.swapchain, nullptr);

    g.swapchain = nextSc;
    g.swapchainFormat = chosen.format;
    g.swapchainExtent = ext;

    uint32_t actual = 0;
    vkGetSwapchainImagesKHR(g.device, g.swapchain, &actual, nullptr);
    g.swapImages.resize(actual);
    vkGetSwapchainImagesKHR(g.device, g.swapchain, &actual, g.swapImages.data());

    g.swapViews.resize(actual);
    for (uint32_t i = 0; i < actual; i++) {
        VkImageViewCreateInfo ivci{ VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        ivci.image = g.swapImages[i];
        ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        ivci.format = g.swapchainFormat;
        ivci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCreateImageView(g.device, &ivci, nullptr, &g.swapViews[i]);
    }
}

// Call after SDL_CreateWindow, before any gfx object. Window must be SDL_WINDOW_VULKAN.
inline void initDevice(SDL_Window* window) {
    uint32_t extCount = 0;
    SDL_Vulkan_GetInstanceExtensions(window, &extCount, nullptr);
    std::vector<const char*> exts(extCount);
    SDL_Vulkan_GetInstanceExtensions(window, &extCount, exts.data());
    exts.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);

    VkApplicationInfo app{ VK_STRUCTURE_TYPE_APPLICATION_INFO };
    app.pApplicationName = "Fog City Fury";
    app.apiVersion = VK_API_VERSION_1_3;

    VkInstanceCreateInfo ici{ VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = (uint32_t)exts.size();
    ici.ppEnabledExtensionNames = exts.data();
    if (vkCreateInstance(&ici, nullptr, &g.instance) != VK_SUCCESS) {
        std::fprintf(stderr, "vk: no instance
");
        return;
    }
    if (!SDL_Vulkan_CreateSurface(window, g.instance, &g.surface)) {
        std::fprintf(stderr, "vk: no surface
");
        return;
    }

    uint32_t nd = 0;
    vkEnumeratePhysicalDevices(g.instance, &nd, nullptr);
    std::vector<VkPhysicalDevice> devs(nd);
    vkEnumeratePhysicalDevices(g.instance, &nd, devs.data());
    for (auto d : devs) {
        uint32_t nq = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(d, &nq, nullptr);
        std::vector<VkQueueFamilyProperties> q(nq);
        vkGetPhysicalDeviceQueueFamilyProperties(d, &nq, q.data());
        for (uint32_t i = 0; i < nq; i++) {
            VkBool32 present = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(d, i, g.surface, &present);
            if (present && (q[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && (q[i].queueFlags & VK_QUEUE_COMPUTE_BIT)) {
                g.phys = d;
                g.queueFamily = i;
                break;
            }
        }
        if (g.phys) break;
    }
    if (!g.phys) {
        std::fprintf(stderr, "vk: no device
");
        return;
    }

    VkPhysicalDeviceVulkan13Features sup13{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
    VkPhysicalDeviceVulkan12Features sup12{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES };
    sup12.pNext = &sup13;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR supAs{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR };
    supAs.pNext = &sup12;
    VkPhysicalDeviceRayQueryFeaturesKHR supRq{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
    supRq.pNext = &supAs;

    VkPhysicalDeviceFeatures2 f2{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
    f2.pNext = &supRq;
    vkGetPhysicalDeviceFeatures2(g.phys, &f2);

    g.rayQuery = extSupported(g.phys, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
              && extSupported(g.phys, VK_KHR_RAY_QUERY_EXTENSION_NAME)
              && extSupported(g.phys, VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
              && supAs.accelerationStructure
              && supRq.rayQuery
              && sup12.bufferDeviceAddress;

    g.rtProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 p2{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
    p2.pNext = &g.rtProps;
    vkGetPhysicalDeviceProperties2(g.phys, &p2);

    const float prio = 1.f;
    VkDeviceQueueCreateInfo qci{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
    qci.queueFamilyIndex = g.queueFamily;
    qci.queueCount = 1;
    qci.pQueuePriorities = &prio;

    std::vector<const char*> dx = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    if (g.rayQuery) {
        dx.push_back(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME);
        dx.push_back(VK_KHR_RAY_QUERY_EXTENSION_NAME);
        dx.push_back(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
        dx.push_back(VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME);
    }

    VkPhysicalDeviceVulkan13Features f13{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
    f13.dynamicRendering = sup13.dynamicRendering ? VK_TRUE : VK_FALSE;
    f13.synchronization2 = sup13.synchronization2 ? VK_TRUE : VK_FALSE;

    VkPhysicalDeviceVulkan12Features f12{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES };
    f12.pNext = &f13;
    f12.bufferDeviceAddress = (g.rayQuery && sup12.bufferDeviceAddress) ? VK_TRUE : VK_FALSE;
    f12.scalarBlockLayout = sup12.scalarBlockLayout ? VK_TRUE : VK_FALSE;

    VkPhysicalDeviceAccelerationStructureFeaturesKHR asF{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR };
    VkPhysicalDeviceRayQueryFeaturesKHR rqF{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
    if (g.rayQuery) {
        asF.pNext = &f12;
        asF.accelerationStructure = VK_TRUE;
        rqF.pNext = &asF;
        rqF.rayQuery = VK_TRUE;
    }

    VkDeviceCreateInfo dci{ VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
    dci.pNext = g.rayQuery ? (void*)&rqF : (void*)&f12;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = (uint32_t)dx.size();
    dci.ppEnabledExtensionNames = dx.data();
    if (vkCreateDevice(g.phys, &dci, nullptr, &g.device) != VK_SUCCESS) {
        std::fprintf(stderr, "vk: device failed
");
        g.rayQuery = false;
        return;
    }
    vkGetDeviceQueue(g.device, g.queueFamily, 0, &g.queue);

    g.preset = g.rayQuery ? 1 : 0;

    VkCommandPoolCreateInfo pci{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    pci.queueFamilyIndex = g.queueFamily;
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    vkCreateCommandPool(g.device, &pci, nullptr, &g.pool);

    VkCommandBufferAllocateInfo ai{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    ai.commandPool = g.pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;
    vkAllocateCommandBuffers(g.device, &ai, &g.cmd);

    int w = 1280, h = 720;
    SDL_GetWindowSize(window, &w, &h);
    createSwapchain(w, h);
}

inline void shutdown() {
    if (!g.device) return;
    vkDeviceWaitIdle(g.device);
    for (auto v : g.swapViews) if (v) vkDestroyImageView(g.device, v, nullptr);
    g.swapViews.clear();
    g.swapImages.clear();
    if (g.pool) vkDestroyCommandPool(g.device, g.pool, nullptr);
    if (g.swapchain) vkDestroySwapchainKHR(g.device, g.swapchain, nullptr);
    vkDestroyDevice(g.device, nullptr);
    if (g.surface) vkDestroySurfaceKHR(g.instance, g.surface, nullptr);
    if (g.instance) vkDestroyInstance(g.instance, nullptr);
    g = Gpu();
}

} // namespace vkx

inline void init() {}
inline int maxSamples() { return 4; }
inline int maxAniso() { return 16; }

inline void rtInvalidateStatic() { vkx::g.preset = vkx::g.rayQuery ? vkx::g.preset : 0; }
inline int rtPreset() { return vkx::g.preset; }
inline void rtSetPreset(int p) { vkx::g.preset = vkx::g.rayQuery ? (p < 0 ? 0 : p > 3 ? 3 : p) : 0; }

inline void rtFrame(V3 sunDir, float angularRadius) {
    if (!vkx::g.rayQuery || vkx::g.preset == 0) return;
    (void)sunDir;
    (void)angularRadius;
}

inline void tex2D(Tex&, Fmt, int, int, const void*, Sampler) {}
inline void texCube(Tex&, Fmt, int, Sampler) {}
inline void renderbuffer(Tex&, Fmt, int, int, int) {}
inline void aniso(Tex, int) {}
inline void mips(Tex) {}
inline void bind(int, Tex) {}
inline void target(Target&, Tex, int, Tex) {}
inline void use(Target, int, int) {}
inline void clear(bool, bool) {}
inline void resolve(Target, Target, int, int) {}
inline void buffer(Buf&, Layout) {}
inline void data(Buf, const void*, size_t, bool) {}
inline void draw(Buf, int, int) {}
inline void mesh(Buf&, const void*, int, const uint32_t*, int) {}
inline void drawMesh(Buf, int) {}
inline void drawMeshRange(Buf, int, int) {}
inline void drawFull() {}
inline void depthTest(bool) {}
inline void depthWrite(bool) {}
inline void blend(Blend) {}
inline void keepAlpha(bool) {}
inline void offset(float, float) {}
inline void cull(bool) {}
inline void readRGBA(int, int, unsigned char*) {}
inline void finish() { if (vkx::g.device) vkDeviceWaitIdle(vkx::g.device); }

} // namespace gfx

struct Prog {
    void use() {}
    bool has(const char*) { return false; }
    void f1(const char*, float) {}
    void f2(const char*, float, float) {}
    void i1(const char*, int) {}
    void v3(const char*, V3) {}
    void v4(const char*, float, float, float, float) {}
    void v4n(const char*, int, const float*) {}
    void m4(const char* name, const M4& m) { (void)name; (void)m; }
};
