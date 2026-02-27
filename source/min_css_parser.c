#include "min_css_parser.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>

/* ─── color parsing ───────────────────────────────────────────────────────── */

static uint8_t hex2(const char *s) {
    char tmp[3] = { s[0], s[1], 0 };
    return (uint8_t)strtol(tmp, NULL, 16);
}

min_color_t min_css_parse_color(const char *s) {
    while (isspace((unsigned char)*s)) s++;

    min_color_t c = {0, 0, 0, 255};
    if (!s || !*s) return c;

    if (s[0] == '#') {
        s++;
        int len = strlen(s);
        if (len >= 6) {
            c.r = hex2(s);
            c.g = hex2(s+2);
            c.b = hex2(s+4);
            if (len >= 8) c.a = hex2(s+6);
        } else if (len >= 3) {
            /* #rgb -> #rrggbb */
            c.r = hex2((char[]){s[0],s[0],0});
            c.g = hex2((char[]){s[1],s[1],0});
            c.b = hex2((char[]){s[2],s[2],0});
        }
        return c;
    }

    if (strncmp(s, "rgb(", 4) == 0) {
        int r, g, b;
        sscanf(s+4, "%d,%d,%d", &r, &g, &b);
        c.r = (uint8_t)r; c.g = (uint8_t)g; c.b = (uint8_t)b;
        return c;
    }
    if (strncmp(s, "rgba(", 5) == 0) {
        int r, g, b; float a;
        sscanf(s+5, "%d,%d,%d,%f", &r, &g, &b, &a);
        c.r = (uint8_t)r; c.g = (uint8_t)g; c.b = (uint8_t)b;
        c.a = (uint8_t)(a * 255.0f);
        return c;
    }

    /* Named colors */
    struct { const char *name; uint8_t r,g,b; } named[] = {
        {"transparent",0,0,0},
        {"black",0,0,0},{"white",255,255,255},
        {"red",255,0,0},{"green",0,128,0},{"blue",0,0,255},
        {"yellow",255,255,0},{"cyan",0,255,255},{"magenta",255,0,255},
        {"gray",128,128,128},{"grey",128,128,128},
        {"silver",192,192,192},{"maroon",128,0,0},
        {"navy",0,0,128},{"teal",0,128,128},
        {"orange",255,165,0},{"pink",255,192,203},
        {"purple",128,0,128},{"brown",165,42,42},
        {"lime",0,255,0},{"aqua",0,255,255},
        {"fuchsia",255,0,255},{"olive",128,128,0},
        {"coral",255,127,80},{"salmon",250,128,114},
        {"khaki",240,230,140},{"violet",238,130,238},
        {"indigo",75,0,130},{"beige",245,245,220},
        {"turquoise",64,224,208},{"crimson",220,20,60},
        {"gold",255,215,0},{"skyblue",135,206,235},
        {NULL,0,0,0}
    };
    for (int i = 0; named[i].name; i++) {
        if (strcasecmp(s, named[i].name) == 0) {
            c.r = named[i].r; c.g = named[i].g; c.b = named[i].b;
            if (strcmp(s,"transparent")==0) c.a = 0;
            return c;
        }
    }

    return c;
}

/* ─── length parsing ──────────────────────────────────────────────────────── */

int min_css_parse_length(const char *s, int pct_base) {
    while (isspace((unsigned char)*s)) s++;
    if (!s || !*s || strcmp(s,"auto")==0) return -1;
    float val = atof(s);
    if (strstr(s, "%"))   return (int)(val * pct_base / 100.0f);
    if (strstr(s, "em"))  return (int)(val * 16);  /* approximate */
    if (strstr(s, "rem")) return (int)(val * 16);
    if (strstr(s, "vw"))  return (int)(val * pct_base / 100.0f);
    return (int)val; /* px */
}

/* ─── declaration parser ──────────────────────────────────────────────────── */

static void trim(char *s) {
    /* leading */
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p)+1);
    /* trailing */
    int len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len-1])) s[--len] = 0;
}

static void apply_declaration(const char *prop, const char *val, min_style_t *style) {
    if (strcmp(prop, "color") == 0) {
        style->color = min_css_parse_color(val);
    } else if (strcmp(prop, "background-color") == 0 || strcmp(prop, "background") == 0) {
        style->background_color = min_css_parse_color(val);
    } else if (strcmp(prop, "font-size") == 0) {
        if (strcmp(val,"small")==0)   style->font_size = 13;
        else if (strcmp(val,"medium")==0) style->font_size = 16;
        else if (strcmp(val,"large")==0)  style->font_size = 20;
        else if (strcmp(val,"x-large")==0) style->font_size = 24;
        else if (strcmp(val,"xx-large")==0) style->font_size = 32;
        else style->font_size = min_css_parse_length(val, 16);
        if (style->font_size <= 0) style->font_size = 16;
    } else if (strcmp(prop, "font-weight") == 0) {
        if (strcmp(val,"bold")==0 || strcmp(val,"bolder")==0 || atoi(val)>=700)
            style->font_weight = MIN_FONT_WEIGHT_BOLD;
        else
            style->font_weight = MIN_FONT_WEIGHT_NORMAL;
    } else if (strcmp(prop, "font-style") == 0) {
        style->font_style = (strcmp(val,"italic")==0 || strcmp(val,"oblique")==0)
                            ? MIN_FONT_STYLE_ITALIC : MIN_FONT_STYLE_NORMAL;
    } else if (strcmp(prop, "display") == 0) {
        if (strcmp(val,"none")==0)   style->display = MIN_DISPLAY_NONE;
        else if (strcmp(val,"block")==0) style->display = MIN_DISPLAY_BLOCK;
        else style->display = MIN_DISPLAY_INLINE;
    } else if (strcmp(prop, "text-decoration") == 0) {
        style->text_decoration_underline = strstr(val,"underline") != NULL;
    } else if (strcmp(prop, "margin") == 0) {
        int v = min_css_parse_length(val, 0);
        if (v<0) v=0;
        style->margin_top = style->margin_right = style->margin_bottom = style->margin_left = v;
    } else if (strcmp(prop, "margin-top")    == 0) style->margin_top    = min_css_parse_length(val,0);
    else if (strcmp(prop, "margin-right")   == 0) style->margin_right   = min_css_parse_length(val,0);
    else if (strcmp(prop, "margin-bottom")  == 0) style->margin_bottom  = min_css_parse_length(val,0);
    else if (strcmp(prop, "margin-left")    == 0) style->margin_left    = min_css_parse_length(val,0);
    else if (strcmp(prop, "padding") == 0) {
        int v = min_css_parse_length(val, 0); if (v<0) v=0;
        style->padding_top = style->padding_right = style->padding_bottom = style->padding_left = v;
    } else if (strcmp(prop, "padding-top")    == 0) style->padding_top    = min_css_parse_length(val,0);
    else if (strcmp(prop, "padding-right")   == 0) style->padding_right   = min_css_parse_length(val,0);
    else if (strcmp(prop, "padding-bottom")  == 0) style->padding_bottom  = min_css_parse_length(val,0);
    else if (strcmp(prop, "padding-left")    == 0) style->padding_left    = min_css_parse_length(val,0);
    else if (strcmp(prop, "border-width") == 0)    style->border_width = min_css_parse_length(val,0);
    else if (strcmp(prop, "border-color") == 0)    style->border_color = min_css_parse_color(val);
    else if (strcmp(prop, "border") == 0) {
        /* rough parse: "1px solid red" */
        char tmp[256]; strncpy(tmp, val, 255);
        char *tok = strtok(tmp, " ");
        while (tok) {
            if (isdigit((unsigned char)tok[0])) style->border_width = min_css_parse_length(tok,0);
            else if (tok[0]=='#' || isalpha((unsigned char)tok[0])) {
                min_color_t c = min_css_parse_color(tok);
                if (c.a > 0) style->border_color = c;
            }
            tok = strtok(NULL, " ");
        }
    } else if (strcmp(prop, "width")  == 0) style->width  = min_css_parse_length(val, 800);
    else if (strcmp(prop, "height") == 0)   style->height = min_css_parse_length(val, 600);
}

void min_css_parse_declarations(const char *css, min_style_t *style) {
    /* Split by ; then by : */
    char buf[1024];
    strncpy(buf, css, 1023);
    char *decl = strtok(buf, ";");
    while (decl) {
        char *colon = strchr(decl, ':');
        if (colon) {
            *colon = 0;
            char prop[128], val[512];
            strncpy(prop, decl,     127); trim(prop);
            strncpy(val,  colon+1,  511); trim(val);
            if (prop[0] && val[0])
                apply_declaration(prop, val, style);
        }
        decl = strtok(NULL, ";");
    }
}

/* ─── stylesheet rule matching ────────────────────────────────────────────── */

typedef struct {
    char selector[256];
    char declarations[1024];
} css_rule_t;

#define MAX_RULES 512

static int parse_rules(const char *css, css_rule_t *rules, int max_rules) {
    int count = 0;
    const char *p = css;

    while (*p && count < max_rules) {
        /* skip whitespace and comments */
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;

        /* skip C-style block comment */
        if (p[0]=='/' && p[1]=='*') {
            p += 2;
            while (*p && !(p[0]=='*' && p[1]=='/')) p++;
            if (*p) p += 2;
            continue;
        }

        /* Read selector (up to {) */
        const char *sel_start = p;
        while (*p && *p != '{') p++;
        if (!*p) break;

        int sel_len = (int)(p - sel_start);
        if (sel_len >= 255) sel_len = 255;
        strncpy(rules[count].selector, sel_start, sel_len);
        rules[count].selector[sel_len] = 0;
        trim(rules[count].selector);
        p++; /* { */

        /* Read declarations (up to }) */
        const char *decl_start = p;
        while (*p && *p != '}') p++;

        int decl_len = (int)(p - decl_start);
        if (decl_len >= 1023) decl_len = 1023;
        strncpy(rules[count].declarations, decl_start, decl_len);
        rules[count].declarations[decl_len] = 0;

        if (*p) p++; /* } */
        count++;
    }
    return count;
}

/* Simple selector matching: tag, .class, #id, and combinations */
static bool matches_selector(const min_node_t *node, const char *sel) {
    if (node->type != MIN_NODE_ELEMENT) return false;

    /* Multiple selectors separated by comma */
    char sel_copy[256];
    strncpy(sel_copy, sel, 255);
    char *part = strtok(sel_copy, ",");
    while (part) {
        while (isspace((unsigned char)*part)) part++;
        /* Remove trailing whitespace */
        char *end = part + strlen(part) - 1;
        while (end > part && isspace((unsigned char)*end)) *end-- = 0;

        bool match = true;
        /* parse compound selector: tag.class#id */
        char tmp[256]; strncpy(tmp, part, 255);
        char *t = tmp;
        bool tag_checked = false;

        while (*t && match) {
            if (*t == '.') {
                /* class */
                t++;
                char cls[64]={0}; int i=0;
                while (*t && *t!='.' && *t!='#' && i<63) cls[i++]=*t++;
                cls[i]=0;
                const char *node_cls = min_node_attr(node, "class");
                if (!node_cls || !strstr(node_cls, cls)) match = false;
            } else if (*t == '#') {
                /* id */
                t++;
                char id[64]={0}; int i=0;
                while (*t && *t!='.' && *t!='#' && i<63) id[i++]=*t++;
                id[i]=0;
                const char *node_id = min_node_attr(node, "id");
                if (!node_id || strcmp(node_id, id) != 0) match = false;
            } else if (*t == '*') {
                t++;
            } else if (!tag_checked) {
                /* tag name */
                char tag[64]={0}; int i=0;
                while (*t && *t!='.' && *t!='#' && i<63) tag[i++]=*t++;
                tag[i]=0;
                if (tag[0] && strcmp(tag, node->tag) != 0) match = false;
                tag_checked = true;
            } else {
                t++;
            }
        }

        if (match) return true;
        part = strtok(NULL, ",");
    }
    return false;
}

/* ─── default styles for HTML elements ───────────────────────────────────── */

static void apply_tag_defaults(min_node_t *node) {
    if (node->type != MIN_NODE_ELEMENT) return;
    min_style_t *s = &node->style;
    const char *tag = node->tag;

    /* Block elements */
    if (strcmp(tag,"div")==0||strcmp(tag,"p")==0||strcmp(tag,"section")==0||
        strcmp(tag,"article")==0||strcmp(tag,"header")==0||strcmp(tag,"footer")==0||
        strcmp(tag,"main")==0||strcmp(tag,"nav")==0||strcmp(tag,"aside")==0||
        strcmp(tag,"ul")==0||strcmp(tag,"ol")==0||strcmp(tag,"li")==0||
        strcmp(tag,"table")==0||strcmp(tag,"tr")==0||strcmp(tag,"td")==0||
        strcmp(tag,"th")==0||strcmp(tag,"form")==0||strcmp(tag,"body")==0||
        strcmp(tag,"html")==0||strcmp(tag,"hr")==0||strcmp(tag,"pre")==0||
        strcmp(tag,"blockquote")==0) {
        s->display = MIN_DISPLAY_BLOCK;
    }

    /* Headings */
    if (strcmp(tag,"h1")==0) { s->display=MIN_DISPLAY_BLOCK; s->font_size=32; s->font_weight=MIN_FONT_WEIGHT_BOLD; s->margin_top=21; s->margin_bottom=21; }
    if (strcmp(tag,"h2")==0) { s->display=MIN_DISPLAY_BLOCK; s->font_size=24; s->font_weight=MIN_FONT_WEIGHT_BOLD; s->margin_top=20; s->margin_bottom=20; }
    if (strcmp(tag,"h3")==0) { s->display=MIN_DISPLAY_BLOCK; s->font_size=20; s->font_weight=MIN_FONT_WEIGHT_BOLD; s->margin_top=18; s->margin_bottom=18; }
    if (strcmp(tag,"h4")==0) { s->display=MIN_DISPLAY_BLOCK; s->font_size=16; s->font_weight=MIN_FONT_WEIGHT_BOLD; s->margin_top=16; s->margin_bottom=16; }
    if (strcmp(tag,"h5")==0) { s->display=MIN_DISPLAY_BLOCK; s->font_size=13; s->font_weight=MIN_FONT_WEIGHT_BOLD; }
    if (strcmp(tag,"h6")==0) { s->display=MIN_DISPLAY_BLOCK; s->font_size=11; s->font_weight=MIN_FONT_WEIGHT_BOLD; }

    /* Paragraph spacing */
    if (strcmp(tag,"p")==0) { s->margin_top=16; s->margin_bottom=16; }

    /* Inline with special behavior */
    if (strcmp(tag,"b")==0||strcmp(tag,"strong")==0) s->font_weight=MIN_FONT_WEIGHT_BOLD;
    if (strcmp(tag,"i")==0||strcmp(tag,"em")==0)     s->font_style=MIN_FONT_STYLE_ITALIC;
    if (strcmp(tag,"u")==0)                           s->text_decoration_underline=true;
    if (strcmp(tag,"a")==0) {
        s->color=(min_color_t){0,0,238,255};
        s->text_decoration_underline=true;
    }
    if (strcmp(tag,"code")==0||strcmp(tag,"pre")==0) s->font_size=14;
    if (strcmp(tag,"small")==0) s->font_size=13;

    /* hr */
    if (strcmp(tag,"hr")==0) { s->border_width=1; s->border_color=(min_color_t){0,0,0,255}; s->margin_top=8; s->margin_bottom=8; }
}

/* ─── inherit cascading properties from parent ────────────────────────────── */

static void inherit_style(min_node_t *node) {
    if (!node->parent || node->parent->type != MIN_NODE_ELEMENT) return;
    min_style_t *p = &node->parent->style;
    min_style_t *s = &node->style;
    /* Inheritable properties */
    if (s->color.r==0&&s->color.g==0&&s->color.b==0&&s->color.a==255 && node->type!=MIN_NODE_TEXT)
        s->color = p->color;
    if (node->type == MIN_NODE_TEXT) s->color = p->color;
    if (s->font_size == 16) s->font_size = p->font_size; /* inherit if not set explicitly */
    if (s->font_weight == MIN_FONT_WEIGHT_NORMAL) s->font_weight = p->font_weight;
    if (s->font_style  == MIN_FONT_STYLE_NORMAL)  s->font_style  = p->font_style;
}

/* ─── recursive CSS application ───────────────────────────────────────────── */

static void apply_css_to_node(min_node_t *node, css_rule_t *rules, int rule_count) {
    apply_tag_defaults(node);
    inherit_style(node);

    /* Apply stylesheet rules */
    for (int i = 0; i < rule_count; i++) {
        if (matches_selector(node, rules[i].selector))
            min_css_parse_declarations(rules[i].declarations, &node->style);
    }

    /* Apply inline style (highest priority) */
    if (node->inline_style[0])
        min_css_parse_declarations(node->inline_style, &node->style);

    /* Recurse */
    for (int i = 0; i < node->child_count; i++)
        apply_css_to_node(node->children[i], rules, rule_count);
}

void min_css_apply(min_document_t *doc) {
    /* Set body defaults */
    doc->root->style.background_color = (min_color_t){255,255,255,255};
    doc->root->style.color            = (min_color_t){0,0,0,255};
    doc->root->style.font_size        = 16;
    doc->root->style.display          = MIN_DISPLAY_BLOCK;

    css_rule_t *rules = malloc(MAX_RULES * sizeof(css_rule_t));
    int rule_count = parse_rules(doc->css_source, rules, MAX_RULES);

    apply_css_to_node(doc->root, rules, rule_count);
    free(rules);
}
