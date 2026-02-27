#ifndef _MIN_LAYOUT_H
#define _MIN_LAYOUT_H

#include "min_html_parser.h"

/* ─── Layout box ──────────────────────────────────────────────────────────── */

typedef struct _min_box min_box_t;

struct _min_box {
    min_node_t  *node;

    /* Computed geometry (absolute, relative to canvas) */
    int x, y, width, height;

    /* Content area (inside padding) */
    int content_x, content_y, content_width, content_height;

    /* Children boxes */
    min_box_t  *children[64];
    int         child_count;

    /* Layout type */
    int         is_block;    /* 1=block, 0=inline */
    int         is_text;

    /* For inline text: text split into a single "line chunk" */
    char        text_chunk[1024];
    int         text_offset; /* char offset in original text */

    /* Pool link */
    min_box_t  *next_free;
};

/* ─── Layout context ──────────────────────────────────────────────────────── */

typedef struct {
    min_box_t *root;

    /* Box pool */
    min_box_t  pool[4096];
    int        pool_used;
} min_layout_t;

/* ─── API ─────────────────────────────────────────────────────────────────── */

/*
 * Build a layout tree from a parsed document.
 * viewport_width / viewport_height: available canvas dimensions.
 */
min_layout_t *min_layout_build(min_document_t *doc,
                                int viewport_width, int viewport_height);

void          min_layout_free(min_layout_t *layout);

/* Debug */
void          min_layout_dump(const min_box_t *box, int depth);

#endif /* _MIN_LAYOUT_H */
