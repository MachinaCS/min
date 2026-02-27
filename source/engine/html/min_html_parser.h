#ifndef __MIN_HTML_PARSER_H
#define __MIN_HTML_PARSER_H

/**
 * min_opacity_t: float `opacity` (0.0 - 1.0)
 */
typedef float min_opacity_t;

/**
 * min_color_t:
 * - r: red (0-255)
 * - g: green (0-255)
 * - b: blue (0-255)
 * - a: alpha (0-255, 255 = fully opaque)
 */
typedef struct __min_color
{
    unsigned int r = 0, // red
        g = 0,          // green
        b = 0,          // blue
        a = 255;        // alpha
} min_color_t;

/**
 * min_margin_t:
 * - top: margin-top
 * - right: margin-right
 * - bottom: margin-bottom
 * - left: margin-left
 */
typedef struct __min_margin
{
    int top = 0,
        right = 0,
        bottom = 0,
        left = 0;
} min_margin_t;

/**
 * min_padding_t:
 * - top: padding-top
 * - right: padding-right
 * - bottom: padding-bottom
 * - left: padding-left
 */
typedef struct __min_padding
{
    int top = 0,
        right = 0,
        bottom = 0,
        left = 0;
} min_padding_t;

/**
 * min_display_e:
 * - MIN_DISPLAY_BLOCK - `display: block`
 * - MIN_DISPLAY_BLOCK_RUBY - `display: block ruby`
 * - MIN_DISPLAY_CONTENTS - `display: contents`
 * - MIN_DISPLAY_FLEX - `display: flex`
 * - MIN_DISPLAY_FLOW_ROOT - `display: flow-root`
 * - MIN_DISPLAY_FLOW_ROOT_LIST_ITEM - `display: flow-root list-item`
 * - MIN_DISPLAY_GRID - `display: grid`
 * - MIN_DISPLAY_INHERIT - `display: inherit`
 * - MIN_DISPLAY_INITIAL - `display: initial`
 * - MIN_DISPLAY_INLINE - `display: inline`
 * - MIN_DISPLAY_INLINE_FLOW_ROOT_LIST_ITEM - `display: inline flow-root list-item`
 * - MIN_DISPLAY_INLINE_LIST_ITEM - `display: inline list-item`
 * - MIN_DISPLAY_INLINE_BLOCK - `display: inline-block`
 * - MIN_DISPLAY_INLINE_FLEX - `display: inline-flex`
 * - MIN_DISPLAY_INLINE_GRID - `display: inline-grid`
 * - MIN_DISPLAY_INLINE_TABLE - `display: inline-table`
 * - MIN_DISPLAY_LIST_ITEM - `display: list-item`
 * - MIN_DISPLAY_NONE - `display: none`
 * - MIN_DISPLAY_REVERT - `display: revert`
 * - MIN_DISPLAY_REVERT_LAYER - `display: revert-layer`
 * - MIN_DISPLAY_RUBY - `display: ruby`
 * - MIN_DISPLAY_RUBY_BASE - `display: ruby-base`
 * - MIN_DISPLAY_RUBY_BASE_CONTAINER - `display: ruby-base-container`
 * - MIN_DISPLAY_RUBY_TEXT - `display: ruby-text`
 * - MIN_DISPLAY_RUBY_TEXT_CONTAINER - `display: ruby-text-container`
 * - MIN_DISPLAY_TABLE - `display: table`
 * - MIN_DISPLAY_TABLE_CAPTION - `display: table-caption`
 * - MIN_DISPLAY_TABLE_CELL - `display: table-cell`
 * - MIN_DISPLAY_TABLE_COLUMN - `display: table-column`
 * - MIN_DISPLAY_TABLE_COLUMN_GROUP - `display: table-column-group`
 * - MIN_DISPLAY_TABLE_FOOTER_GROUP - `display: table-footer-group`
 * - MIN_DISPLAY_TABLE_HEADER_GROUP - `display: table-header-group`
 * - MIN_DISPLAY_TABLE_ROW - `display: table-row`
 * - MIN_DISPLAY_TABLE_ROW_GROUP - `display: table-row-group`
 * - MIN_DISPLAY_UNSET - `display: unset`
 */
typedef enum _min_display
{
    MIN_DISPLAY_BLOCK,
    MIN_DISPLAY_BLOCK_RUBY,
    MIN_DISPLAY_CONTENTS,
    MIN_DISPLAY_FLEX,
    MIN_DISPLAY_FLOW_ROOT,
    MIN_DISPLAY_FLOW_ROOT_LIST_ITEM,
    MIN_DISPLAY_GRID,
    MIN_DISPLAY_INHERIT,
    MIN_DISPLAY_INITIAL,
    MIN_DISPLAY_INLINE,
    MIN_DISPLAY_INLINE_FLOW_ROOT_LIST_ITEM,
    MIN_DISPLAY_INLINE_LIST_ITEM,
    MIN_DISPLAY_INLINE_BLOCK,
    MIN_DISPLAY_INLINE_FLEX,
    MIN_DISPLAY_INLINE_GRID,
    MIN_DISPLAY_INLINE_TABLE,
    MIN_DISPLAY_LIST_ITEM,
    MIN_DISPLAY_NONE,
    MIN_DISPLAY_REVERT,
    MIN_DISPLAY_REVERT_LAYER,
    MIN_DISPLAY_RUBY,
    MIN_DISPLAY_RUBY_BASE,
    MIN_DISPLAY_RUBY_BASE_CONTAINER,
    MIN_DISPLAY_RUBY_TEXT,
    MIN_DISPLAY_RUBY_TEXT_CONTAINER,
    MIN_DISPLAY_TABLE,
    MIN_DISPLAY_TABLE_CAPTION,
    MIN_DISPLAY_TABLE_CELL,
    MIN_DISPLAY_TABLE_COLUMN,
    MIN_DISPLAY_TABLE_COLUMN_GROUP,
    MIN_DISPLAY_TABLE_FOOTER_GROUP,
    MIN_DISPLAY_TABLE_HEADER_GROUP,
    MIN_DISPLAY_TABLE_ROW,
    MIN_DISPLAY_TABLE_ROW_GROUP,
    MIN_DISPLAY_UNSET,
} min_display_e;

/**
 * min_flex_wrap_e:
 * - MIN_FLEX_WRAP_INHERIT - `flex-wrap: inherit`
 * - MIN_FLEX_WRAP_INITIAL - `flex-wrap: initial`
 * - MIN_FLEX_WRAP_NOWRAP - `flex-wrap: nowrap`
 * - MIN_FLEX_WRAP_REVERT - `flex-wrap: revert`
 * - MIN_FLEX_WRAP_REVERT_LAYER - `flex-wrap: revert-layer`
 * - MIN_FLEX_WRAP_UNSET - `flex-wrap: unset`
 * - MIN_FLEX_WRAP_WRAP - `flex-wrap: wrap`
 * - MIN_FLEX_WRAP_WRAP_REVERSE - `flex-wrap: wrap-reverse`
 */
typedef enum __min_flex_wrap
{
    MIN_FLEX_WRAP_INHERIT,
    MIN_FLEX_WRAP_INITIAL,
    MIN_FLEX_WRAP_NOWRAP,
    MIN_FLEX_WRAP_REVERT,
    MIN_FLEX_WRAP_REVERT_LAYER,
    MIN_FLEX_WRAP_UNSET,
    MIN_FLEX_WRAP_WRAP,
    MIN_FLEX_WRAP_WRAP_REVERSE,
} min_flex_wrap_e;

/**
 * min_flex_direction_e:
 * - MIN_FLEX_DIRECTION_COLUMN - `flex-direction: column`
 * - MIN_FLEX_DIRECTION_COLUMN_REVERSE - `flex-direction: column-reverse`
 * - MIN_FLEX_DIRECTION_INHERIT - `flex-direction: inherit`
 * - MIN_FLEX_DIRECTION_INITIAL - `flex-direction: initial`
 * - MIN_FLEX_DIRECTION_REVERT - `flex-direction: revert`
 * - MIN_FLEX_DIRECTION_REVERT_LAYER - `flex-direction: revert-layer`
 * - MIN_FLEX_DIRECTION_ROW - `flex-direction: row`
 * - MIN_FLEX_DIRECTION_ROW_REVERSE - `flex-direction: row-reverse`
 * - MIN_FLEX_DIRECTION_UNSET - `flex-direction: unset`
 */
typedef enum __min_flex_direction
{
    MIN_FLEX_DIRECTION_COLUMN,
    MIN_FLEX_DIRECTION_COLUMN_REVERSE,
    MIN_FLEX_DIRECTION_INHERIT,
    MIN_FLEX_DIRECTION_INITIAL,
    MIN_FLEX_DIRECTION_REVERT,
    MIN_FLEX_DIRECTION_REVERT_LAYER,
    MIN_FLEX_DIRECTION_ROW,
    MIN_FLEX_DIRECTION_ROW_REVERSE,
    MIN_FLEX_DIRECTION_UNSET,
} min_flex_direction_e;

/**
 * min_text_align_e:
 * - MIN_TEXT_ALIGN_CENTER - `text-align: center`
 * - MIN_TEXT_ALIGN_END - `text-align: end`
 * - MIN_TEXT_ALIGN_INHERIT - `text-align: inherit`
 * - MIN_TEXT_ALIGN_INITIAL - `text-align: initial`
 * - MIN_TEXT_ALIGN_JUSTIFY - `text-align: justify`
 * - MIN_TEXT_ALIGN_LEFT - `text-align: left`
 * - MIN_TEXT_ALIGN_MATCH_PARENT - `text-align: match-parent`
 * - MIN_TEXT_ALIGN_REVERT - `text-align: revert`
 * - MIN_TEXT_ALIGN_REVERT_LAYER - `text-align: revert-layer`
 * - MIN_TEXT_ALIGN_RIGHT - `text-align: right`
 * - MIN_TEXT_ALIGN_START - `text-align: start`
 * - MIN_TEXT_ALIGN_UNSET - `text-align: unset`
 */
typedef enum __min_text_align
{
    MIN_TEXT_ALIGN_CENTER,
    MIN_TEXT_ALIGN_END,
    MIN_TEXT_ALIGN_INHERIT,
    MIN_TEXT_ALIGN_INITIAL,
    MIN_TEXT_ALIGN_JUSTIFY,
    MIN_TEXT_ALIGN_LEFT,
    MIN_TEXT_ALIGN_MATCH_PARENT,
    MIN_TEXT_ALIGN_REVERT,
    MIN_TEXT_ALIGN_REVERT_LAYER,
    MIN_TEXT_ALIGN_RIGHT,
    MIN_TEXT_ALIGN_START,
    MIN_TEXT_ALIGN_UNSET,
} min_text_align_e;

/**
 * min_font_size_t: float `font-size`
 */
typedef float min_font_size_t;

/**
 * min_font_weight_t: unsigned int `font-weight`
 */
typedef unsigned int min_font_weight_t;

/**
 * min_font_weight_e:
 * - MIN_FONT_WEIGHT_BOLD - `font-weight: bold`
 * - MIN_FONT_WEIGHT_BOLDER - `font-weight: bolder`
 * - MIN_FONT_WEIGHT_INITIAL - `font-weight: initial`
 * - MIN_FONT_WEIGHT_INHERIT - `font-weight: inherit`
 * - MIN_FONT_WEIGHT_LIGHTER - `font-weight: lighter`
 * - MIN_FONT_WEIGHT_NORMAL - `font-weight: normal`
 * - MIN_FONT_WEIGHT_REVERT - `font-weight: revert`
 * - MIN_FONT_WEIGHT_REVERT_LAYER - `font-weight: revert-layer`
 * - MIN_FONT_WEIGHT_UNSET - `font-weight: unset`
 * - MIN_FONT_WEIGHT_MIN_THIN - `font-weight: min-thin`
 * - MIN_FONT_WEIGHT_MIN_EXTRA_LIGHT - `font-weight: min-extra-light`
 * - MIN_FONT_WEIGHT_MIN_LIGHT - `font-weight: min-light`
 * - MIN_FONT_WEIGHT_MIN_REGULAR - `font-weight: min-regular`
 * - MIN_FONT_WEIGHT_MIN_MEDIUM - `font-weight: min-medium`
 * - MIN_FONT_WEIGHT_MIN_SEMI_BOLD - `font-weight: min-semi-bold`
 * - MIN_FONT_WEIGHT_MIN_BOLD - `font-weight: min-bold`
 * - MIN_FONT_WEIGHT_MIN_EXTRA_BOLD - `font-weight: min-extra-bold`
 * - MIN_FONT_WEIGHT_MIN_BLACK - `font-weight: min-black`
 */
typedef enum __min_font_weight
{
    MIN_FONT_WEIGHT_BOLD,
    MIN_FONT_WEIGHT_BOLDER,
    MIN_FONT_WEIGHT_INITIAL,
    MIN_FONT_WEIGHT_INHERIT,
    MIN_FONT_WEIGHT_LIGHTER,
    MIN_FONT_WEIGHT_NORMAL,
    MIN_FONT_WEIGHT_REVERT,
    MIN_FONT_WEIGHT_REVERT_LAYER,
    MIN_FONT_WEIGHT_UNSET,

    /* -------------------- */

    MIN_FONT_WEIGHT_MIN_THIN,
    MIN_FONT_WEIGHT_MIN_EXTRA_LIGHT,
    MIN_FONT_WEIGHT_MIN_LIGHT,
    MIN_FONT_WEIGHT_MIN_REGULAR,
    MIN_FONT_WEIGHT_MIN_MEDIUM,
    MIN_FONT_WEIGHT_MIN_SEMI_BOLD,
    MIN_FONT_WEIGHT_MIN_BOLD,
    MIN_FONT_WEIGHT_MIN_EXTRA_BOLD,
    MIN_FONT_WEIGHT_MIN_BLACK,
} min_font_weight_e;

/**
 * min_font_style_e:
 * - MIN_FONT_STYLE_INHERIT - `font-style: inherit`
 * - MIN_FONT_STYLE_INITIAL - `font-style: initial`
 * - MIN_FONT_STYLE_ITALIC - `font-style: italic`
 * - MIN_FONT_STYLE_NORMAL - `font-style: normal`
 * - MIN_FONT_STYLE_OBLIQUE - `font-style: oblique`
 * - MIN_FONT_STYLE_REVERT - `font-style: revert`
 * - MIN_FONT_STYLE_REVERT_LAYER - `font-style: revert-layer`
 * - MIN_FONT_STYLE_UNSET - `font-style: unset`
 */
typedef enum __min_font_style
{
    MIN_FONT_STYLE_INHERIT,
    MIN_FONT_STYLE_INITIAL,
    MIN_FONT_STYLE_ITALIC,
    MIN_FONT_STYLE_NORMAL,
    MIN_FONT_STYLE_OBLIQUE,
    MIN_FONT_STYLE_REVERT,
    MIN_FONT_STYLE_REVERT_LAYER,
    MIN_FONT_STYLE_UNSET,
} min_font_style_e;

/**
 * min_border_width_t: int `border-width`
 */
typedef int min_border_width_t;

/**
 * min_border_style_e:
 * - MIN_BORDER_STYLE_DASHED - `border-style: dashed`
 * - MIN_BORDER_STYLE_DOTTED - `border-style: dotted`
 * - MIN_BORDER_STYLE_DOUBLE - `border-style: double`
 * - MIN_BORDER_STYLE_GROOVE - `border-style: groove`
 * - MIN_BORDER_STYLE_HIDDEN - `border-style: hidden`
 * - MIN_BORDER_STYLE_INHERIT - `border-style: inherit`
 * - MIN_BORDER_STYLE_INITIAL - `border-style: initial`
 * - MIN_BORDER_STYLE_INSET - `border-style: inset`
 * - MIN_BORDER_STYLE_NONE - `border-style: none`
 * - MIN_BORDER_STYLE_OUTSET - `border-style: outset`
 * - MIN_BORDER_STYLE_REVERT - `border-style: revert`
 * - MIN_BORDER_STYLE_REVERT_LAYER - `border-style: revert-layer`
 * - MIN_BORDER_STYLE_RIDGE - `border-style: ridge`
 * - MIN_BORDER_STYLE_SOLID - `border-style: solid`
 * - MIN_BORDER_STYLE_UNSET - `border-style: unset`
 */
typedef enum __min_border_style
{
    MIN_BORDER_STYLE_DASHED,
    MIN_BORDER_STYLE_DOTTED,
    MIN_BORDER_STYLE_DOUBLE,
    MIN_BORDER_STYLE_GROOVE,
    MIN_BORDER_STYLE_HIDDEN,
    MIN_BORDER_STYLE_INHERIT,
    MIN_BORDER_STYLE_INITIAL,
    MIN_BORDER_STYLE_INSET,
    MIN_BORDER_STYLE_NONE,
    MIN_BORDER_STYLE_OUTSET,
    MIN_BORDER_STYLE_REVERT,
    MIN_BORDER_STYLE_REVERT_LAYER,
    MIN_BORDER_STYLE_RIDGE,
    MIN_BORDER_STYLE_SOLID,
    MIN_BORDER_STYLE_UNSET,
} min_border_style_e;

/**
 * min_computed_style_t:
 * - color: text color
 * - background_color: background color
 * - font_size: font size in pixels
 * - font_weight: font weight (normal, bold, etc.)
 * - font_style: font style (normal, italic, oblique)
 * - text_align: text alignment (left, center, right)
 * - display: display type (block, inline, none, etc.)
 * - margin: margin (top, right, bottom, left)
 * - padding: padding (top, right, bottom, left)
 * - border_color: border color
 * - border_width: border width in pixels
 * - border_style: border style (solid, dashed, etc.)
 */
typedef struct __min_computed_style
{
    /*  Color */
    min_color_t color;

    /* Opacity */
    min_opacity_t opacity;

    /* Text */
    min_text_align_e text_align;

    /* Background */
    min_color_t background_color;

    /* Font */
    min_font_size_t font_size;
    min_font_style_e font_style;
    min_font_weight_t font_weight;

    /* Display */
    min_display_e display;

    /* Display - Flex */
    min_flex_wrap_e flex_wrap;
    min_flex_direction_e flex_direction;

    min_margin_t margin;
    min_padding_t padding;

    /* Border */
    min_color_t border_color;
    min_border_width_t border_width;
    min_border_style_e border_style;
} min_computed_style_t;

#endif /* __MIN_HTML_PARSER_H */