// vk_loader.h - 5.1 the Vulkan renderer's entry points, loaded at run time (a small volk): no vulkan-1 / libvulkan link,
// so one path builds on Linux and with MinGW (which has no vulkan-1 import library). SDL opens the loader
// (SDL_Vulkan_LoadLibrary: libvulkan.so.1 / vulkan-1.dll), the same one it makes the window's surface with; every
// function below is a static pointer of the API's own name, so gfx_vk.h and platform_vk.h call them as before.
// To use another function: add it to the list for its level (global: before an instance; instance; device). The _OPT
// lists may be missing (checked where used); the others are required.
#pragma once
#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif
#include <vulkan/vulkan.h>
#ifdef __ANDROID__
#include "SDL_vulkan.h"   // (5.3.1 the Android build has SDL's headers in its own include folder, as platform.h)
#else
#include <SDL2/SDL_vulkan.h>
#endif
#include <cstdio>

#define FCF_VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceExtensionProperties)
#define FCF_VK_GLOBAL_OPT(X) X(vkEnumerateInstanceVersion)
#define FCF_VK_INSTANCE(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceProperties2) \
    X(vkGetPhysicalDeviceFeatures) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkGetPhysicalDeviceFormatProperties) X(vkEnumerateDeviceExtensionProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) \
    X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
    X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define FCF_VK_INSTANCE_OPT(X) X(vkCreateDebugUtilsMessengerEXT) X(vkDestroyDebugUtilsMessengerEXT)   // (only with FCF_VK_VALIDATE)
#define FCF_VK_DEVICE(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkQueueWaitIdle) X(vkQueueSubmit2) \
    X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkResetCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) \
    X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
    X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) \
    X(vkMapMemory) X(vkUnmapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
    X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) \
    X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) \
    X(vkCreatePipelineCache) X(vkDestroyPipelineCache) X(vkCreateGraphicsPipelines) X(vkCreateComputePipelines) X(vkDestroyPipeline) \
    X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) \
    X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdDispatch) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdSetCullMode) X(vkCmdSetDepthBias) \
    X(vkCmdSetDepthBiasEnable) X(vkCmdSetDepthTestEnable) X(vkCmdSetDepthWriteEnable) X(vkCmdClearAttachments) X(vkCmdClearColorImage) \
    X(vkCmdClearDepthStencilImage) X(vkCmdCopyBuffer) X(vkCmdCopyBufferToImage) X(vkCmdCopyImage) X(vkCmdCopyImageToBuffer) \
    X(vkCmdBlitImage) X(vkCmdResolveImage) \
    X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) \
    X(vkCmdPushDescriptorSetKHR) \
    X(vkCmdPipelineBarrier) X(vkGetBufferDeviceAddress) X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkGetQueryPoolResults) \
    X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) \
    X(vkUpdateDescriptorSets) X(vkCmdBindDescriptorSets) X(vkCmdPushConstants)   // (5.1 the last two lines: the ray tracer's, rt_vk.h; core 1.3)
// 5.1 the ray tracer's extensions (VK_KHR_acceleration_structure; platform_vk.h turns them on where the GPU has them, vkp::d.rt):
// loaded only then, by loadDeviceRT
#define FCF_VK_DEVICE_RT(X) X(vkCreateAccelerationStructureKHR) X(vkDestroyAccelerationStructureKHR) X(vkGetAccelerationStructureBuildSizesKHR) \
    X(vkCmdBuildAccelerationStructuresKHR) X(vkGetAccelerationStructureDeviceAddressKHR)

#define X(n) static PFN_##n n = nullptr;
X(vkGetInstanceProcAddr) FCF_VK_GLOBAL(X) FCF_VK_GLOBAL_OPT(X) FCF_VK_INSTANCE(X) FCF_VK_INSTANCE_OPT(X) FCF_VK_DEVICE(X) FCF_VK_DEVICE_RT(X)
#undef X

namespace vkl {
// the loader, through SDL (after SDL_Init(VIDEO), before the SDL_WINDOW_VULKAN window), and the global functions
static bool loadGlobal() {
    if (vkGetInstanceProcAddr) return true;
    if (SDL_Vulkan_LoadLibrary(nullptr) != 0) { fprintf(stderr, "vk: no Vulkan loader (%s)\n", SDL_GetError()); return false; }   // (SDL_VULKAN_LIBRARY names another)
    vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)SDL_Vulkan_GetVkGetInstanceProcAddr();
    if (!vkGetInstanceProcAddr) { fprintf(stderr, "vk: the Vulkan loader has no vkGetInstanceProcAddr\n"); return false; }
    bool ok = true;
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr(VK_NULL_HANDLE, #n); if (!n) { fprintf(stderr, "vk: the loader lacks %s\n", #n); ok = false; }
    FCF_VK_GLOBAL(X)
#undef X
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr(VK_NULL_HANDLE, #n);
    FCF_VK_GLOBAL_OPT(X)
#undef X
    return ok;
}
static bool loadInstance(VkInstance inst) {
    bool ok = true;
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr(inst, #n); if (!n) { fprintf(stderr, "vk: the instance lacks %s\n", #n); ok = false; }
    FCF_VK_INSTANCE(X)
#undef X
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr(inst, #n);
    FCF_VK_INSTANCE_OPT(X)
#undef X
    return ok;
}
// straight from the device (no loader trampoline): core 1.3 and the enabled extensions'
static bool loadDevice(VkDevice dev) {
    bool ok = true;
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) { fprintf(stderr, "vk: the device lacks %s\n", #n); ok = false; }
    FCF_VK_DEVICE(X)
#undef X
    return ok;
}
static bool loadDeviceRT(VkDevice dev) {   // (5.1 after a device made with the ray tracer's extensions)
    bool ok = true;
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) { fprintf(stderr, "vk: the device lacks %s\n", #n); ok = false; }
    FCF_VK_DEVICE_RT(X)
#undef X
    return ok;
}
}   // namespace vkl
