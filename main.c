#include "source/min.h"

static const char *TEST_HTML =
    "<!DOCTYPE html>"
    "<html>"
    "<head>"
    "<style>"
    "  body { background-color: #1e1e2e; color: #cdd6f4; font-size: 16px; margin: 0; padding: 20px; }"
    "  h1   { color: #cba6f7; font-size: 32px; margin-bottom: 10px; }"
    "  h2   { color: #89b4fa; font-size: 20px; margin-top: 20px; }"
    "  p    { margin-bottom: 12px; }"
    "  .card { background-color: #313244; padding: 16px; margin-bottom: 16px; border: 1px solid #45475a; }"
    "  .highlight { color: #a6e3a1; font-weight: bold; }"
    "  a    { color: #89dceb; }"
    "  hr   { border-color: #45475a; margin: 20px 0; }"
    "</style>"
    "</head>"
    "<body>"
    "  <h1>min_webview</h1>"
    "  <p>This is a <span class=\"highlight\">custom HTML engine</span> rendered"
    "     through Vulkan as a GPU texture.</p>"
    "  <hr>"
    "  <h2>Features</h2>"
    "  <div class=\"card\">"
    "    <p>HTML parser with DOM tree construction</p>"
    "    <p>CSS engine: selectors, cascade, inheritance</p>"
    "    <p>Block and inline flow layout</p>"
    "    <p>8x8 bitmap font with bold, italic and underline</p>"
    "    <p>CPU rasterizer      Vulkan texture upload</p>"
    "  </div>"
    "  <h2>Links</h2>"
    "  <p>Visit <a href=\"#\">min engine</a> for more.</p>"
    "</body>"
    "</html>";

int main(void) {
    /* ── window ──────────────────────────────────────────────── */
    min_window_t window = min_create_window(1280, 720, 0, 0, "Min");
    min_bind_window(&window);
    min_set_window_to_center(&window);
    // min_set_hint(&window, MIN_WINDOW_HINT_TITLEBAR_HIDDEN, 1);

    /* ── renderer ────────────────────────────────────────────── */
    min_renderer_t renderer = min_create_renderer(&window);

    /* ── webview (pełny ekran) ───────────────────────────────── */
    min_webview_t *wv = min_webview_create(&renderer, 0, 0,
                                            window.width, window.height);
    min_webview_load_html(wv, TEST_HTML);
    min_webview_upload(wv);

    /* ── main loop ───────────────────────────────────────────── */
    while (!min_is_should_close(&window)) {
        min_update_window(&window);

        /* Resize: przebuduj swapchain i webview */
        if (window.needs_resize || renderer.needs_rebuild) {
            if (window.width > 0 && window.height > 0) {
                /* 1. Przebuduj swapchain */
                min_renderer_handle_resize(&renderer, &window);

                /* 2. Przebuduj webview (canvas + tekstura + quad + pipeline) */
                min_webview_resize(wv, window.width, window.height);

                /* 3. Upload nowego canvasu na GPU */
                min_webview_upload(wv);

                window.needs_resize    = false;
                renderer.needs_rebuild = false;
            }
            continue;
        }

        /* Upload jeśli HTML zmieniony */
        if (wv->dirty) min_webview_upload(wv);

        /* ── Render frame ── */
        min_renderer_begin_frame(&renderer);
        if (!renderer.needs_rebuild) {
            VkCommandBuffer cmd = renderer.command_buffers[renderer.current_frame];

            VkClearValue clear = {{{ 0.0f, 0.0f, 0.0f, 1.0f }}};
            VkRenderPassBeginInfo rp = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
            rp.renderPass        = renderer.render_pass;
            rp.framebuffer       = renderer.framebuffers[renderer.current_image];
            rp.renderArea.extent = renderer.swapchain_extent;
            rp.clearValueCount   = 1;
            rp.pClearValues      = &clear;

            vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);
            min_webview_draw(wv, cmd);
            vkCmdEndRenderPass(cmd);

            min_renderer_end_frame(&renderer);
        }
    }

    /* ── cleanup ─────────────────────────────────────────────── */
    min_webview_destroy(wv);
    min_destroy_renderer(&renderer);
    min_destroy_window(&window);
    return 0;
}
