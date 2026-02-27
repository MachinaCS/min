#ifndef _MIN_PAINTER_H
#define _MIN_PAINTER_H

#include "min_layout.h"
#include <stdint.h>

/* ─── Pixel buffer ────────────────────────────────────────────────────────── */

typedef struct {
    uint8_t *pixels;  /* RGBA, row-major */
    int      width;
    int      height;
    int      stride;  /* bytes per row = width * 4 */
} min_canvas_t;

/* ─── API ─────────────────────────────────────────────────────────────────── */

min_canvas_t *min_canvas_create(int width, int height);
void          min_canvas_clear(min_canvas_t *c, min_color_t color);
void          min_canvas_destroy(min_canvas_t *c);

/* Render a fully laid-out document to a canvas */
void          min_canvas_render(min_canvas_t *c, const min_layout_t *layout,
                                 const min_document_t *doc);

/* Low-level primitives */
void min_canvas_fill_rect(min_canvas_t *c, int x, int y, int w, int h, min_color_t color);
void min_canvas_draw_rect(min_canvas_t *c, int x, int y, int w, int h,
                           int border_w, min_color_t color);

/* Draw text using built-in 8x8 bitmap font */
void min_canvas_draw_text(min_canvas_t *c, int x, int y, const char *text,
                           int font_size, min_color_t color,
                           int bold, int italic, int underline);

#endif /* _MIN_PAINTER_H */
