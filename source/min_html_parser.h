#ifndef _MIN_HTML_PARSER_H
#define _MIN_HTML_PARSER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* ─── CSS color ───────────────────────────────────────────────────────────── */

typedef struct {
    uint8_t r, g, b, a;
} min_color_t;

/* ─── CSS property values ─────────────────────────────────────────────────── */

typedef enum {
    MIN_DISPLAY_BLOCK,
    MIN_DISPLAY_INLINE,
    MIN_DISPLAY_NONE,
} min_display_t;

typedef enum {
    MIN_FONT_WEIGHT_NORMAL = 400,
    MIN_FONT_WEIGHT_BOLD   = 700,
} min_font_weight_t;

typedef enum {
    MIN_FONT_STYLE_NORMAL,
    MIN_FONT_STYLE_ITALIC,
} min_font_style_t;

/* ─── Computed style ──────────────────────────────────────────────────────── */

typedef struct {
    min_color_t      color;
    min_color_t      background_color;
    min_display_t    display;
    int              font_size;        /* px */
    min_font_weight_t font_weight;
    min_font_style_t font_style;
    int              margin_top, margin_right, margin_bottom, margin_left;
    int              padding_top, padding_right, padding_bottom, padding_left;
    int              border_width;
    min_color_t      border_color;
    int              width;            /* -1 = auto */
    int              height;           /* -1 = auto */
    bool             text_decoration_underline;
} min_style_t;

/* ─── DOM ─────────────────────────────────────────────────────────────────── */

typedef enum {
    MIN_NODE_ELEMENT,
    MIN_NODE_TEXT,
} min_node_type_t;

#define MIN_MAX_ATTRS    16
#define MIN_MAX_CHILDREN 64
#define MIN_MAX_TAG_LEN  32
#define MIN_MAX_TEXT_LEN 4096

typedef struct _min_node min_node_t;

typedef struct {
    char key[64];
    char value[256];
} min_attr_t;

struct _min_node {
    min_node_type_t type;

    /* Element */
    char         tag[MIN_MAX_TAG_LEN];
    min_attr_t   attrs[MIN_MAX_ATTRS];
    int          attr_count;

    /* Text */
    char         text[MIN_MAX_TEXT_LEN];

    /* Inline style (from style="" attribute) */
    char         inline_style[512];

    /* Computed style (filled by CSS engine) */
    min_style_t  style;

    /* Tree */
    min_node_t  *parent;
    min_node_t  *children[MIN_MAX_CHILDREN];
    int          child_count;
};

/* ─── Document ────────────────────────────────────────────────────────────── */

typedef struct {
    min_node_t *root;        /* <html> */
    min_node_t *head;        /* <head> */
    min_node_t *body;        /* <body> */

    /* Style sheets extracted from <style> tags */
    char css_source[65536];

    /* Node pool */
    min_node_t  pool[4096];
    int         pool_used;
} min_document_t;

/* ─── API ─────────────────────────────────────────────────────────────────── */

min_document_t *min_html_parse(const char *html);
void            min_html_free(min_document_t *doc);

const char     *min_node_attr(const min_node_t *node, const char *key);
min_node_t     *min_node_find_by_tag(min_node_t *root, const char *tag);

/* Debug */
void            min_html_dump(const min_node_t *node, int depth);

#endif /* _MIN_HTML_PARSER_H */
