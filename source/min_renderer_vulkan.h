#ifndef _MIN_RENDERER_VULKAN_H
#define _MIN_RENDERER_VULKAN_H

#include "min_platform_win32.h"
#include <vulkan/vulkan.h>
#include <stdint.h>

#define MIN_RENDERER_MAX_FRAMES_IN_FLIGHT 2

typedef struct _min_renderer {
    /* Core */
    VkInstance               instance;
    VkPhysicalDevice         physical_device;
    VkDevice                 device;

    /* Queues */
    VkQueue                  graphics_queue;
    VkQueue                  present_queue;
    uint32_t                 graphics_family;
    uint32_t                 present_family;

    /* Surface + Swapchain */
    VkSurfaceKHR             surface;
    VkSwapchainKHR           swapchain;
    VkFormat                 swapchain_format;
    VkExtent2D               swapchain_extent;

    /* Images */
    uint32_t                 image_count;
    VkImage                 *images;          /* malloc */
    VkImageView             *image_views;     /* malloc */
    VkFramebuffer           *framebuffers;    /* malloc */

    /* Render pass */
    VkRenderPass             render_pass;

    /* Commands */
    VkCommandPool            command_pool;
    VkCommandBuffer          command_buffers[MIN_RENDERER_MAX_FRAMES_IN_FLIGHT];

    /* Sync */
    VkSemaphore              image_available[MIN_RENDERER_MAX_FRAMES_IN_FLIGHT];
    VkSemaphore              render_finished[MIN_RENDERER_MAX_FRAMES_IN_FLIGHT];
    VkFence                  in_flight[MIN_RENDERER_MAX_FRAMES_IN_FLIGHT];

    /* State */
    uint32_t                 current_frame;
    uint32_t                 current_image;

    bool                     needs_rebuild;

    /* Debug */
    VkDebugUtilsMessengerEXT debug_messenger;
} min_renderer_t;

min_renderer_t  min_create_renderer(min_window_t *window);
void            min_destroy_renderer(min_renderer_t *renderer);
void            min_renderer_begin_frame(min_renderer_t *renderer);
void            min_renderer_end_frame(min_renderer_t *renderer);
void            min_renderer_clear(min_renderer_t *renderer, float r, float g, float b, float a);
void            min_renderer_handle_resize(min_renderer_t *renderer, min_window_t *window);

#endif /* _MIN_RENDERER_VULKAN_H */
