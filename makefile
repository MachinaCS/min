CC        = clang
VULKAN_SDK = C:/VulkanSDK/1.4.341.1

INCLUDES = -I$(VULKAN_SDK)/Include -Isource
LIBS = $(VULKAN_SDK)/Lib/vulkan-1.lib -lgdi32 -luser32 -lshell32

CFLAGS   = -Wall -g $(INCLUDES)

# ── źródła ────────────────────────────────────────────────────────────────────
SRCS_PLATFORM  = source/min_platform_win32.c
SRCS_RENDERER  = source/min_renderer_vulkan.c
SRCS_HTML      = source/min_html_parser.c \
                 source/min_css_parser.c  \
                 source/min_layout.c      \
                 source/min_painter.c     \
                 source/min_webview.c

SRCS = main.c \
       $(SRCS_PLATFORM) \
       $(SRCS_RENDERER) \
       $(SRCS_HTML)

OUT  = min.exe

# ── cele ──────────────────────────────────────────────────────────────────────
all: shaders $(OUT)

$(OUT): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(OUT) $(LIBS)

shaders:
	$(VULKAN_SDK)/Bin/glslc.exe source/webview.vert -o source/webview.vert.spv
	$(VULKAN_SDK)/Bin/glslc.exe source/webview.frag -o source/webview.frag.spv

clean:
	del /Q $(OUT) 2>NUL || true

# Szybkie uruchomienie
run: all
	.\$(OUT)
