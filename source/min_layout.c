#include "min_layout.h"
#include "min_css_parser.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* ─── box allocator ───────────────────────────────────────────────────────── */

static min_box_t *alloc_box(min_layout_t *l) {
    if (l->pool_used >= 4096) return NULL;
    min_box_t *b = &l->pool[l->pool_used++];
    memset(b, 0, sizeof(*b));
    return b;
}

/* ─── font metrics (monospaced approximation) ─────────────────────────────── */
/*
 * Musi być zgodne z rzeczywistym advance w min_painter.c:
 * scale = font_size / 8, advance = (8 + 1) * scale = 9 * scale = 9 * (font_size/8)
 * Uproszczenie: char_width ≈ font_size * 1.125
 * line_height: glyph_h = 8 * scale = font_size, plus odstęp między liniami
 */

static int font_scale(int font_size)   { return font_size / 8 < 1 ? 1 : font_size / 8; }
static int char_width(int font_size)   { int s = font_scale(font_size); return (8 + 1) * s; }
static int line_height(int font_size)  { int s = font_scale(font_size); return 8 * s + s * 4; }

/* ─── layout context passed during recursion ──────────────────────────────── */

typedef struct {
    int viewport_w;
    int viewport_h;
    int cursor_x;   /* current pen X for inline */
    int cursor_y;   /* current pen Y (top of current block) */
    int line_h;     /* height of current inline line */
    int block_y;    /* Y where next block starts */
} layout_ctx_t;

/* ─── forward declaration ────────────────────────────────────────────────── */

static int layout_block(min_layout_t *l, min_node_t *node, min_box_t *box,
                         int x, int y, int avail_w, layout_ctx_t *ctx);

/* ─── measure and wrap text into lines ───────────────────────────────────── */

/*
 * Adds one text box per "word group" fitting in avail_w.
 * Returns total height consumed.
 */
static int layout_text(min_layout_t *l, min_node_t *node, min_box_t *parent_box,
                        int x, int *cursor_x, int *cursor_y, int avail_w) {
    const char *text = node->text;
    int fs = node->style.font_size;
    int cw = char_width(fs);
    int lh = line_height(fs);

    int len = strlen(text);
    int i = 0;
    int total_h = 0;

    while (i < len) {
        /* Skip leading spaces */
        while (i < len && text[i] == ' ' && *cursor_x > x) i++;
        if (i >= len) break;

        /* Find end of word */
        int word_start = i;
        while (i < len && text[i] != ' ' && text[i] != '\n') i++;
        int word_len = i - word_start;
        if (word_len == 0) { i++; continue; }

        int word_w = word_len * cw;

        /* Wrap if needed */
        if (*cursor_x + word_w > x + avail_w && *cursor_x > x) {
            *cursor_y += lh;
            *cursor_x = x;
            total_h += lh;
        }

        /* Create a box for this word */
        min_box_t *b = alloc_box(l);
        if (!b) break;
        b->node    = node;
        b->is_text = 1;
        b->x       = *cursor_x;
        b->y       = *cursor_y;
        b->width   = word_w;
        b->height  = lh;
        strncpy(b->text_chunk, text + word_start, word_len < 1023 ? word_len : 1023);
        b->text_chunk[word_len] = 0;

        if (parent_box->child_count < 64)
            parent_box->children[parent_box->child_count++] = b;

        *cursor_x += word_w + cw; /* word + space */

        /* Newline in text */
        if (i < len && text[i] == '\n') {
            *cursor_y += lh;
            *cursor_x = x;
            total_h += lh;
            i++;
        }
    }

    return total_h;
}

/* ─── layout a block element ─────────────────────────────────────────────── */

static int layout_block(min_layout_t *l, min_node_t *node, min_box_t *box,
                         int x, int y, int avail_w, layout_ctx_t *ctx) {
    min_style_t *s = &node->style;

    if (s->display == MIN_DISPLAY_NONE) return 0;

    int fs = s->font_size > 0 ? s->font_size : 16;
    int lh = line_height(fs);

    /* Margins */
    int mt = s->margin_top,  mb = s->margin_bottom;
    int ml = s->margin_left, mr = s->margin_right;
    int pt = s->padding_top, pb = s->padding_bottom;
    int pl = s->padding_left, pr = s->padding_right;

    /* Determine width */
    int content_w = s->width >= 0 ? s->width : (avail_w - ml - mr);
    if (content_w < 0) content_w = 0;

    box->node    = node;
    box->is_block = (s->display == MIN_DISPLAY_BLOCK);
    box->x       = x + ml;
    box->y       = y + mt;
    box->width   = content_w + pl + pr;

    box->content_x = box->x + pl;
    box->content_y = box->y + pt;
    box->content_width = content_w;

    /* Layout children */
    int child_y   = box->content_y;
    int cursor_x  = box->content_x;
    int cursor_y  = child_y;
    int line_h_max = lh;

    for (int i = 0; i < node->child_count; i++) {
        min_node_t *child = node->children[i];
        min_style_t *cs   = &child->style;

        if (cs->display == MIN_DISPLAY_NONE) continue;

        if (child->type == MIN_NODE_TEXT) {
            /* Inherit font from parent for text nodes */
            child->style.font_size   = fs;
            child->style.font_weight = s->font_weight;
            child->style.font_style  = s->font_style;
            child->style.color       = s->color;
            child->style.text_decoration_underline = s->text_decoration_underline;

            layout_text(l, child, box, box->content_x, &cursor_x, &cursor_y, content_w);
            int th = line_height(fs);
            if (th > line_h_max) line_h_max = th;
        } else if (cs->display == MIN_DISPLAY_BLOCK) {
            /* Flush inline line first */
            if (cursor_x > box->content_x) {
                cursor_y += line_h_max;
                cursor_x  = box->content_x;
                line_h_max = lh;
            }

            min_box_t *child_box = alloc_box(l);
            if (!child_box) break;
            child_box->node = child;

            int child_h = layout_block(l, child, child_box,
                                        box->content_x, cursor_y,
                                        content_w, ctx);

            if (box->child_count < 64)
                box->children[box->child_count++] = child_box;

            cursor_y += child_h;
        } else {
            /* INLINE element */
            int fs2 = cs->font_size > 0 ? cs->font_size : fs;
            int lh2 = line_height(fs2);

            /* First lay out inline element's children (text) into it */
            min_box_t *child_box = alloc_box(l);
            if (!child_box) break;
            child_box->node    = child;
            child_box->is_block = 0;
            child_box->x       = cursor_x;
            child_box->y       = cursor_y;

            int icursor_x = cursor_x;
            int icursor_y = cursor_y;

            for (int j = 0; j < child->child_count; j++) {
                min_node_t *gc = child->children[j];
                if (gc->type == MIN_NODE_TEXT) {
                    gc->style = child->style;
                    gc->style.font_size = fs2;
                    layout_text(l, gc, child_box, box->content_x, &icursor_x, &icursor_y, content_w);
                }
            }

            /* If no children, treat inline element as having no text */
            child_box->width  = icursor_x - cursor_x;
            child_box->height = lh2;

            if (lh2 > line_h_max) line_h_max = lh2;
            cursor_x = icursor_x;
            cursor_y = icursor_y;

            if (box->child_count < 64)
                box->children[box->child_count++] = child_box;
        }
    }

    /* Flush last inline line */
    if (cursor_x > box->content_x)
        cursor_y += line_h_max;

    int content_h = cursor_y - box->content_y;
    if (content_h < 0) content_h = 0;

    box->height = content_h + pt + pb;
    if (s->height >= 0 && s->height > box->height) box->height = s->height;
    box->content_height = content_h;

    return box->height + mt + mb;
}

/* ─── public API ──────────────────────────────────────────────────────────── */

min_layout_t *min_layout_build(min_document_t *doc,
                                int viewport_width, int viewport_height) {
    min_layout_t *l = calloc(1, sizeof(min_layout_t));
    if (!l) return NULL;

    /* Apply CSS first */
    min_css_apply(doc);

    l->root = alloc_box(l);
    if (!l->root) { free(l); return NULL; }

    layout_ctx_t ctx = {
        .viewport_w = viewport_width,
        .viewport_h = viewport_height,
    };

    /* Layout starting from body (or root if no body) */
    min_node_t *start = doc->body ? doc->body : doc->root;

    /* Set body background */
    if (doc->body) {
        if (doc->body->style.background_color.a == 0)
            doc->body->style.background_color = (min_color_t){255,255,255,255};
    }

    layout_block(l, start, l->root, 0, 0, viewport_width, &ctx);
    l->root->width  = viewport_width;

    return l;
}

void min_layout_free(min_layout_t *layout) {
    free(layout);
}

void min_layout_dump(const min_box_t *box, int depth) {
    for (int i = 0; i < depth; i++) printf("  ");
    if (box->is_text) {
        printf("TEXT [%d,%d %dx%d] \"%s\"\n",
               box->x, box->y, box->width, box->height, box->text_chunk);
    } else if (box->node) {
        printf("<%s> [%d,%d %dx%d]\n",
               box->node->tag, box->x, box->y, box->width, box->height);
    }
    for (int i = 0; i < box->child_count; i++)
        min_layout_dump(box->children[i], depth+1);
}
