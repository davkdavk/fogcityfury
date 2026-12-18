// 5.3.0 Vulkan on Android: before the game is loaded, the app asks this whether the phone's Vulkan driver can run the
// Vulkan game (libmain_vk.so): a Vulkan 1.3 device that can make a swapchain and push descriptors, as src/platform_vk.h
// needs. Loads libvulkan.so itself (nothing linked), makes an instance, looks at each device, and tears it all down.
#include <jni.h>
#include <dlfcn.h>
#include <string.h>
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

static int hasExt(PFN_vkEnumerateDeviceExtensionProperties en, VkPhysicalDevice p, const char* name) {
    uint32_t n = 0; if (en(p, NULL, &n, NULL) != VK_SUCCESS || n == 0 || n > 1024) return 0;
    VkExtensionProperties e[1024]; if (en(p, NULL, &n, e) != VK_SUCCESS) return 0;
    for (uint32_t i = 0; i < n; i++) if (!strcmp(e[i].extensionName, name)) return 1;
    return 0;
}

JNIEXPORT jboolean JNICALL Java_com_fogcityfury_game_FogCityFuryActivity_vulkanUsable(JNIEnv* env, jclass cls) {
    (void)env; (void)cls;
    void* lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL); if (!lib) return JNI_FALSE;
    PFN_vkGetInstanceProcAddr gip = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr"); if (!gip) { dlclose(lib); return JNI_FALSE; }
    PFN_vkEnumerateInstanceVersion ver = (PFN_vkEnumerateInstanceVersion)gip(NULL, "vkEnumerateInstanceVersion");
    uint32_t iv = VK_API_VERSION_1_0; if (ver) ver(&iv);
    if (iv < VK_API_VERSION_1_3) { dlclose(lib); return JNI_FALSE; }
    PFN_vkCreateInstance ci = (PFN_vkCreateInstance)gip(NULL, "vkCreateInstance"); if (!ci) { dlclose(lib); return JNI_FALSE; }
    VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; app.apiVersion = VK_API_VERSION_1_3; app.pApplicationName = "Fog City Fury probe";
    VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &app;
    VkInstance inst = VK_NULL_HANDLE; if (ci(&ici, NULL, &inst) != VK_SUCCESS) { dlclose(lib); return JNI_FALSE; }
    PFN_vkEnumeratePhysicalDevices ep = (PFN_vkEnumeratePhysicalDevices)gip(inst, "vkEnumeratePhysicalDevices");
    PFN_vkGetPhysicalDeviceProperties gp = (PFN_vkGetPhysicalDeviceProperties)gip(inst, "vkGetPhysicalDeviceProperties");
    PFN_vkEnumerateDeviceExtensionProperties en = (PFN_vkEnumerateDeviceExtensionProperties)gip(inst, "vkEnumerateDeviceExtensionProperties");
    PFN_vkDestroyInstance di = (PFN_vkDestroyInstance)gip(inst, "vkDestroyInstance");
    jboolean ok = JNI_FALSE;
    if (ep && gp && en) {
        uint32_t n = 0; ep(inst, &n, NULL); if (n > 8) n = 8; VkPhysicalDevice d[8]; ep(inst, &n, d);
        for (uint32_t i = 0; i < n && !ok; i++) { VkPhysicalDeviceProperties pr; gp(d[i], &pr);
            if (pr.apiVersion >= VK_API_VERSION_1_3 && hasExt(en, d[i], VK_KHR_SWAPCHAIN_EXTENSION_NAME) && hasExt(en, d[i], VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME)) ok = JNI_TRUE; }
    }
    if (di) di(inst, NULL);
    dlclose(lib); return ok;
}
