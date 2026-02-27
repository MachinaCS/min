#ifndef _MIN_CSS_PARSER_H
#define _MIN_CSS_PARSER_H

#include "min_html_parser.h"

/* ─── Apply CSS to DOM tree ───────────────────────────────────────────────── */

/*
 * Parses stylesheet text and applies computed styles to all nodes.
 * Also applies inline style="" attributes.
 * Inheritance is applied automatically (color, font-size etc. cascade down).
 */
void min_css_apply(min_document_t *doc);

/* Parse a single CSS declaration block (e.g. inline style value) into a style */
void min_css_parse_declarations(const char *css, min_style_t *style);

/* Parse a color string: "#rgb", "#rrggbb", "rgb(r,g,b)", named colors */
min_color_t min_css_parse_color(const char *s);

/* Parse a length value, returns pixels. pct_base used for percentage values. */
int min_css_parse_length(const char *s, int pct_base);

#endif /* _MIN_CSS_PARSER_H */
