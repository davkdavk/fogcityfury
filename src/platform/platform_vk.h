// platform_vk.h - 5.1 the window, the Vulkan instance, device, queue and swapchain (docs/VULKAN.md section 3).
// Built with -DFCF_GFX_VK. platform.h's plat:: display calls use what is here; gfx_vk.h draws with this device and
// hands each finished frame to present() (its endFrame blits the screen image into the swapchain image).
#pragma once
#include "vk_loader.h"   // (the API's functions, loaded at run time through SDL: no -lvulkan, the same on Windows)
#include <cstdlib>
#include <cstring>
#include <vector>

namespace vkp {
struct Dev {
    VkInstance instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    VkPhysicalDevice phys = VK_NULL_HANDLE;
    VkPhysicalDeviceProperties props = {};
    VkPhysicalDeviceFeatures feats = {};
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t family = 0;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat swapFormat = VK_FORMAT_B8G8R8A8_UNORM;
    VkExtent2D swapExtent = { 0, 0 };
    std::vector<VkImage> swapImages;
    std::vector<VkSemaphore> swapDone;   // (one a swapchain image: signalled by the frame's submit, waited by its present)
    bool vsync = true, wantRecreate = false;
    PFN_vkCmdPushDescriptorSetKHR pushDescriptors = nullptr;
    bool tess = false, aniso = false;
    bool rt = false; const char* rtWhy = "NOT STARTED";
    // 5.2.0 (the user: "Run ray tracing alongside the rest of the frame") the ray tracing on a compute queue of its own,
    // while the graphics queue draws the shadow maps and reflections: async 1 a compute-only queue family (AMD's async
    // compute), 2 forced onto the one queue (FCF_VK_ASYNC=force: the split frame tested where there is no second queue),
    // 0 off (FCF_VK_ASYNC=0, or no such family)
    int async = 0; uint32_t cfamily = 0; VkQueue cqueue = VK_NULL_HANDLE; const char* asyncWhy = "";   // 5.1 the ray tracer's extensions and features on (rt_vk.h, on this device), else why not
};
static Dev d;
static int validationMessages = 0;

static VKAPI_ATTR VkBool32 VKAPI_CALL debugCB(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* m, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) { validationMessages++; fprintf(stderr, "vk validation: %s\n", m->pMessage); }
    return VK_FALSE;
}
static bool hasExt(VkPhysicalDevice p, const char* name) {
    uint32_t n = 0; vkEnumerateDeviceExtensionProperties(p, nullptr, &n, nullptr); std::vector<VkExtensionProperties> e(n);
    vkEnumerateDeviceExtensionProperties(p, nullptr, &n, e.data());
    for (auto& x : e) if (!strcmp(x.extensionName, name)) return true;
    return false;
}

// the swapchain for the window's drawable size now; FIFO with vsync, else MAILBOX, else IMMEDIATE
static bool makeSwapchain(int w, int h) {
    if (!d.surface) return false;   // (5.3.0 Android: the app is in the background, its surface gone)
    if (d.device) vkDeviceWaitIdle(d.device);
    VkSurfaceCapabilitiesKHR caps; vkGetPhysicalDeviceSurfaceCapabilitiesKHR(d.phys, d.surface, &caps);
    uint32_t n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(d.phys, d.surface, &n, nullptr); std::vector<VkSurfaceFormatKHR> fmts(n);
    vkGetPhysicalDeviceSurfaceFormatsKHR(d.phys, d.surface, &n, fmts.data());
    VkSurfaceFormatKHR f = fmts.empty() ? VkSurfaceFormatKHR{ VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR } : fmts[0];
    for (auto& x : fmts) if ((x.format == VK_FORMAT_B8G8R8A8_UNORM || x.format == VK_FORMAT_R8G8B8A8_UNORM) && x.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { f = x; break; }   // (UNORM: the game's own tonemap writes display values, as GL's default framebuffer)
    n = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(d.phys, d.surface, &n, nullptr); std::vector<VkPresentModeKHR> modes(n);
    vkGetPhysicalDeviceSurfacePresentModesKHR(d.phys, d.surface, &n, modes.data());
    VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR;
    if (!d.vsync) {
        bool mb = false, im = false; for (auto m : modes) { mb |= m == VK_PRESENT_MODE_MAILBOX_KHR; im |= m == VK_PRESENT_MODE_IMMEDIATE_KHR; }
        pm = mb ? VK_PRESENT_MODE_MAILBOX_KHR : im ? VK_PRESENT_MODE_IMMEDIATE_KHR : VK_PRESENT_MODE_FIFO_KHR;
    }
    VkExtent2D ext = caps.currentExtent;
    if (ext.width == 0xFFFFFFFFu) { ext.width = (uint32_t)std::max(1, w); ext.height = (uint32_t)std::max(1, h); }
    ext.width = std::min(std::max(ext.width, caps.minImageExtent.width), caps.maxImageExtent.width);
    ext.height = std::min(std::max(ext.height, caps.minImageExtent.height), caps.maxImageExtent.height);
    if (!ext.width || !ext.height) return false;   // (minimised)
    uint32_t count = std::max(caps.minImageCount + 1, 3u); if (caps.maxImageCount && count > caps.maxImageCount) count = caps.maxImageCount;
    VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    ci.surface = d.surface; ci.minImageCount = count; ci.imageFormat = f.format; ci.imageColorSpace = f.colorSpace; ci.imageExtent = ext;
    ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.preTransform = (caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) ? VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR : caps.currentTransform;
    ci.compositeAlpha = (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : (VkCompositeAlphaFlagBitsKHR)(caps.supportedCompositeAlpha & -caps.supportedCompositeAlpha);
    ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = d.swapchain;
    VkSwapchainKHR sc = VK_NULL_HANDLE;
    if (vkCreateSwapchainKHR(d.device, &ci, nullptr, &sc) != VK_SUCCESS) { fprintf(stderr, "vk: could not make the swapchain\n"); return false; }
    if (d.swapchain) vkDestroySwapchainKHR(d.device, d.swapchain, nullptr);
    for (auto s : d.swapDone) vkDestroySemaphore(d.device, s, nullptr);
    d.swapchain = sc; d.swapFormat = f.format; d.swapExtent = ext;
    n = 0; vkGetSwapchainImagesKHR(d.device, sc, &n, nullptr); d.swapImages.resize(n); vkGetSwapchainImagesKHR(d.device, sc, &n, d.swapImages.data());
    d.swapDone.assign(n, VK_NULL_HANDLE);
    VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    for (auto& s : d.swapDone) vkCreateSemaphore(d.device, &si, nullptr, &s);
    d.wantRecreate = false; return true;
}

// the instance (with the validation layer when FCF_VK_VALIDATE=1), a Vulkan 1.3 device that can present to the window
// (a discrete GPU first; FCF_VK_DEVICE=<part of its name> picks one), its queue, and the swapchain
static SDL_Window* openWin = nullptr;   // (5.3.0 for the surface made again on Android)
static bool open(SDL_Window* win) {
    openWin = win;
    if (!vkl::loadGlobal()) return false;
    unsigned ne = 0; if (!SDL_Vulkan_GetInstanceExtensions(win, &ne, nullptr)) { fprintf(stderr, "vk: %s\n", SDL_GetError()); return false; }
    std::vector<const char*> exts(ne); SDL_Vulkan_GetInstanceExtensions(win, &ne, exts.data());
    const char* val = getenv("FCF_VK_VALIDATE"); bool validate = val && *val && *val != '0';
    std::vector<const char*> layers;
    if (validate) {
        uint32_t nl = 0; vkEnumerateInstanceLayerProperties(&nl, nullptr); std::vector<VkLayerProperties> lp(nl); vkEnumerateInstanceLayerProperties(&nl, lp.data());
        bool have = false; for (auto& l : lp) have |= !strcmp(l.layerName, "VK_LAYER_KHRONOS_validation");
        if (have) { layers.push_back("VK_LAYER_KHRONOS_validation"); exts.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME); } else { fprintf(stderr, "vk: no validation layer installed\n"); validate = false; }
    }
    VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; app.pApplicationName = "Fog City Fury"; app.pEngineName = "A12"; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = (uint32_t)exts.size(); ici.ppEnabledExtensionNames = exts.data(); ici.enabledLayerCount = (uint32_t)layers.size(); ici.ppEnabledLayerNames = layers.data();
    if (vkCreateInstance(&ici, nullptr, &d.instance) != VK_SUCCESS) { fprintf(stderr, "vk: no Vulkan 1.3 instance\n"); return false; }
    if (!vkl::loadInstance(d.instance)) return false;
    if (validate) {
        auto mk = vkCreateDebugUtilsMessengerEXT;
        VkDebugUtilsMessengerCreateInfoEXT mi = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        mi.pfnUserCallback = debugCB; if (mk) mk(d.instance, &mi, nullptr, &d.messenger);
    }
    if (!SDL_Vulkan_CreateSurface(win, d.instance, &d.surface)) { fprintf(stderr, "vk: no surface: %s\n", SDL_GetError()); return false; }
    uint32_t nd = 0; vkEnumeratePhysicalDevices(d.instance, &nd, nullptr); std::vector<VkPhysicalDevice> devs(nd); vkEnumeratePhysicalDevices(d.instance, &nd, devs.data());
    const char* want = getenv("FCF_VK_DEVICE"); int best = -1;
    for (auto p : devs) {
        VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(p, &pr);
        if (pr.apiVersion < VK_API_VERSION_1_3 || !hasExt(p, VK_KHR_SWAPCHAIN_EXTENSION_NAME) || !hasExt(p, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME)) continue;
        uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(p, &nq, nullptr); std::vector<VkQueueFamilyProperties> q(nq); vkGetPhysicalDeviceQueueFamilyProperties(p, &nq, q.data());
        int fam = -1;
        for (uint32_t i = 0; i < nq && fam < 0; i++) { VkBool32 pres = VK_FALSE; vkGetPhysicalDeviceSurfaceSupportKHR(p, i, d.surface, &pres); if (pres && (q[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && (q[i].queueFlags & VK_QUEUE_COMPUTE_BIT)) fam = (int)i; }
        if (fam < 0) continue;
        int score = pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 4 : pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 3 : pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? 1 : 2;
        if (want && *want && strstr(pr.deviceName, want)) score += 100;
        if (score > best) { best = score; d.phys = p; d.family = (uint32_t)fam; d.props = pr; }
    }
    if (!d.phys) { fprintf(stderr, "vk: no Vulkan 1.3 device with push descriptors that can show this window\n"); return false; }
    vkGetPhysicalDeviceFeatures(d.phys, &d.feats);
    VkPhysicalDeviceVulkan13Features s13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
    VkPhysicalDeviceFeatures2 s2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; s2.pNext = &s13; vkGetPhysicalDeviceFeatures2(d.phys, &s2);
    if (!s13.dynamicRendering || !s13.synchronization2) { fprintf(stderr, "vk: %s lacks dynamic rendering or synchronization2\n", d.props.deviceName); return false; }
    VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = VK_TRUE; f13.synchronization2 = VK_TRUE;
    VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13;
    d.tess = d.feats.tessellationShader; d.aniso = d.feats.samplerAnisotropy;
    f2.features.tessellationShader = d.feats.tessellationShader; f2.features.samplerAnisotropy = d.feats.samplerAnisotropy;
    f2.features.shaderStorageImageWriteWithoutFormat = d.feats.shaderStorageImageWriteWithoutFormat;
    f2.features.fragmentStoresAndAtomics = d.feats.fragmentStoresAndAtomics;
    const float prio = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = d.family; qi.queueCount = 1; qi.pQueuePriorities = &prio;
    std::vector<const char*> dx = { VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME };
    // 5.1 the ray tracer (rt_vk.h) runs on this device: its extensions and features turned on where the GPU has them all
    VkPhysicalDeviceRayQueryFeaturesKHR rq = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq };
    VkPhysicalDeviceVulkan12Features v12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &asf };
    const char* rtx[] = { VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME, VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME };
    bool rtExt = true; for (const char* e : rtx) rtExt = rtExt && hasExt(d.phys, e);
    const char* noRt = getenv("FCF_NO_RT");
    if (noRt) d.rtWhy = "TURNED OFF BY FCF_NO_RT";
    else if (!rtExt) d.rtWhy = "THIS GPU HAS NO VULKAN RAY QUERIES";
    else {
        VkPhysicalDeviceFeatures2 q2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v12 }; vkGetPhysicalDeviceFeatures2(d.phys, &q2);
        if (!rq.rayQuery || !asf.accelerationStructure || !v12.bufferDeviceAddress) d.rtWhy = "THIS GPU HAS NO VULKAN RAY QUERIES";
        else {   // (only what rt_vk.h needs on: the rest of what was read back cleared)
            rq = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR }; rq.rayQuery = VK_TRUE;
            asf = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq }; asf.accelerationStructure = VK_TRUE;
            v12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &asf }; v12.bufferDeviceAddress = VK_TRUE;
            f13.pNext = &v12; for (const char* e : rtx) dx.push_back(e); d.rt = true; d.rtWhy = "";
        }
    }
    VkDeviceQueueCreateInfo qis[2] = { qi, qi }; uint32_t nqi = 1;
    if (d.rt) {   // 5.2.0 the compute queue for the ray tracing
        const char* a = getenv("FCF_VK_ASYNC");
        uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(d.phys, &nq, nullptr); std::vector<VkQueueFamilyProperties> q(nq); vkGetPhysicalDeviceQueueFamilyProperties(d.phys, &nq, q.data());
        int cf = -1; for (uint32_t i = 0; i < nq && cf < 0; i++) if (i != d.family && (q[i].queueFlags & VK_QUEUE_COMPUTE_BIT) && !(q[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && q[i].timestampValidBits > 0) cf = (int)i;
        if (a && !strcmp(a, "0")) d.asyncWhy = "OFF (FCF_VK_ASYNC=0)";
        else if (a && !strcmp(a, "force")) { d.async = 2; d.cfamily = d.family; d.asyncWhy = "ONE QUEUE (FCF_VK_ASYNC=force)"; }
        else if (cf < 0) d.asyncWhy = "NO COMPUTE QUEUE OF ITS OWN";
        else { d.async = 1; d.cfamily = (uint32_t)cf; qis[1].queueFamilyIndex = d.cfamily; nqi = 2; d.asyncWhy = "ASYNC COMPUTE"; }
        fprintf(stderr, "vk: ray tracing queue: %s (graphics family %u, compute family %u of %u)\n", d.asyncWhy, d.family, d.cfamily, nq);
    }
    VkDeviceCreateInfo dci = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; dci.pNext = &f2; dci.queueCreateInfoCount = nqi; dci.pQueueCreateInfos = qis; dci.enabledExtensionCount = (uint32_t)dx.size(); dci.ppEnabledExtensionNames = dx.data();
    VkResult dr = vkCreateDevice(d.phys, &dci, nullptr, &d.device);
    if (dr != VK_SUCCESS && d.rt) {   // (a driver that lists them and still refuses them: the device without, and the shadow map)
        fprintf(stderr, "vk: the device with ray queries was refused (%d): made without\n", (int)dr); f13.pNext = nullptr; dx.resize(2); d.rt = false; d.rtWhy = "THE DEVICE REFUSED RAY QUERIES";
        dci.enabledExtensionCount = 2; dci.ppEnabledExtensionNames = dx.data(); d.async = 0; dci.queueCreateInfoCount = 1; dr = vkCreateDevice(d.phys, &dci, nullptr, &d.device);
    }
    if (dr != VK_SUCCESS) { fprintf(stderr, "vk: could not make the device on %s\n", d.props.deviceName); return false; }
    if (!vkl::loadDevice(d.device)) return false;
    if (d.rt && !vkl::loadDeviceRT(d.device)) { d.rt = false; d.rtWhy = "THE DRIVER LACKS A RAY-TRACING FUNCTION"; }   // (the extensions stay on, unused)
    vkGetDeviceQueue(d.device, d.family, 0, &d.queue);
    if (!d.rt) d.async = 0;
    d.cqueue = d.async == 1 ? VK_NULL_HANDLE : d.queue; if (d.async == 1) vkGetDeviceQueue(d.device, d.cfamily, 0, &d.cqueue);
    d.pushDescriptors = vkCmdPushDescriptorSetKHR;
    int w = 0, h = 0; SDL_Vulkan_GetDrawableSize(win, &w, &h);
    return makeSwapchain(w, h);
}
// the next swapchain image to draw into: its index, or -1 (out of date: made again; this frame is not shown)
static int acquire(VkSemaphore sem) {
    if (!d.swapchain || !d.surface) return -1;
    uint32_t i = 0; VkResult r = vkAcquireNextImageKHR(d.device, d.swapchain, UINT64_MAX, sem, VK_NULL_HANDLE, &i);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) { d.wantRecreate = true; return -1; }
#ifdef __ANDROID__
    if (r == VK_ERROR_SURFACE_LOST_KHR) { d.wantRecreate = true; return -1; }
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return -1;   // (5.3.0 a phone held the other way than its screen: SUBOPTIMAL every frame, and the compositor turns it; made again only when out of date)
#else
    if (r == VK_SUBOPTIMAL_KHR) d.wantRecreate = true; else if (r != VK_SUCCESS) return -1;
#endif
    return (int)i;
}
// 5.3.0 Android: going to the background takes the window's surface away, and the swapchain with it. Coming back,
// they are made again. Until then nothing is shown (acquire gives -1)
static void loseSurface() {
    if (!d.surface) return; if (d.device) vkDeviceWaitIdle(d.device);
    if (d.swapchain) { vkDestroySwapchainKHR(d.device, d.swapchain, nullptr); d.swapchain = VK_NULL_HANDLE; }
    for (auto s : d.swapDone) vkDestroySemaphore(d.device, s, nullptr); d.swapDone.clear(); d.swapImages.clear();
    vkDestroySurfaceKHR(d.instance, d.surface, nullptr); d.surface = VK_NULL_HANDLE;
}
static void regainSurface() {
    if (d.surface || !openWin || !d.device) return;
    if (!SDL_Vulkan_CreateSurface(openWin, d.instance, &d.surface)) { d.surface = VK_NULL_HANDLE; return; }
    VkBool32 ok = VK_FALSE; vkGetPhysicalDeviceSurfaceSupportKHR(d.phys, d.family, d.surface, &ok);
    int w = 0, h = 0; SDL_Vulkan_GetDrawableSize(openWin, &w, &h); makeSwapchain(w, h);
}
static void present(int image) {
    VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; uint32_t idx = (uint32_t)image;
    pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &d.swapDone[image]; pi.swapchainCount = 1; pi.pSwapchains = &d.swapchain; pi.pImageIndices = &idx;
    VkResult r = vkQueuePresentKHR(d.queue, &pi);
#ifdef __ANDROID__
    if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_ERROR_SURFACE_LOST_KHR) d.wantRecreate = true;   // (5.3.0 not SUBOPTIMAL: see acquire)
#else
    if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) d.wantRecreate = true;
#endif
}
static void close() {
    if (d.device) vkDeviceWaitIdle(d.device);
    if (d.messenger) { auto k = vkDestroyDebugUtilsMessengerEXT; if (k) k(d.instance, d.messenger, nullptr); d.messenger = VK_NULL_HANDLE; }
    if (validationMessages) fprintf(stderr, "vk: %d validation messages\n", validationMessages);
}
}   // namespace vkp
