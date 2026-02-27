#include "min_html_parser.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

/* ─── allocator ───────────────────────────────────────────────────────────── */

static min_node_t *alloc_node(min_document_t *doc) {
    if (doc->pool_used >= 4096) return NULL;
    min_node_t *n = &doc->pool[doc->pool_used++];
    memset(n, 0, sizeof(*n));
    n->style.color            = (min_color_t){0,0,0,255};
    n->style.background_color = (min_color_t){0,0,0,0};
    n->style.display          = MIN_DISPLAY_INLINE;
    n->style.font_size        = 16;
    n->style.font_weight      = MIN_FONT_WEIGHT_NORMAL;
    n->style.width            = -1;
    n->style.height           = -1;
    return n;
}

/* ─── tokenizer state ─────────────────────────────────────────────────────── */

typedef struct {
    const char *src;
    int         pos;
    int         len;
} tokenizer_t;

static char peek(tokenizer_t *t)             { return t->pos < t->len ? t->src[t->pos] : 0; }
static char consume(tokenizer_t *t)          { return t->pos < t->len ? t->src[t->pos++] : 0; }
static bool at_end(tokenizer_t *t)           { return t->pos >= t->len; }

static void skip_whitespace(tokenizer_t *t) {
    while (!at_end(t) && isspace((unsigned char)peek(t))) consume(t);
}

static bool starts_with(tokenizer_t *t, const char *s) {
    int len = strlen(s);
    if (t->pos + len > t->len) return false;
    return strncasecmp(t->src + t->pos, s, len) == 0;
}

/* ─── helpers ─────────────────────────────────────────────────────────────── */

static void str_lower(char *s) {
    for (; *s; s++) *s = tolower((unsigned char)*s);
}

static void read_name(tokenizer_t *t, char *buf, int maxlen) {
    int i = 0;
    while (!at_end(t) && (isalnum((unsigned char)peek(t)) || peek(t)=='-' || peek(t)=='_' || peek(t)==':') && i < maxlen-1)
        buf[i++] = consume(t);
    buf[i] = 0;
    str_lower(buf);
}

static void read_attr_value(tokenizer_t *t, char *buf, int maxlen) {
    int i = 0;
    if (peek(t) == '"' || peek(t) == '\'') {
        char quote = consume(t);
        while (!at_end(t) && peek(t) != quote && i < maxlen-1)
            buf[i++] = consume(t);
        if (!at_end(t)) consume(t); /* closing quote */
    } else {
        while (!at_end(t) && !isspace((unsigned char)peek(t)) && peek(t) != '>' && i < maxlen-1)
            buf[i++] = consume(t);
    }
    buf[i] = 0;
}

/* ─── skip tags we don't parse ───────────────────────────────────────────── */

static void skip_until(tokenizer_t *t, const char *end) {
    int elen = strlen(end);
    while (!at_end(t)) {
        if (strncasecmp(t->src + t->pos, end, elen) == 0) {
            t->pos += elen;
            return;
        }
        consume(t);
    }
}

/* ─── parse opening tag ───────────────────────────────────────────────────── */

/* Returns true if self-closing (e.g. <br/> <img/>) */
static bool parse_open_tag(tokenizer_t *t, min_node_t *node) {
    consume(t); /* < */
    read_name(t, node->tag, MIN_MAX_TAG_LEN);
    node->type = MIN_NODE_ELEMENT;

    /* attributes */
    while (!at_end(t) && peek(t) != '>' && peek(t) != '/') {
        skip_whitespace(t);
        if (peek(t) == '>' || peek(t) == '/') break;

        char key[64] = {0};
        read_name(t, key, 64);
        if (!key[0]) { consume(t); continue; }

        char value[256] = {0};
        skip_whitespace(t);
        if (peek(t) == '=') {
            consume(t);
            skip_whitespace(t);
            read_attr_value(t, value, 256);
        } else {
            strncpy(value, key, 255); /* boolean attr */
        }

        if (node->attr_count < MIN_MAX_ATTRS) {
            strncpy(node->attrs[node->attr_count].key,   key,   63);
            strncpy(node->attrs[node->attr_count].value, value, 255);
            if (strcmp(key, "style") == 0)
                strncpy(node->inline_style, value, 511);
            node->attr_count++;
        }
    }

    bool self_close = false;
    if (peek(t) == '/') { consume(t); self_close = true; }
    if (peek(t) == '>') consume(t);
    return self_close;
}

/* ─── void elements (never have children) ─────────────────────────────────── */

static bool is_void_element(const char *tag) {
    static const char *void_tags[] = {
        "area","base","br","col","embed","hr","img","input",
        "link","meta","param","source","track","wbr", NULL
    };
    for (int i = 0; void_tags[i]; i++)
        if (strcmp(tag, void_tags[i]) == 0) return true;
    return false;
}

/* ─── recursive parser ────────────────────────────────────────────────────── */

/* Collects CSS from <style> blocks into doc->css_source */
static void collect_style(tokenizer_t *t, min_document_t *doc) {
    int start = t->pos;
    while (!at_end(t) && !starts_with(t, "</style")) {
        consume(t);
    }
    int len = t->pos - start;
    int already = strlen(doc->css_source);
    if (already + len < (int)sizeof(doc->css_source) - 1) {
        strncat(doc->css_source, t->src + start, len);
        doc->css_source[already + len] = 0;
    }
    skip_until(t, ">");
}

static void parse_children(tokenizer_t *t, min_node_t *parent, min_document_t *doc);

static void parse_node(tokenizer_t *t, min_node_t *parent, min_document_t *doc) {
    skip_whitespace(t);
    if (at_end(t)) return;

    /* Comment <!-- ... --> */
    if (starts_with(t, "<!--")) {
        skip_until(t, "-->");
        return;
    }

    /* DOCTYPE */
    if (starts_with(t, "<!")) {
        skip_until(t, ">");
        return;
    }

    /* Closing tag — stop recursing */
    if (peek(t) == '<' && t->pos+1 < t->len && t->src[t->pos+1] == '/') {
        return;
    }

    /* Opening tag */
    if (peek(t) == '<') {
        min_node_t *node = alloc_node(doc);
        if (!node) return;
        node->parent = parent;

        bool self_close = parse_open_tag(t, node);

        /* special: <script> skip content */
        if (strcmp(node->tag, "script") == 0) {
            skip_until(t, "</script>");
            return;
        }

        /* special: <style> collect CSS */
        if (strcmp(node->tag, "style") == 0) {
            collect_style(t, doc);
            return;
        }

        /* Attach to parent */
        if (parent->child_count < MIN_MAX_CHILDREN)
            parent->children[parent->child_count++] = node;

        /* Detect document sections */
        if (strcmp(node->tag, "head") == 0) doc->head = node;
        if (strcmp(node->tag, "body") == 0) doc->body = node;

        if (!self_close && !is_void_element(node->tag)) {
            parse_children(t, node, doc);
            /* consume </tag> */
            if (starts_with(t, "</")) {
                skip_until(t, ">");
            }
        }
        return;
    }

    /* Text node */
    {
        min_node_t *node = alloc_node(doc);
        if (!node) return;
        node->type   = MIN_NODE_TEXT;
        node->parent = parent;

        int i = 0;
        while (!at_end(t) && peek(t) != '<' && i < MIN_MAX_TEXT_LEN-1) {
            char c = consume(t);
            /* basic entity decode */
            if (c == '&') {
                char ent[16] = {0};
                int ei = 0;
                while (!at_end(t) && peek(t) != ';' && ei < 15)
                    ent[ei++] = consume(t);
                if (peek(t) == ';') consume(t);
                if (strcmp(ent,"amp")==0)  { node->text[i++] = '&'; }
                else if (strcmp(ent,"lt")==0)   { node->text[i++] = '<'; }
                else if (strcmp(ent,"gt")==0)   { node->text[i++] = '>'; }
                else if (strcmp(ent,"nbsp")==0) { node->text[i++] = ' '; }
                else if (strcmp(ent,"quot")==0) { node->text[i++] = '"'; }
                else if (strcmp(ent,"apos")==0) { node->text[i++] = '\''; }
                else { node->text[i++] = '?'; }
            } else {
                node->text[i++] = c;
            }
        }
        node->text[i] = 0;

        /* skip pure-whitespace text nodes */
        bool only_ws = true;
        for (int j = 0; j < i; j++) if (!isspace((unsigned char)node->text[j])) { only_ws = false; break; }
        if (only_ws) return;

        if (parent->child_count < MIN_MAX_CHILDREN)
            parent->children[parent->child_count++] = node;
    }
}

static void parse_children(tokenizer_t *t, min_node_t *parent, min_document_t *doc) {
    while (!at_end(t)) {
        skip_whitespace(t);
        if (at_end(t)) break;
        /* closing tag for parent */
        if (peek(t) == '<' && t->pos+1 < t->len && t->src[t->pos+1] == '/') break;
        parse_node(t, parent, doc);
    }
}

/* ─── public API ──────────────────────────────────────────────────────────── */

min_document_t *min_html_parse(const char *html) {
    min_document_t *doc = calloc(1, sizeof(min_document_t));
    if (!doc) return NULL;

    /* Create synthetic root */
    doc->root = alloc_node(doc);
    strcpy(doc->root->tag, "#document");
    doc->root->type = MIN_NODE_ELEMENT;

    /* Default body/head in case HTML is fragment */
    min_node_t *body_default = alloc_node(doc);
    strcpy(body_default->tag, "body");
    body_default->type = MIN_NODE_ELEMENT;
    body_default->parent = doc->root;
    doc->root->children[doc->root->child_count++] = body_default;
    doc->body = body_default;

    tokenizer_t t = { html, 0, (int)strlen(html) };
    parse_children(&t, doc->root, doc);

    /* If body was found during parsing, use it */
    if (doc->body == body_default && doc->root->child_count > 1) {
        /* Find real body */
        for (int i = 0; i < doc->root->child_count; i++) {
            if (strcmp(doc->root->children[i]->tag, "html") == 0) {
                min_node_t *html_node = doc->root->children[i];
                for (int j = 0; j < html_node->child_count; j++) {
                    if (strcmp(html_node->children[j]->tag, "body") == 0)
                        doc->body = html_node->children[j];
                    if (strcmp(html_node->children[j]->tag, "head") == 0)
                        doc->head = html_node->children[j];
                }
            }
        }
    }

    return doc;
}

void min_html_free(min_document_t *doc) {
    free(doc);
}

const char *min_node_attr(const min_node_t *node, const char *key) {
    for (int i = 0; i < node->attr_count; i++)
        if (strcmp(node->attrs[i].key, key) == 0)
            return node->attrs[i].value;
    return NULL;
}

min_node_t *min_node_find_by_tag(min_node_t *root, const char *tag) {
    if (!root) return NULL;
    if (root->type == MIN_NODE_ELEMENT && strcmp(root->tag, tag) == 0)
        return root;
    for (int i = 0; i < root->child_count; i++) {
        min_node_t *found = min_node_find_by_tag(root->children[i], tag);
        if (found) return found;
    }
    return NULL;
}

void min_html_dump(const min_node_t *node, int depth) {
    for (int i = 0; i < depth; i++) printf("  ");
    if (node->type == MIN_NODE_TEXT)
        printf("TEXT: \"%s\"\n", node->text);
    else {
        printf("<%s", node->tag);
        for (int i = 0; i < node->attr_count; i++)
            printf(" %s=\"%s\"", node->attrs[i].key, node->attrs[i].value);
        printf(">\n");
        for (int i = 0; i < node->child_count; i++)
            min_html_dump(node->children[i], depth + 1);
    }
}
