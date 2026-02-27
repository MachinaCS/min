#ifndef _MIN_WEBVIEW_H
#define _MIN_WEBVIEW_H

#include "min_renderer_vulkan.h"
#include "min_html_parser.h"
#include "min_layout.h"
#include "min_painter.h"

/* ─── Webview ─────────────────────────────────────────────────────────────── */

typedef struct {
    /* Geometry */
    int x, y, width, height;

    /* Document pipeline */
    min_document_t *doc;
    min_layout_t   *layout;
    min_canvas_t   *canvas;

    /* Vulkan texture (CPU → GPU upload) */
    VkImage        texture_image;
    VkDeviceMemory texture_memory;
    VkImageView    texture_view;
    VkSampler      sampler;

    /* Descriptor set to bind the texture */
    VkDescriptorPool      desc_pool;
    VkDescriptorSetLayout desc_set_layout;
    VkDescriptorSet       desc_set;

    /* Pipeline for drawing a textured quad */
    VkPipelineLayout pipeline_layout;
    VkPipeline       pipeline;

    /* Vertex + index buffer for a full-screen quad */
    VkBuffer       vertex_buffer;
    VkDeviceMemory vertex_memory;
    VkBuffer       index_buffer;
    VkDeviceMemory index_memory;

    /* Staging buffer for texture uploads */
    VkBuffer       staging_buffer;
    VkDeviceMemory staging_memory;

    /* Reference to renderer (not owned) */
    min_renderer_t *renderer;

    /* Dirty flag — rebuild texture when HTML changes */
    int dirty;
} min_webview_t;

/* ─── API ─────────────────────────────────────────────────────────────────── */

/*
 * Create a webview positioned at (x,y) with given size inside the window.
 * The renderer must outlive the webview.
 */
min_webview_t *min_webview_create(min_renderer_t *renderer,
                                   int x, int y, int width, int height);

/* Load and render HTML string */
void min_webview_load_html(min_webview_t *wv, const char *html);

/* Load HTML from file */
void min_webview_load_file(min_webview_t *wv, const char *path);

/*
 * Upload CPU canvas → GPU texture.
 * Call once per frame if wv->dirty.
 */
void min_webview_upload(min_webview_t *wv);

/*
 * Draw the webview quad into the current command buffer.
 * Call between vkCmdBeginRenderPass / vkCmdEndRenderPass.
 */
void min_webview_draw(min_webview_t *wv, VkCommandBuffer cmd);

/* Handle window resize */
void min_webview_resize(min_webview_t *wv, int width, int height);

void min_webview_destroy(min_webview_t *wv);

#endif /* _MIN_WEBVIEW_H */
