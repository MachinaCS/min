#include "min_webview.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ─── SPV loader ──────────────────────────────────────────────────────────── */
/*
 * Shadery są kompilowane offline przez glslc (patrz Makefile / compile_shaders).
 * Ścieżki domyślne względem katalogu roboczego (obok min.exe).
 */

static VkShaderModule load_spv(VkDevice dev, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "[webview] cannot open shader: %s\n"
                        "  Run: make shaders\n", path);
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    uint32_t *code = malloc(size);
    fread(code, 1, size, f);
    fclose(f);

    VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = (size_t)size;
    ci.pCode    = code;

    VkShaderModule mod;
    if (vkCreateShaderModule(dev, &ci, NULL, &mod) != VK_SUCCESS) {
        fprintf(stderr, "[webview] vkCreateShaderModule failed: %s\n", path);
        free(code);
        exit(1);
    }
    free(code);
    return mod;
}

/* ─── helpers ─────────────────────────────────────────────────────────────── */

static void vk_check_wv(VkResult r, const char *msg) {
    if (r != VK_SUCCESS) { fprintf(stderr,"[webview] %s (%d)\n",msg,r); exit(1); }
}

static uint32_t find_memory_type(VkPhysicalDevice pd, uint32_t filter,
                                  VkMemoryPropertyFlags flags) {
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
        if ((filter & (1u<<i)) && (mp.memoryTypes[i].propertyFlags & flags) == flags)
            return i;
    fprintf(stderr,"[webview] no suitable memory type\n"); exit(1);
}

static void create_buffer(min_webview_t *wv,
                           VkDeviceSize size, VkBufferUsageFlags usage,
                           VkMemoryPropertyFlags props,
                           VkBuffer *buf, VkDeviceMemory *mem) {
    VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size        = size;
    bi.usage       = usage;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vk_check_wv(vkCreateBuffer(wv->renderer->device, &bi, NULL, buf), "create buffer");

    VkMemoryRequirements mr;
    vkGetBufferMemoryRequirements(wv->renderer->device, *buf, &mr);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize  = mr.size;
    ai.memoryTypeIndex = find_memory_type(wv->renderer->physical_device,
                                           mr.memoryTypeBits, props);
    vk_check_wv(vkAllocateMemory(wv->renderer->device, &ai, NULL, mem), "alloc buffer");
    vkBindBufferMemory(wv->renderer->device, *buf, *mem, 0);
}

/* ─── texture creation ────────────────────────────────────────────────────── */

static void create_texture(min_webview_t *wv) {
    VkDevice dev = wv->renderer->device;
    int      w   = wv->width;
    int      h   = wv->height;

    VkImageCreateInfo ici = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ici.imageType     = VK_IMAGE_TYPE_2D;
    ici.format        = VK_FORMAT_R8G8B8A8_SRGB;
    ici.extent        = (VkExtent3D){w, h, 1};
    ici.mipLevels     = 1;
    ici.arrayLayers   = 1;
    ici.samples       = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling        = VK_IMAGE_TILING_OPTIMAL;
    ici.usage         = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ici.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    vk_check_wv(vkCreateImage(dev, &ici, NULL, &wv->texture_image), "create image");

    VkMemoryRequirements mr;
    vkGetImageMemoryRequirements(dev, wv->texture_image, &mr);
    VkMemoryAllocateInfo mai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    mai.allocationSize  = mr.size;
    mai.memoryTypeIndex = find_memory_type(wv->renderer->physical_device,
                                            mr.memoryTypeBits,
                                            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    vk_check_wv(vkAllocateMemory(dev, &mai, NULL, &wv->texture_memory), "alloc image");
    vkBindImageMemory(dev, wv->texture_image, wv->texture_memory, 0);

    /* Image view */
    VkImageViewCreateInfo vci = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vci.image    = wv->texture_image;
    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vci.format   = VK_FORMAT_R8G8B8A8_SRGB;
    vci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    vci.subresourceRange.levelCount = 1;
    vci.subresourceRange.layerCount = 1;
    vk_check_wv(vkCreateImageView(dev, &vci, NULL, &wv->texture_view), "image view");

    /* Sampler */
    VkSamplerCreateInfo sci = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sci.magFilter    = VK_FILTER_NEAREST;
    sci.minFilter    = VK_FILTER_NEAREST;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    vk_check_wv(vkCreateSampler(dev, &sci, NULL, &wv->sampler), "sampler");

    /* Staging buffer */
    create_buffer(wv, (VkDeviceSize)w*h*4,
                  VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  &wv->staging_buffer, &wv->staging_memory);
}

/* ─── descriptor set ──────────────────────────────────────────────────────── */

static void create_descriptor(min_webview_t *wv) {
    VkDevice dev = wv->renderer->device;

    VkDescriptorSetLayoutBinding binding = {0};
    binding.binding         = 0;
    binding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo dlci = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    dlci.bindingCount = 1;
    dlci.pBindings    = &binding;
    vk_check_wv(vkCreateDescriptorSetLayout(dev, &dlci, NULL, &wv->desc_set_layout),
                "desc layout");

    VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1};
    VkDescriptorPoolCreateInfo dpci = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpci.maxSets       = 1;
    dpci.poolSizeCount = 1;
    dpci.pPoolSizes    = &ps;
    vk_check_wv(vkCreateDescriptorPool(dev, &dpci, NULL, &wv->desc_pool), "desc pool");

    VkDescriptorSetAllocateInfo dsai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dsai.descriptorPool     = wv->desc_pool;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts        = &wv->desc_set_layout;
    vk_check_wv(vkAllocateDescriptorSets(dev, &dsai, &wv->desc_set), "desc set");

    VkDescriptorImageInfo dii = {0};
    dii.sampler     = wv->sampler;
    dii.imageView   = wv->texture_view;
    dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkWriteDescriptorSet wr = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    wr.dstSet          = wv->desc_set;
    wr.dstBinding      = 0;
    wr.descriptorCount = 1;
    wr.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    wr.pImageInfo      = &dii;
    vkUpdateDescriptorSets(dev, 1, &wr, 0, NULL);
}

/* ─── pipeline ────────────────────────────────────────────────────────────── */

static void create_pipeline(min_webview_t *wv) {
    VkDevice dev = wv->renderer->device;

    VkShaderModule vert = load_spv(dev, "source/webview.vert.spv");
    VkShaderModule frag = load_spv(dev, "source/webview.frag.spv");

    VkPipelineShaderStageCreateInfo stages[2] = {0};
    stages[0].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage  = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName  = "main";
    stages[1].sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName  = "main";

    /* Vertex layout: vec2 pos, vec2 uv */
    VkVertexInputBindingDescription vbd = {0, 4*sizeof(float), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription vad[2] = {
        {0, 0, VK_FORMAT_R32G32_SFLOAT, 0},
        {1, 0, VK_FORMAT_R32G32_SFLOAT, 2*sizeof(float)},
    };
    VkPipelineVertexInputStateCreateInfo vis = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vis.vertexBindingDescriptionCount   = 1;
    vis.pVertexBindingDescriptions      = &vbd;
    vis.vertexAttributeDescriptionCount = 2;
    vis.pVertexAttributeDescriptions    = vad;

    VkPipelineInputAssemblyStateCreateInfo ias = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ias.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    /* Dynamic viewport + scissor — nie trzeba przebudowywać pipeline przy resize */
    VkPipelineViewportStateCreateInfo vps = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = 1;
    vps.scissorCount  = 1;

    VkDynamicState dynamic_states[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
    };
    VkPipelineDynamicStateCreateInfo dyn = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dyn.dynamicStateCount = 2;
    dyn.pDynamicStates    = dynamic_states;

    VkPipelineRasterizationStateCreateInfo rast = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rast.polygonMode = VK_POLYGON_MODE_FILL;
    rast.cullMode    = VK_CULL_MODE_NONE;
    rast.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState cba = {0};
    cba.colorWriteMask      = 0xF;
    cba.blendEnable         = VK_TRUE;
    cba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    cba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    cba.colorBlendOp        = VK_BLEND_OP_ADD;
    cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    cba.alphaBlendOp        = VK_BLEND_OP_ADD;
    VkPipelineColorBlendStateCreateInfo cbs = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cbs.attachmentCount = 1;
    cbs.pAttachments    = &cba;

    VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1;
    pli.pSetLayouts    = &wv->desc_set_layout;
    vk_check_wv(vkCreatePipelineLayout(dev, &pli, NULL, &wv->pipeline_layout),
                "pipeline layout");

    VkGraphicsPipelineCreateInfo gpi = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gpi.stageCount          = 2;
    gpi.pStages             = stages;
    gpi.pVertexInputState   = &vis;
    gpi.pInputAssemblyState = &ias;
    gpi.pViewportState      = &vps;
    gpi.pRasterizationState = &rast;
    gpi.pMultisampleState   = &ms;
    gpi.pColorBlendState    = &cbs;
    gpi.pDynamicState       = &dyn;   /* ← dynamic viewport/scissor */
    gpi.layout              = wv->pipeline_layout;
    gpi.renderPass          = wv->renderer->render_pass;
    gpi.subpass             = 0;
    vk_check_wv(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gpi, NULL,
                                           &wv->pipeline), "pipeline");

    vkDestroyShaderModule(dev, vert, NULL);
    vkDestroyShaderModule(dev, frag, NULL);
}

/* ─── vertex buffer (textured quad) ──────────────────────────────────────── */

static void create_quad(min_webview_t *wv) {
    float sw = (float)wv->renderer->swapchain_extent.width;
    float sh = (float)wv->renderer->swapchain_extent.height;
    float x0 = (wv->x              / sw) * 2.0f - 1.0f;
    float y0 = (wv->y              / sh) * 2.0f - 1.0f;
    float x1 = ((wv->x + wv->width)  / sw) * 2.0f - 1.0f;
    float y1 = ((wv->y + wv->height) / sh) * 2.0f - 1.0f;

    float verts[] = {
        x0, y0,  0.0f, 0.0f,
        x1, y0,  1.0f, 0.0f,
        x1, y1,  1.0f, 1.0f,
        x0, y1,  0.0f, 1.0f,
    };
    uint16_t idx[] = { 0,1,2, 2,3,0 };

    create_buffer(wv, sizeof(verts),
                  VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  &wv->vertex_buffer, &wv->vertex_memory);
    void *data;
    vkMapMemory(wv->renderer->device, wv->vertex_memory, 0, sizeof(verts), 0, &data);
    memcpy(data, verts, sizeof(verts));
    vkUnmapMemory(wv->renderer->device, wv->vertex_memory);

    create_buffer(wv, sizeof(idx),
                  VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  &wv->index_buffer, &wv->index_memory);
    vkMapMemory(wv->renderer->device, wv->index_memory, 0, sizeof(idx), 0, &data);
    memcpy(data, idx, sizeof(idx));
    vkUnmapMemory(wv->renderer->device, wv->index_memory);
}

/* ─── one-shot commands ───────────────────────────────────────────────────── */

static VkCommandBuffer begin_single_cmd(min_webview_t *wv) {
    VkCommandBufferAllocateInfo ai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool        = wv->renderer->command_pool;
    ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;
    VkCommandBuffer cmd;
    vkAllocateCommandBuffers(wv->renderer->device, &ai, &cmd);
    VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &bi);
    return cmd;
}

static void end_single_cmd(min_webview_t *wv, VkCommandBuffer cmd) {
    vkEndCommandBuffer(cmd);
    VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers    = &cmd;
    vkQueueSubmit(wv->renderer->graphics_queue, 1, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(wv->renderer->graphics_queue);
    vkFreeCommandBuffers(wv->renderer->device, wv->renderer->command_pool, 1, &cmd);
}

static void transition_image(VkCommandBuffer cmd, VkImage img,
                              VkImageLayout from, VkImageLayout to) {
    VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.oldLayout           = from;
    b.newLayout           = to;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image               = img;
    b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    b.subresourceRange.levelCount = 1;
    b.subresourceRange.layerCount = 1;

    VkPipelineStageFlags src_stage, dst_stage;
    if (from == VK_IMAGE_LAYOUT_UNDEFINED &&
        to   == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        b.srcAccessMask = 0;
        b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        src_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        dst_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    } else {
        b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        src_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        dst_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    }
    vkCmdPipelineBarrier(cmd, src_stage, dst_stage, 0, 0,NULL,0,NULL, 1, &b);
}

/* ─── public API ──────────────────────────────────────────────────────────── */

min_webview_t *min_webview_create(min_renderer_t *renderer,
                                   int x, int y, int width, int height) {
    min_webview_t *wv = calloc(1, sizeof(min_webview_t));
    wv->renderer = renderer;
    wv->x = x; wv->y = y;
    wv->width = width; wv->height = height;

    create_texture(wv);
    create_descriptor(wv);
    create_pipeline(wv);
    create_quad(wv);

    return wv;
}

void min_webview_load_html(min_webview_t *wv, const char *html) {
    if (wv->doc)    min_html_free(wv->doc);
    if (wv->layout) min_layout_free(wv->layout);
    if (wv->canvas) min_canvas_destroy(wv->canvas);

    wv->doc    = min_html_parse(html);
    wv->layout = min_layout_build(wv->doc, wv->width, wv->height);
    wv->canvas = min_canvas_create(wv->width, wv->height);
    min_canvas_render(wv->canvas, wv->layout, wv->doc);
    wv->dirty  = 1;
}

void min_webview_load_file(min_webview_t *wv, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr,"[webview] cannot open %s\n", path); return; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(sz + 1);
    fread(buf, 1, sz, f);
    fclose(f);
    buf[sz] = 0;
    min_webview_load_html(wv, buf);
    free(buf);
}

void min_webview_upload(min_webview_t *wv) {
    if (!wv->dirty || !wv->canvas) return;

    VkDevice dev = wv->renderer->device;
    int w = wv->width, h = wv->height;

    void *data;
    vkMapMemory(dev, wv->staging_memory, 0, (VkDeviceSize)w*h*4, 0, &data);
    memcpy(data, wv->canvas->pixels, w*h*4);
    vkUnmapMemory(dev, wv->staging_memory);

    VkCommandBuffer cmd = begin_single_cmd(wv);

    transition_image(cmd, wv->texture_image,
                     VK_IMAGE_LAYOUT_UNDEFINED,
                     VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

    VkBufferImageCopy region = {0};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent = (VkExtent3D){w, h, 1};
    vkCmdCopyBufferToImage(cmd, wv->staging_buffer, wv->texture_image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    transition_image(cmd, wv->texture_image,
                     VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    end_single_cmd(wv, cmd);
    wv->dirty = 0;
}

void min_webview_draw(min_webview_t *wv, VkCommandBuffer cmd) {
    /* Ustaw viewport i scissor dynamicznie (poprawne po resize) */
    VkViewport vp = {
        0, 0,
        (float)wv->renderer->swapchain_extent.width,
        (float)wv->renderer->swapchain_extent.height,
        0.0f, 1.0f
    };
    VkRect2D scissor = {{0, 0}, wv->renderer->swapchain_extent};
    vkCmdSetViewport(cmd, 0, 1, &vp);
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, wv->pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                             wv->pipeline_layout, 0, 1, &wv->desc_set, 0, NULL);
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &wv->vertex_buffer, &offset);
    vkCmdBindIndexBuffer(cmd, wv->index_buffer, 0, VK_INDEX_TYPE_UINT16);
    vkCmdDrawIndexed(cmd, 6, 1, 0, 0, 0);
}

void min_webview_resize(min_webview_t *wv, int width, int height) {
    if (wv->width == width && wv->height == height) return;

    VkDevice dev = wv->renderer->device;
    vkDeviceWaitIdle(dev);

    wv->width  = width;
    wv->height = height;

    /* ── Zniszcz zasoby zależne od rozmiaru ── */

    /* Staging + texture */
    vkDestroyBuffer(dev, wv->staging_buffer, NULL);
    vkFreeMemory(dev,    wv->staging_memory, NULL);
    vkDestroySampler(dev,   wv->sampler, NULL);
    vkDestroyImageView(dev, wv->texture_view, NULL);
    vkDestroyImage(dev,     wv->texture_image, NULL);
    vkFreeMemory(dev,       wv->texture_memory, NULL);

    /* Quad vertex buffer (NDC coords zależą od rozmiaru swapchaina) */
    vkDestroyBuffer(dev, wv->vertex_buffer, NULL);
    vkFreeMemory(dev,    wv->vertex_memory, NULL);
    vkDestroyBuffer(dev, wv->index_buffer, NULL);
    vkFreeMemory(dev,    wv->index_memory, NULL);

    /* Pipeline (viewport hardkodowany na stary rozmiar) */
    vkDestroyPipeline(dev,       wv->pipeline, NULL);
    vkDestroyPipelineLayout(dev, wv->pipeline_layout, NULL);

    /* Descriptor set (trzyma stary image view) */
    vkDestroyDescriptorPool(dev, wv->desc_pool, NULL);
    /* desc_set_layout można reużyć — nie zależy od rozmiaru */

    /* ── Odtwórz ── */
    create_texture(wv);
    create_descriptor(wv);
    create_pipeline(wv);
    create_quad(wv);

    /* Re-layout i re-render HTML przy nowym rozmiarze */
    if (wv->doc) {
        if (wv->layout) min_layout_free(wv->layout);
        if (wv->canvas) min_canvas_destroy(wv->canvas);

        wv->layout = min_layout_build(wv->doc, wv->width, wv->height);
        wv->canvas = min_canvas_create(wv->width, wv->height);
        min_canvas_render(wv->canvas, wv->layout, wv->doc);
        wv->dirty = 1;
    }
}

void min_webview_destroy(min_webview_t *wv) {
    VkDevice dev = wv->renderer->device;
    vkDeviceWaitIdle(dev);

    if (wv->doc)    min_html_free(wv->doc);
    if (wv->layout) min_layout_free(wv->layout);
    if (wv->canvas) min_canvas_destroy(wv->canvas);

    vkDestroyBuffer(dev, wv->staging_buffer, NULL);
    vkFreeMemory(dev,    wv->staging_memory, NULL);
    vkDestroyBuffer(dev, wv->vertex_buffer, NULL);
    vkFreeMemory(dev,    wv->vertex_memory, NULL);
    vkDestroyBuffer(dev, wv->index_buffer, NULL);
    vkFreeMemory(dev,    wv->index_memory, NULL);
    vkDestroyPipeline(dev,       wv->pipeline, NULL);
    vkDestroyPipelineLayout(dev, wv->pipeline_layout, NULL);
    vkDestroyDescriptorPool(dev, wv->desc_pool, NULL);
    vkDestroyDescriptorSetLayout(dev, wv->desc_set_layout, NULL);
    vkDestroySampler(dev,    wv->sampler, NULL);
    vkDestroyImageView(dev,  wv->texture_view, NULL);
    vkDestroyImage(dev,      wv->texture_image, NULL);
    vkFreeMemory(dev,        wv->texture_memory, NULL);

    free(wv);
}
