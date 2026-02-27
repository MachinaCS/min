#ifndef _MIN_PLATFORM_WIN32_H
#define _MIN_PLATFORM_WIN32_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include <stdint.h>

#define MIN_WINDOW_HINT_RESIZABLE 0x00000001
#define MIN_WINDOW_HINT_BORDERLESS 0x00000002
#define MIN_WINDOW_HINT_TITLEBAR_HIDDEN 0x00000004

typedef struct _min_window {
  uint32_t width;
  uint32_t height;

  uint32_t x;
  uint32_t y;

  char title[256];

  char icon_path[256];

  HWND hwnd;

  bool should_close;

  bool is_titlebar_hidden;
  bool is_borderless;

  bool needs_resize;
} min_window_t;

min_window_t    min_create_window(uint32_t width, uint32_t height, uint32_t x, uint32_t y, const char* title);
void            min_destroy_window(min_window_t* window);
void            min_update_window(min_window_t* window);

int             min_is_should_close(min_window_t* window);

void            min_set_window_title(min_window_t* window, const char* title);
void            min_set_window_size(min_window_t* window, uint32_t width, uint32_t height);
void            min_set_window_position(min_window_t* window, uint32_t x, uint32_t y);
void            min_set_window_icon(min_window_t* window, const char* icon_path);

void            min_set_window_to_center(min_window_t* window);

void            min_set_hint(min_window_t* window, uint32_t hint, int value);

void            min_bind_window(min_window_t* window);

#endif /* _MIN_PLATFORM_WIN32_H */
