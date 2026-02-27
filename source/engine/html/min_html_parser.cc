#include "min_html_parser.h"

#include <stdio.h>

int main()
{
    min_computed_style_t style;

    style.color = {255, 0, 0, 255}; // Red
    style.opacity = 0.5f;
    style.text_align = MIN_TEXT_ALIGN_LEFT;
    style.background_color = {0, 255, 0, 255}; // Green
    style.font_size = 16.0f;
    style.font_style = MIN_FONT_STYLE_ITALIC;
    style.font_weight = 700; // Bold
    style.display = MIN_DISPLAY_BLOCK;
    style.flex_wrap = MIN_FLEX_WRAP_WRAP;
    style.flex_direction = MIN_FLEX_DIRECTION_ROW;
    style.margin = {10, 15, 10, 15};
    style.padding = {5, 10, 5, 10};
    style.border_color = {0, 0, 255, 255}; // Blue
    style.border_width = 2;
    style.border_style = MIN_BORDER_STYLE_SOLID;

    printf("Color: rgba(%u, %u, %u, %u)\n", style.color.r, style.color.g, style.color.b, style.color.a);
    printf("Opacity: %.2f\n", style.opacity);
    printf("Text Align: %d\n", style.text_align);
    printf("Background Color: rgba(%u, %u, %u, %u)\n", style.background_color.r, style.background_color.g, style.background_color.b, style.background_color.a);
    printf("Font Size: %.2fpx\n", style.font_size);
    printf("Font Style: %d\n", style.font_style);
    printf("Font Weight: %d\n", style.font_weight);
    printf("Display: %d\n", style.display);
    printf("Flex Wrap: %d\n", style.flex_wrap);
    printf("Flex Direction: %d\n", style.flex_direction);
    printf("Margin: top=%d, right=%d, bottom=%d, left=%d\n", style.margin.top, style.margin.right, style.margin.bottom, style.margin.left);
    printf("Padding: top=%d, right=%d, bottom=%d, left=%d\n", style.padding.top, style.padding.right, style.padding.bottom, style.padding.left);
    printf("Border Color: rgba(%u, %u, %u, %u)\n", style.border_color.r, style.border_color.g, style.border_color.b, style.border_color.a);
    printf("Border Width: %dpx\n", style.border_width);
    printf("Border Style: %d\n", style.border_style);

    return 0;
}