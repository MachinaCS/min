#include "min_renderer_vulkan.h"
#include "min_platform_win32.h"
#include <vulkan/vulkan_win32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ─── helpers ─────────────────────────────────────────────────────────────── */

static void vk_check(VkResult r, const char *msg) {
    if (r != VK_SUCCESS) {
        fprintf(stderr, "[Vulkan] %s (code %d)\n", msg, r);
        exit(1);
    }
}

static VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT type,
    const VkDebugUtilsMessengerCallbackDataEXT *data,
    void *user)
{
    if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        fprintf(stderr, "[Vulkan validation] %s\n", data->pMessage);
    return VK_FALSE;
}

/* ─── instance ────────────────────────────────────────────────────────────── */

static void create_instance(min_renderer_t *r) {
    VkApplicationInfo app = {0};
    app.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName   = "min";
    app.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app.pEngineName        = "min_renderer";
    app.engineVersion      = VK_MAKE_VERSION(1, 0, 0);
    app.apiVersion         = VK_API_VERSION_1_2;

    const char *extensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
    };

    const char *layers[] = {
        "VK_LAYER_KHRONOS_validation",
    };

    VkInstanceCreateInfo ci = {0};
    ci.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ci.pApplicationInfo        = &app;
    ci.enabledExtensionCount   = 3;
    ci.ppEnabledExtensionNames = extensions;
    ci.enabledLayerCount       = 1;
    ci.ppEnabledLayerNames     = layers;

    vk_check(vkCreateInstance(&ci, NULL, &r->instance), "vkCreateInstance");
}

/* ─── debug messenger ─────────────────────────────────────────────────────── */

static void create_debug_messenger(min_renderer_t *r) {
    VkDebugUtilsMessengerCreateInfoEXT ci = {0};
    ci.sType           = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    ci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                         VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    ci.messageType     = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                         VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                         VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    ci.pfnUserCallback = debug_callback;

    PFN_vkCreateDebugUtilsMessengerEXT fn =
        (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
            r->instance, "vkCreateDebugUtilsMessengerEXT");

    if (fn)
        fn(r->instance, &ci, NULL, &r->debug_messenger);
}

/* ─── surface ─────────────────────────────────────────────────────────────── */

static void create_surface(min_renderer_t *r, min_window_t *window) {
    VkWin32SurfaceCreateInfoKHR ci = {0};
    ci.sType     = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    ci.hwnd      = window->hwnd;
    ci.hinstance = GetModuleHandle(NULL);

    vk_check(vkCreateWin32SurfaceKHR(r->instance, &ci, NULL, &r->surface),
             "vkCreateWin32SurfaceKHR");
}

/* ─── physical device ─────────────────────────────────────────────────────── */

static void pick_physical_device(min_renderer_t *r) {
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(r->instance, &count, NULL);
    if (count == 0) { fprintf(stderr, "No Vulkan GPU\n"); exit(1); }

    VkPhysicalDevice *devices = malloc(count * sizeof(VkPhysicalDevice));
    vkEnumeratePhysicalDevices(r->instance, &count, devices);

    /* Wybierz pierwszy dedykowany GPU, lub pierwszy dostępny */
    r->physical_device = devices[0];
    for (uint32_t i = 0; i < count; i++) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i], &props);
        if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            r->physical_device = devices[i];
            break;
        }
    }

    free(devices);
}

/* ─── queue families ──────────────────────────────────────────────────────── */

static void find_queue_families(min_renderer_t *r) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(r->physical_device, &count, NULL);
    VkQueueFamilyProperties *props = malloc(count * sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(r->physical_device, &count, props);

    r->graphics_family = UINT32_MAX;
    r->present_family  = UINT32_MAX;

    for (uint32_t i = 0; i < count; i++) {
        if (props[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
            r->graphics_family = i;

        VkBool32 present = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(r->physical_device, i, r->surface, &present);
        if (present)
            r->present_family = i;

        if (r->graphics_family != UINT32_MAX && r->present_family != UINT32_MAX)
            break;
    }

    free(props);

    if (r->graphics_family == UINT32_MAX || r->present_family == UINT32_MAX) {
        fprintf(stderr, "No suitable queue families\n");
        exit(1);
    }
}

/* ─── logical device ──────────────────────────────────────────────────────── */

static void create_device(min_renderer_t *r) {
    float priority = 1.0f;

    VkDeviceQueueCreateInfo queue_ci[2];
    memset(queue_ci, 0, sizeof(queue_ci));
    uint32_t queue_count = 1;

    queue_ci[0].sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_ci[0].queueFamilyIndex = r->graphics_family;
    queue_ci[0].queueCount       = 1;
    queue_ci[0].pQueuePriorities = &priority;

    if (r->present_family != r->graphics_family) {
        queue_ci[1].sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_ci[1].queueFamilyIndex = r->present_family;
        queue_ci[1].queueCount       = 1;
        queue_ci[1].pQueuePriorities = &priority;
        queue_count = 2;
    }

    const char *extensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

    VkDeviceCreateInfo ci = {0};
    ci.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    ci.queueCreateInfoCount    = queue_count;
    ci.pQueueCreateInfos       = queue_ci;
    ci.enabledExtensionCount   = 1;
    ci.ppEnabledExtensionNames = extensions;

    vk_check(vkCreateDevice(r->physical_device, &ci, NULL, &r->device),
             "vkCreateDevice");

    vkGetDeviceQueue(r->device, r->graphics_family, 0, &r->graphics_queue);
    vkGetDeviceQueue(r->device, r->present_family,  0, &r->present_queue);
}

/* ─── swapchain ───────────────────────────────────────────────────────────── */

static void create_swapchain(min_renderer_t *r, min_window_t *window) {
    VkSurfaceCapabilitiesKHR caps;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(r->physical_device, r->surface, &caps);

    /* Format */
    uint32_t fmt_count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(r->physical_device, r->surface, &fmt_count, NULL);
    VkSurfaceFormatKHR *formats = malloc(fmt_count * sizeof(VkSurfaceFormatKHR));
    vkGetPhysicalDeviceSurfaceFormatsKHR(r->physical_device, r->surface, &fmt_count, formats);

    VkSurfaceFormatKHR chosen_fmt = formats[0];
    for (uint32_t i = 0; i < fmt_count; i++) {
        if (formats[i].format == VK_FORMAT_B8G8R8A8_SRGB &&
            formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosen_fmt = formats[i];
            break;
        }
    }
    free(formats);

    /* Present mode */
    uint32_t pm_count = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(r->physical_device, r->surface, &pm_count, NULL);
    VkPresentModeKHR *modes = malloc(pm_count * sizeof(VkPresentModeKHR));
    vkGetPhysicalDeviceSurfacePresentModesKHR(r->physical_device, r->surface, &pm_count, modes);

    VkPresentModeKHR chosen_mode = VK_PRESENT_MODE_FIFO_KHR; /* vsync zawsze dostępny */
    for (uint32_t i = 0; i < pm_count; i++) {
        if (modes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            chosen_mode = modes[i]; /* triple buffering */
            break;
        }
    }
    free(modes);

    /* Extent */
    VkExtent2D extent = { window->width, window->height };
    if (caps.currentExtent.width != UINT32_MAX)
        extent = caps.currentExtent;

    r->swapchain_format = chosen_fmt.format;
    r->swapchain_extent = extent;

    uint32_t image_count = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && image_count > caps.maxImageCount)
        image_count = caps.maxImageCount;

    VkSwapchainCreateInfoKHR ci = {0};
    ci.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    ci.surface          = r->surface;
    ci.minImageCount    = image_count;
    ci.imageFormat      = chosen_fmt.format;
    ci.imageColorSpace  = chosen_fmt.colorSpace;
    ci.imageExtent      = extent;
    ci.imageArrayLayers = 1;
    ci.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    ci.preTransform     = caps.currentTransform;
    ci.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    ci.presentMode      = chosen_mode;
    ci.clipped          = VK_TRUE;

    uint32_t families[] = { r->graphics_family, r->present_family };
    if (r->graphics_family != r->present_family) {
        ci.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
        ci.queueFamilyIndexCount = 2;
        ci.pQueueFamilyIndices   = families;
    } else {
        ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    vk_check(vkCreateSwapchainKHR(r->device, &ci, NULL, &r->swapchain),
             "vkCreateSwapchainKHR");

    /* Images */
    vkGetSwapchainImagesKHR(r->device, r->swapchain, &r->image_count, NULL);
    r->images = malloc(r->image_count * sizeof(VkImage));
    vkGetSwapchainImagesKHR(r->device, r->swapchain, &r->image_count, r->images);
}

/* ─── image views ─────────────────────────────────────────────────────────── */

static void create_image_views(min_renderer_t *r) {
    r->image_views = malloc(r->image_count * sizeof(VkImageView));

    for (uint32_t i = 0; i < r->image_count; i++) {
        VkImageViewCreateInfo ci = {0};
        ci.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        ci.image                           = r->images[i];
        ci.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
        ci.format                          = r->swapchain_format;
        ci.components.r                    = VK_COMPONENT_SWIZZLE_IDENTITY;
        ci.components.g                    = VK_COMPONENT_SWIZZLE_IDENTITY;
        ci.components.b                    = VK_COMPONENT_SWIZZLE_IDENTITY;
        ci.components.a                    = VK_COMPONENT_SWIZZLE_IDENTITY;
        ci.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        ci.subresourceRange.baseMipLevel   = 0;
        ci.subresourceRange.levelCount     = 1;
        ci.subresourceRange.baseArrayLayer = 0;
        ci.subresourceRange.layerCount     = 1;

        vk_check(vkCreateImageView(r->device, &ci, NULL, &r->image_views[i]),
                 "vkCreateImageView");
    }
}

/* ─── render pass ─────────────────────────────────────────────────────────── */

static void create_render_pass(min_renderer_t *r) {
    VkAttachmentDescription color = {0};
    color.format         = r->swapchain_format;
    color.samples        = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
    color.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference ref = {0};
    ref.attachment = 0;
    ref.layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass = {0};
    subpass.pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments    = &ref;

    VkSubpassDependency dep = {0};
    dep.srcSubpass    = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass    = 0;
    dep.srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.srcAccessMask = 0;
    dep.dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo ci = {0};
    ci.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    ci.attachmentCount = 1;
    ci.pAttachments    = &color;
    ci.subpassCount    = 1;
    ci.pSubpasses      = &subpass;
    ci.dependencyCount = 1;
    ci.pDependencies   = &dep;

    vk_check(vkCreateRenderPass(r->device, &ci, NULL, &r->render_pass),
             "vkCreateRenderPass");
}

/* ─── framebuffers ────────────────────────────────────────────────────────── */

static void create_framebuffers(min_renderer_t *r) {
    r->framebuffers = malloc(r->image_count * sizeof(VkFramebuffer));

    for (uint32_t i = 0; i < r->image_count; i++) {
        VkFramebufferCreateInfo ci = {0};
        ci.sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        ci.renderPass      = r->render_pass;
        ci.attachmentCount = 1;
        ci.pAttachments    = &r->image_views[i];
        ci.width           = r->swapchain_extent.width;
        ci.height          = r->swapchain_extent.height;
        ci.layers          = 1;

        vk_check(vkCreateFramebuffer(r->device, &ci, NULL, &r->framebuffers[i]),
                 "vkCreateFramebuffer");
    }
}

/* ─── command pool + buffers ──────────────────────────────────────────────── */

static void create_command_pool(min_renderer_t *r) {
    VkCommandPoolCreateInfo ci = {0};
    ci.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    ci.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    ci.queueFamilyIndex = r->graphics_family;

    vk_check(vkCreateCommandPool(r->device, &ci, NULL, &r->command_pool),
             "vkCreateCommandPool");

    VkCommandBufferAllocateInfo ai = {0};
    ai.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.commandPool        = r->command_pool;
    ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = MIN_RENDERER_MAX_FRAMES_IN_FLIGHT;

    vk_check(vkAllocateCommandBuffers(r->device, &ai, r->command_buffers),
             "vkAllocateCommandBuffers");
}

/* ─── sync objects ────────────────────────────────────────────────────────── */

static void create_sync(min_renderer_t *r) {
    VkSemaphoreCreateInfo si = {0};
    si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fi = {0};
    fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (int i = 0; i < MIN_RENDERER_MAX_FRAMES_IN_FLIGHT; i++) {
        vk_check(vkCreateSemaphore(r->device, &si, NULL, &r->image_available[i]), "semaphore");
        vk_check(vkCreateSemaphore(r->device, &si, NULL, &r->render_finished[i]), "semaphore");
        vk_check(vkCreateFence(r->device, &fi, NULL, &r->in_flight[i]), "fence");
    }
}

/* ─── public API ──────────────────────────────────────────────────────────── */

min_renderer_t min_create_renderer(min_window_t *window) {
    min_renderer_t r;
    memset(&r, 0, sizeof(r));

    create_instance(&r);
    create_debug_messenger(&r);
    create_surface(&r, window);
    pick_physical_device(&r);
    find_queue_families(&r);
    create_device(&r);
    create_swapchain(&r, window);
    create_image_views(&r);
    create_render_pass(&r);
    create_framebuffers(&r);
    create_command_pool(&r);
    create_sync(&r);

    return r;
}

void min_renderer_begin_frame(min_renderer_t *r) {
    vkWaitForFences(r->device, 1, &r->in_flight[r->current_frame],
                    VK_TRUE, UINT64_MAX);

    /* Acquire PRZED reset fence */
    VkResult result = vkAcquireNextImageKHR(
        r->device, r->swapchain, UINT64_MAX,
        r->image_available[r->current_frame],
        VK_NULL_HANDLE, &r->current_image);

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        r->needs_rebuild = true;
        return;  /* fence NIE jest resetowany — zostaje w stanie signaled */
    }
    vk_check(result, "vkAcquireNextImageKHR");

    /* Reset dopiero po udanym acquire */
    vkResetFences(r->device, 1, &r->in_flight[r->current_frame]);

    VkCommandBuffer cmd = r->command_buffers[r->current_frame];
    vkResetCommandBuffer(cmd, 0);

    VkCommandBufferBeginInfo bi = {0};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(cmd, &bi);
}

void min_renderer_clear(min_renderer_t *r, float red, float green, float blue, float alpha) {
    if (r->needs_rebuild) return;

    VkCommandBuffer cmd = r->command_buffers[r->current_frame];

    VkClearValue clear = {{{ red, green, blue, alpha }}};

    VkRenderPassBeginInfo rp = {0};
    rp.sType                    = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rp.renderPass               = r->render_pass;
    rp.framebuffer              = r->framebuffers[r->current_image];
    rp.renderArea.offset.x      = 0;
    rp.renderArea.offset.y      = 0;
    rp.renderArea.extent        = r->swapchain_extent;
    rp.clearValueCount          = 1;
    rp.pClearValues             = &clear;

    vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdEndRenderPass(cmd);
}

void min_renderer_end_frame(min_renderer_t *r) {
    if (r->needs_rebuild) return;  /* ← guard — nie rób present */

    VkCommandBuffer cmd = r->command_buffers[r->current_frame];
    vkEndCommandBuffer(cmd);

    VkPipelineStageFlags wait_stages[] = {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };

    VkSubmitInfo si = {0};
    si.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount   = 1;
    si.pWaitSemaphores      = &r->image_available[r->current_frame];
    si.pWaitDstStageMask    = wait_stages;
    si.commandBufferCount   = 1;
    si.pCommandBuffers      = &cmd;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores    = &r->render_finished[r->current_frame];

    vk_check(vkQueueSubmit(r->graphics_queue, 1, &si,
                            r->in_flight[r->current_frame]),
             "vkQueueSubmit");

    VkPresentInfoKHR pi = {0};
    pi.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores    = &r->render_finished[r->current_frame];
    pi.swapchainCount     = 1;
    pi.pSwapchains        = &r->swapchain;
    pi.pImageIndices      = &r->current_image;

    VkResult result = vkQueuePresentKHR(r->present_queue, &pi);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        r->needs_rebuild = true;
    } else {
        vk_check(result, "vkQueuePresentKHR");
    }

    r->current_frame = (r->current_frame + 1) % MIN_RENDERER_MAX_FRAMES_IN_FLIGHT;
}

void min_destroy_renderer(min_renderer_t *r) {
    vkDeviceWaitIdle(r->device);

    for (int i = 0; i < MIN_RENDERER_MAX_FRAMES_IN_FLIGHT; i++) {
        vkDestroySemaphore(r->device, r->image_available[i], NULL);
        vkDestroySemaphore(r->device, r->render_finished[i], NULL);
        vkDestroyFence(r->device, r->in_flight[i], NULL);
    }

    vkDestroyCommandPool(r->device, r->command_pool, NULL);

    for (uint32_t i = 0; i < r->image_count; i++) {
        vkDestroyFramebuffer(r->device, r->framebuffers[i], NULL);
        vkDestroyImageView(r->device, r->image_views[i], NULL);
    }

    free(r->framebuffers);
    free(r->image_views);
    free(r->images);

    vkDestroyRenderPass(r->device, r->render_pass, NULL);
    vkDestroySwapchainKHR(r->device, r->swapchain, NULL);
    vkDestroySurfaceKHR(r->instance, r->surface, NULL);
    vkDestroyDevice(r->device, NULL);

    if (r->debug_messenger) {
        PFN_vkDestroyDebugUtilsMessengerEXT fn =
            (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
                r->instance, "vkDestroyDebugUtilsMessengerEXT");
        if (fn) fn(r->instance, r->debug_messenger, NULL);
    }

    vkDestroyInstance(r->instance, NULL);
}

static void destroy_swapchain_dependents(min_renderer_t *r) {
    for (uint32_t i = 0; i < r->image_count; i++) {
        vkDestroyFramebuffer(r->device, r->framebuffers[i], NULL);
        vkDestroyImageView(r->device, r->image_views[i], NULL);
    }
    free(r->framebuffers);
    free(r->image_views);
    free(r->images);
    r->framebuffers = NULL;
    r->image_views  = NULL;
    r->images       = NULL;
    vkDestroySwapchainKHR(r->device, r->swapchain, NULL);
}

void min_renderer_handle_resize(min_renderer_t *r, min_window_t *window) {
    vkDeviceWaitIdle(r->device);
    destroy_swapchain_dependents(r);
    create_swapchain(r, window);
    create_image_views(r);
    create_framebuffers(r);
}
