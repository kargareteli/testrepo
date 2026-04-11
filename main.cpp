#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <limits>
#include <array>
#include <optional>
#include <set>
#include <png.h>
#include <chrono>

const uint32_t WIDTH = 800;
const uint32_t HEIGHT = 600;
const int MAX_FRAMES_IN_FLIGHT = 2;
const std::vector<const char*> validationLayers = {"VK_LAYER_KHRONOS_validation"};
const std::vector<const char*> deviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
#ifdef NDEBUG
const bool enableValidationLayers = false;
#else
const bool enableValidationLayers = true;
#endif

struct Vertex {
    glm::vec3 pos; glm::vec2 texCoord; glm::vec4 color;
    static VkVertexInputBindingDescription getBindingDescription() {
        VkVertexInputBindingDescription b{}; b.binding = 0; b.stride = sizeof(Vertex); b.inputRate = VK_VERTEX_INPUT_RATE_VERTEX; return b;
    }
    static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions() {
        std::array<VkVertexInputAttributeDescription, 3> a{};
        a[0].binding = 0; a[0].location = 0; a[0].format = VK_FORMAT_R32G32B32_SFLOAT; a[0].offset = offsetof(Vertex, pos);
        a[1].binding = 0; a[1].location = 1; a[1].format = VK_FORMAT_R32G32_SFLOAT; a[1].offset = offsetof(Vertex, texCoord);
        a[2].binding = 0; a[2].location = 2; a[2].format = VK_FORMAT_R32G32B32A32_SFLOAT; a[2].offset = offsetof(Vertex, color);
        return a;
    }
};
struct UniformBufferObject { alignas(16) glm::mat4 model; alignas(16) glm::mat4 view; alignas(16) glm::mat4 proj; };
    void createGraphicsPipeline() {
        auto vsc = readFile("shader.vert.spv"); auto fsc = readFile("shader.frag.spv");
        VkShaderModule vsm = createShaderModule(vsc); VkShaderModule fsm = createShaderModule(fsc);
        VkPipelineShaderStageCreateInfo vssi{}; vssi.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; vssi.stage = VK_SHADER_STAGE_VERTEX_BIT; vssi.module = vsm; vssi.pName = "main";
        VkPipelineShaderStageCreateInfo fssi{}; fssi.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; fssi.stage = VK_SHADER_STAGE_FRAGMENT_BIT; fssi.module = fsm; fssi.pName = "main";
        VkPipelineShaderStageCreateInfo ss[] = {vssi, fssi};
        auto bd = Vertex::getBindingDescription(); auto ad = Vertex::getAttributeDescriptions();
        VkPipelineVertexInputStateCreateInfo vivi{}; vivi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO; vivi.vertexBindingDescriptionCount = 1; vivi.pVertexBindingDescriptions = &bd; vivi.vertexAttributeDescriptionCount = static_cast<uint32_t>(ad.size()); vivi.pVertexAttributeDescriptions = ad.data();
        VkPipelineInputAssemblyStateCreateInfo ias{}; ias.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO; ias.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; ias.primitiveRestartEnable = VK_FALSE;
        VkViewport vp{}; vp.x = 0.0f; vp.y = 0.0f; vp.width = (float)swapChainExtent.width; vp.height = (float)swapChainExtent.height; vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
        VkRect2D sc{}; sc.offset = {0, 0}; sc.extent = swapChainExtent;
        VkPipelineViewportStateCreateInfo vps{}; vps.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO; vps.viewportCount = 1; vps.pViewports = &vp; vps.scissorCount = 1; vps.pScissors = &sc;
        VkPipelineRasterizationStateCreateInfo rs{}; rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO; rs.depthClampEnable = VK_FALSE; rs.rasterizerDiscardEnable = VK_FALSE; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.lineWidth = 1.0f; rs.cullMode = VK_CULL_MODE_BACK_BIT; rs.frontFace = VK_FRONT_FACE_CLOCKWISE; rs.depthBiasEnable = VK_FALSE;
        VkPipelineMultisampleStateCreateInfo ms{}; ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO; ms.sampleShadingEnable = VK_FALSE; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState cba{}; cba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT; cba.blendEnable = VK_TRUE; cba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; cba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; cba.colorBlendOp = VK_BLEND_OP_ADD; cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; cba.alphaBlendOp = VK_BLEND_OP_ADD;
        VkPipelineColorBlendStateCreateInfo cbs{}; cbs.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO; cbs.logicOpEnable = VK_FALSE; cbs.attachmentCount = 1; cbs.pAttachments = &cba;
        VkPipelineLayoutCreateInfo pli{}; pli.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO; pli.setLayoutCount = 1; pli.pSetLayouts = &descriptorSetLayout;
        if (vkCreatePipelineLayout(device, &pli, nullptr, &pipelineLayout) != VK_SUCCESS) throw std::runtime_error("failed to create pipeline layout!");
        VkGraphicsPipelineCreateInfo gpi{}; gpi.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO; gpi.stageCount = 2; gpi.pStages = ss; gpi.pVertexInputState = &vivi; gpi.pInputAssemblyState = &ias; gpi.pViewportState = &vps; gpi.pRasterizationState = &rs; gpi.pMultisampleState = &ms; gpi.pColorBlendState = &cbs; gpi.layout = pipelineLayout; gpi.renderPass = renderPass; gpi.subpass = 0;
        if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &gpi, nullptr, &graphicsPipeline) != VK_SUCCESS) throw std::runtime_error("failed to create graphics pipeline!");
        vkDestroyShaderModule(device, fsm, nullptr); vkDestroyShaderModule(device, vsm, nullptr);
    }
    VkShaderModule createShaderModule(const std::vector<char>& code) { VkShaderModuleCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO; ci.codeSize = code.size(); ci.pCode = reinterpret_cast<const uint32_t*>(code.data()); VkShaderModule sm; if (vkCreateShaderModule(device, &ci, nullptr, &sm) != VK_SUCCESS) throw std::runtime_error("failed to create shader module!"); return sm; }
    void createFramebuffers() { swapChainFramebuffers.resize(swapChainImageViews.size()); for (size_t i = 0; i < swapChainImageViews.size(); i++) { VkImageView att[] = {swapChainImageViews[i]}; VkFramebufferCreateInfo fi{}; fi.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO; fi.renderPass = renderPass; fi.attachmentCount = 1; fi.pAttachments = att; fi.width = swapChainExtent.width; fi.height = swapChainExtent.height; fi.layers = 1; if (vkCreateFramebuffer(device, &fi, nullptr, &swapChainFramebuffers[i]) != VK_SUCCESS) throw std::runtime_error("failed to create framebuffer!"); } }
    void createCommandPool() { QueueFamilyIndices qfi = findQueueFamilies(physicalDevice); VkCommandPoolCreateInfo pi{}; pi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO; pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; pi.queueFamilyIndex = qfi.graphicsFamily.value(); if (vkCreateCommandPool(device, &pi, nullptr, &commandPool) != VK_SUCCESS) throw std::runtime_error("failed to create command pool!"); }
    void loadPNGTexture(const std::string& fn, int& w, int& h, std::vector<unsigned char>& px) {
        FILE* fp = fopen(fn.c_str(), "rb"); if (!fp) throw std::runtime_error("Failed to open PNG: " + fn);
        png_structp pp = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr); if (!pp) { fclose(fp); throw std::runtime_error("Failed to create PNG read struct"); }
        png_infop ip = png_create_info_struct(pp); if (!ip) { png_destroy_read_struct(&pp, nullptr, nullptr); fclose(fp); throw std::runtime_error("Failed to create PNG info"); }
        if (setjmp(png_jmpbuf(pp))) { png_destroy_read_struct(&pp, &ip, nullptr); fclose(fp); throw std::runtime_error("Error reading PNG"); }
        png_init_io(pp, fp); png_read_info(pp, ip);
        w = png_get_image_width(pp, ip); h = png_get_image_height(pp, ip); png_byte ct = png_get_color_type(pp, ip); png_byte bd = png_get_bit_depth(pp, ip);
        if (bd == 16) png_set_strip_16(pp); if (ct == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(pp); if (ct == PNG_COLOR_TYPE_GRAY && bd < 8) png_set_expand_gray_1_2_4_to_8(pp); if (png_get_valid(pp, ip, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(pp); if (ct == PNG_COLOR_TYPE_RGB || ct == PNG_COLOR_TYPE_GRAY || ct == PNG_COLOR_TYPE_PALETTE) png_set_filler(pp, 0xFF, PNG_FILLER_AFTER); if (ct == PNG_COLOR_TYPE_GRAY || ct == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(pp);
        png_read_update_info(pp, ip); px.resize(w * h * 4); std::vector<png_bytep> rp(h); for (int y = 0; y < h; y++) rp[y] = &px[y * w * 4]; png_read_image(pp, rp.data()); png_destroy_read_struct(&pp, &ip, nullptr); fclose(fp);
    }
    void createTextureImage() {
        int tw, th; std::vector<unsigned char> px; std::string tp = "test.png"; try { loadPNGTexture(tp, tw, th, px); } catch (...) { tp = "textures/test.png"; loadPNGTexture(tp, tw, th, px); }
        VkDeviceSize isz = tw * th * 4; VkBuffer sb; VkDeviceMemory sbm; createBuffer(isz, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, sb, sbm);
        void* data; vkMapMemory(device, sbm, 0, isz, 0, &data); memcpy(data, px.data(), (size_t)isz); vkUnmapMemory(device, sbm);
        createImage(tw, th, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, textureImage, textureImageMemory);
        transitionImageLayout(textureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        copyBufferToImage(sb, textureImage, static_cast<uint32_t>(tw), static_cast<uint32_t>(th));
        transitionImageLayout(textureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        vkDestroyBuffer(device, sb, nullptr); vkFreeMemory(device, sbm, nullptr);
    }
    void createImage(uint32_t w, uint32_t h, VkFormat fmt, VkImageTiling til, VkImageUsageFlags usg, VkMemoryPropertyFlags prp, VkImage& img, VkDeviceMemory& imem) {
        VkImageCreateInfo ici{}; ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; ici.imageType = VK_IMAGE_TYPE_2D; ici.extent.width = w; ici.extent.height = h; ici.extent.depth = 1; ici.mipLevels = 1; ici.arrayLayers = 1; ici.format = fmt; ici.tiling = til; ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; ici.usage = usg; ici.samples = VK_SAMPLE_COUNT_1_BIT; ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        if (vkCreateImage(device, &ici, nullptr, &img) != VK_SUCCESS) throw std::runtime_error("failed to create image!");
        VkMemoryRequirements mr; vkGetImageMemoryRequirements(device, img, &mr); VkMemoryAllocateInfo ai{}; ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; ai.allocationSize = mr.size; ai.memoryTypeIndex = findMemoryType(mr.memoryTypeBits, prp);
        if (vkAllocateMemory(device, &ai, nullptr, &imem) != VK_SUCCESS) throw std::runtime_error("failed to allocate image memory!"); vkBindImageMemory(device, img, imem, 0);
    }
    void transitionImageLayout(VkImage img, VkFormat fmt, VkImageLayout ol, VkImageLayout nl) {
        VkCommandBuffer cb = beginSingleTimeCommands(); VkImageMemoryBarrier b{}; b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER; b.oldLayout = ol; b.newLayout = nl; b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img; b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.subresourceRange.baseMipLevel = 0; b.subresourceRange.levelCount = 1; b.subresourceRange.baseArrayLayer = 0; b.subresourceRange.layerCount = 1;
        VkPipelineStageFlags ss, ds; if (ol == VK_IMAGE_LAYOUT_UNDEFINED && nl == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) { b.srcAccessMask = 0; b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; ss = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT; ds = VK_PIPELINE_STAGE_TRANSFER_BIT; } else if (ol == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && nl == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) { b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT; ss = VK_PIPELINE_STAGE_TRANSFER_BIT; ds = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; } else throw std::invalid_argument("unsupported layout transition!");
        vkCmdPipelineBarrier(cb, ss, ds, 0, 0, nullptr, 0, nullptr, 1, &b); endSingleTimeCommands(cb);
    }
    void copyBufferToImage(VkBuffer buf, VkImage img, uint32_t w, uint32_t h) { VkCommandBuffer cb = beginSingleTimeCommands(); VkBufferImageCopy r{}; r.bufferOffset = 0; r.bufferRowLength = 0; r.bufferImageHeight = 0; r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.mipLevel = 0; r.imageSubresource.baseArrayLayer = 0; r.imageSubresource.layerCount = 1; r.imageOffset = {0, 0, 0}; r.imageExtent = {w, h, 1}; vkCmdCopyBufferToImage(cb, buf, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r); endSingleTimeCommands(cb); }
    void createTextureImageView() { textureImageView = createImageView(textureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT); }
    void createTextureSampler() { VkSamplerCreateInfo si{}; si.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO; si.magFilter = VK_FILTER_LINEAR; si.minFilter = VK_FILTER_LINEAR; si.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT; si.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT; si.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; si.anisotropyEnable = VK_TRUE; VkPhysicalDeviceProperties prop{}; vkGetPhysicalDeviceProperties(physicalDevice, &prop); si.maxAnisotropy = prop.limits.maxSamplerAnisotropy; si.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK; si.unnormalizedCoordinates = VK_FALSE; si.compareEnable = VK_FALSE; si.compareOp = VK_COMPARE_OP_ALWAYS; si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; if (vkCreateSampler(device, &si, nullptr, &textureSampler) != VK_SUCCESS) throw std::runtime_error("failed to create texture sampler!"); }
    uint32_t findMemoryType(uint32_t tf, VkMemoryPropertyFlags prp) { VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(physicalDevice, &mp); for (uint32_t i = 0; i < mp.memoryTypeCount; i++) { if ((tf & (1 << i)) && (mp.memoryTypes[i].propertyFlags & prp) == prp) return i; } throw std::runtime_error("failed to find suitable memory type!"); }
    void createBuffer(VkDeviceSize sz, VkBufferUsageFlags usg, VkMemoryPropertyFlags prp, VkBuffer& buf, VkDeviceMemory& bmem) { VkBufferCreateInfo bi{}; bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bi.size = sz; bi.usage = usg; bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE; if (vkCreateBuffer(device, &bi, nullptr, &buf) != VK_SUCCESS) throw std::runtime_error("failed to create buffer!"); VkMemoryRequirements mr; vkGetBufferMemoryRequirements(device, buf, &mr); VkMemoryAllocateInfo ai{}; ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; ai.allocationSize = mr.size; ai.memoryTypeIndex = findMemoryType(mr.memoryTypeBits, prp); if (vkAllocateMemory(device, &ai, nullptr, &bmem) != VK_SUCCESS) throw std::runtime_error("failed to allocate buffer memory!"); vkBindBufferMemory(device, buf, bmem, 0); }
    void copyBuffer(VkBuffer src, VkBuffer dst, VkDeviceSize sz) { VkCommandBuffer cb = beginSingleTimeCommands(); VkBufferCopy cr{}; cr.size = sz; vkCmdCopyBuffer(cb, src, dst, 1, &cr); endSingleTimeCommands(cb); }
    VkCommandBuffer beginSingleTimeCommands() { VkCommandBufferAllocateInfo ai{}; ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandPool = commandPool; ai.commandBufferCount = 1; VkCommandBuffer cb; vkAllocateCommandBuffers(device, &ai, &cb); VkCommandBufferBeginInfo bi{}; bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(cb, &bi); return cb; }
    void endSingleTimeCommands(VkCommandBuffer cb) { vkEndCommandBuffer(cb); VkSubmitInfo si{}; si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO; si.commandBufferCount = 1; si.pCommandBuffers = &cb; vkQueueSubmit(graphicsQueue, 1, &si, VK_NULL_HANDLE); vkQueueWaitIdle(graphicsQueue); vkFreeCommandBuffers(device, commandPool, 1, &cb); }
    void createVertexBuffer() {
        float cs = 1.0f, hs = 0.5f, c1x = -2.5f, c2x = 2.5f, cy = 0.0f, cz = 0.0f, by = cy + hs, bzs = cz - hs, bze = cz + hs;
        std::vector<Vertex> verts = {
            // Cube 1 textured (white color)
            {{c1x-hs,cy-hs,cz+hs},{0,0},{1,1,1,1}},{{c1x+hs,cy-hs,cz+hs},{1,0},{1,1,1,1}},{{c1x+hs,cy+hs,cz+hs},{1,1},{1,1,1,1}},{{c1x-hs,cy-hs,cz+hs},{0,0},{1,1,1,1}},{{c1x+hs,cy+hs,cz+hs},{1,1},{1,1,1,1}},{{c1x-hs,cy+hs,cz+hs},{0,1},{1,1,1,1}},
            {{c1x+hs,cy-hs,cz-hs},{0,0},{1,1,1,1}},{{c1x-hs,cy-hs,cz-hs},{1,0},{1,1,1,1}},{{c1x-hs,cy+hs,cz-hs},{1,1},{1,1,1,1}},{{c1x+hs,cy-hs,cz-hs},{0,0},{1,1,1,1}},{{c1x-hs,cy+hs,cz-hs},{1,1},{1,1,1,1}},{{c1x+hs,cy+hs,cz-hs},{0,1},{1,1,1,1}},
            {{c1x-hs,cy+hs,cz+hs},{0,0},{1,1,1,1}},{{c1x+hs,cy+hs,cz+hs},{1,0},{1,1,1,1}},{{c1x+hs,cy+hs,cz-hs},{1,1},{1,1,1,1}},{{c1x-hs,cy+hs,cz+hs},{0,0},{1,1,1,1}},{{c1x+hs,cy+hs,cz-hs},{1,1},{1,1,1,1}},{{c1x-hs,cy+hs,cz-hs},{0,1},{1,1,1,1}},
            {{c1x+hs,cy-hs,cz+hs},{0,0},{1,1,1,1}},{{c1x-hs,cy-hs,cz+hs},{1,0},{1,1,1,1}},{{c1x-hs,cy-hs,cz-hs},{1,1},{1,1,1,1}},{{c1x+hs,cy-hs,cz+hs},{0,0},{1,1,1,1}},{{c1x-hs,cy-hs,cz-hs},{1,1},{1,1,1,1}},{{c1x+hs,cy-hs,cz-hs},{0,1},{1,1,1,1}},
            {{c1x-hs,cy-hs,cz+hs},{0,0},{1,1,1,1}},{{c1x-hs,cy-hs,cz-hs},{1,0},{1,1,1,1}},{{c1x-hs,cy+hs,cz-hs},{1,1},{1,1,1,1}},{{c1x-hs,cy-hs,cz+hs},{0,0},{1,1,1,1}},{{c1x-hs,cy+hs,cz-hs},{1,1},{1,1,1,1}},{{c1x-hs,cy+hs,cz+hs},{0,1},{1,1,1,1}},
            {{c1x+hs,cy-hs,cz-hs},{0,0},{1,1,1,1}},{{c1x+hs,cy-hs,cz+hs},{1,0},{1,1,1,1}},{{c1x+hs,cy+hs,cz+hs},{1,1},{1,1,1,1}},{{c1x+hs,cy-hs,cz-hs},{0,0},{1,1,1,1}},{{c1x+hs,cy+hs,cz+hs},{1,1},{1,1,1,1}},{{c1x+hs,cy+hs,cz-hs},{0,1},{1,1,1,1}},
            // Cube 2 green transparent
            {{c2x-hs,cy-hs,cz+hs},{0,0},{0,1,0,0.6f}},{{c2x+hs,cy-hs,cz+hs},{1,0},{0,1,0,0.6f}},{{c2x+hs,cy+hs,cz+hs},{1,1},{0,1,0,0.6f}},{{c2x-hs,cy-hs,cz+hs},{0,0},{0,1,0,0.6f}},{{c2x+hs,cy+hs,cz+hs},{1,1},{0,1,0,0.6f}},{{c2x-hs,cy+hs,cz+hs},{0,1},{0,1,0,0.6f}},
            {{c2x+hs,cy-hs,cz-hs},{0,0},{0,1,0,0.6f}},{{c2x-hs,cy-hs,cz-hs},{1,0},{0,1,0,0.6f}},{{c2x-hs,cy+hs,cz-hs},{1,1},{0,1,0,0.6f}},{{c2x+hs,cy-hs,cz-hs},{0,0},{0,1,0,0.6f}},{{c2x-hs,cy+hs,cz-hs},{1,1},{0,1,0,0.6f}},{{c2x+hs,cy+hs,cz-hs},{0,1},{0,1,0,0.6f}},
            {{c2x-hs,cy+hs,cz+hs},{0,0},{0,1,0,0.6f}},{{c2x+hs,cy+hs,cz+hs},{1,0},{0,1,0,0.6f}},{{c2x+hs,cy+hs,cz-hs},{1,1},{0,1,0,0.6f}},{{c2x-hs,cy+hs,cz+hs},{0,0},{0,1,0,0.6f}},{{c2x+hs,cy+hs,cz-hs},{1,1},{0,1,0,0.6f}},{{c2x-hs,cy+hs,cz-hs},{0,1},{0,1,0,0.6f}},
            {{c2x+hs,cy-hs,cz+hs},{0,0},{0,1,0,0.6f}},{{c2x-hs,cy-hs,cz+hs},{1,0},{0,1,0,0.6f}},{{c2x-hs,cy-hs,cz-hs},{1,1},{0,1,0,0.6f}},{{c2x+hs,cy-hs,cz+hs},{0,0},{0,1,0,0.6f}},{{c2x-hs,cy-hs,cz-hs},{1,1},{0,1,0,0.6f}},{{c2x+hs,cy-hs,cz-hs},{0,1},{0,1,0,0.6f}},
            {{c2x-hs,cy-hs,cz+hs},{0,0},{0,1,0,0.6f}},{{c2x-hs,cy-hs,cz-hs},{1,0},{0,1,0,0.6f}},{{c2x-hs,cy+hs,cz-hs},{1,1},{0,1,0,0.6f}},{{c2x-hs,cy-hs,cz+hs},{0,0},{0,1,0,0.6f}},{{c2x-hs,cy+hs,cz-hs},{1,1},{0,1,0,0.6f}},{{c2x-hs,cy+hs,cz+hs},{0,1},{0,1,0,0.6f}},
            {{c2x+hs,cy-hs,cz-hs},{0,0},{0,1,0,0.6f}},{{c2x+hs,cy-hs,cz+hs},{1,0},{0,1,0,0.6f}},{{c2x+hs,cy+hs,cz+hs},{1,1},{0,1,0,0.6f}},{{c2x+hs,cy-hs,cz-hs},{0,0},{0,1,0,0.6f}},{{c2x+hs,cy+hs,cz+hs},{1,1},{0,1,0,0.6f}},{{c2x+hs,cy+hs,cz-hs},{0,1},{0,1,0,0.6f}},
            // Bridge
            {{c1x-hs,by,bze},{0,0},{0.5f,0.5f,0.5f,1}},{{c2x+hs,by,bze},{1,0},{0.5f,0.5f,0.5f,1}},{{c2x+hs,by,bzs},{1,1},{0.5f,0.5f,0.5f,1}},{{c1x-hs,by,bze},{0,0},{0.5f,0.5f,0.5f,1}},{{c2x+hs,by,bzs},{1,1},{0.5f,0.5f,0.5f,1}},{{c1x-hs,by,bzs},{0,1},{0.5f,0.5f,0.5f,1}}
        };
        VkDeviceSize bsz = sizeof(verts[0]) * verts.size(); VkBuffer sb; VkDeviceMemory sbm; createBuffer(bsz, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, sb, sbm);
        void* data; vkMapMemory(device, sbm, 0, bsz, 0, &data); memcpy(data, verts.data(), (size_t)bsz); vkUnmapMemory(device, sbm);
        vertexBuffers.resize(1); vertexBufferMemory.resize(1); createBuffer(bsz, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, vertexBuffers[0], vertexBufferMemory[0]);
        copyBuffer(sb, vertexBuffers[0], bsz); vkDestroyBuffer(device, sb, nullptr); vkFreeMemory(device, sbm, nullptr);
    }
    void createIndexBuffer() {
        uint32_t c1i = 36, c2s = 36, c2i = 36, bs = 72, ti = 78; std::vector<uint32_t> idx(ti);
        for (uint32_t i = 0; i < 36; i++) idx[i] = i; for (uint32_t i = 0; i < 36; i++) idx[c2s+i] = c1i+i; for (uint32_t i = 0; i < 6; i++) idx[bs+i] = c1i+c2i+i;
        VkDeviceSize bsz = sizeof(idx[0]) * idx.size(); VkBuffer sb; VkDeviceMemory sbm; createBuffer(bsz, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, sb, sbm);
        void* data; vkMapMemory(device, sbm, 0, bsz, 0, &data); memcpy(data, idx.data(), (size_t)bsz); vkUnmapMemory(device, sbm);
        createBuffer(bsz, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, indexBuffer, indexBufferMemory); copyBuffer(sb, indexBuffer, bsz); vkDestroyBuffer(device, sb, nullptr); vkFreeMemory(device, sbm, nullptr);
    }
    void createUniformBuffers() { VkDeviceSize bsz = sizeof(UniformBufferObject); uniformBuffers.resize(MAX_FRAMES_IN_FLIGHT); uniformBuffersMemory.resize(MAX_FRAMES_IN_FLIGHT); uniformBuffersMapped.resize(MAX_FRAMES_IN_FLIGHT); for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) { createBuffer(bsz, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, uniformBuffers[i], uniformBuffersMemory[i]); vkMapMemory(device, uniformBuffersMemory[i], 0, bsz, 0, &uniformBuffersMapped[i]); } }
    void createDescriptorPool() { std::array<VkDescriptorPoolSize, 2> ps{}; ps[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; ps[0].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); ps[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; ps[1].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); VkDescriptorPoolCreateInfo pi{}; pi.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO; pi.poolSizeCount = static_cast<uint32_t>(ps.size()); pi.pPoolSizes = ps.data(); pi.maxSets = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); if (vkCreateDescriptorPool(device, &pi, nullptr, &descriptorPool) != VK_SUCCESS) throw std::runtime_error("failed to create descriptor pool!"); }
    void createDescriptorSets() { std::vector<VkDescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, descriptorSetLayout); VkDescriptorSetAllocateInfo ai{}; ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO; ai.descriptorPool = descriptorPool; ai.descriptorSetCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT); ai.pSetLayouts = layouts.data(); descriptorSets.resize(MAX_FRAMES_IN_FLIGHT); if (vkAllocateDescriptorSets(device, &ai, descriptorSets.data()) != VK_SUCCESS) throw std::runtime_error("failed to allocate descriptor sets!"); for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) { VkDescriptorBufferInfo bi{}; bi.buffer = uniformBuffers[i]; bi.offset = 0; bi.range = sizeof(UniformBufferObject); VkDescriptorImageInfo ii{}; ii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; ii.imageView = textureImageView; ii.sampler = textureSampler; std::array<VkWriteDescriptorSet, 2> dw{}; dw[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; dw[0].dstSet = descriptorSets[i]; dw[0].dstBinding = 0; dw[0].dstArrayElement = 0; dw[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; dw[0].descriptorCount = 1; dw[0].pBufferInfo = &bi; dw[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; dw[1].dstSet = descriptorSets[i]; dw[1].dstBinding = 1; dw[1].dstArrayElement = 0; dw[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; dw[1].descriptorCount = 1; dw[1].pImageInfo = &ii; vkUpdateDescriptorSets(device, static_cast<uint32_t>(dw.size()), dw.data(), 0, nullptr); } }
    void createCommandBuffers() { commandBuffers.resize(MAX_FRAMES_IN_FLIGHT); VkCommandBufferAllocateInfo ai{}; ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO; ai.commandPool = commandPool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = static_cast<uint32_t>(commandBuffers.size()); if (vkAllocateCommandBuffers(device, &ai, commandBuffers.data()) != VK_SUCCESS) throw std::runtime_error("failed to allocate command buffers!"); }
    void recordCommandBuffer(VkCommandBuffer cb, uint32_t ii) { VkCommandBufferBeginInfo bi{}; bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; if (vkBeginCommandBuffer(cb, &bi) != VK_SUCCESS) throw std::runtime_error("failed to begin recording!"); VkRenderPassBeginInfo rpi{}; rpi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO; rpi.renderPass = renderPass; rpi.framebuffer = swapChainFramebuffers[ii]; rpi.renderArea.offset = {0, 0}; rpi.renderArea.extent = swapChainExtent; std::array<VkClearValue, 1> cv{}; cv[0].color = {{0.1f, 0.1f, 0.15f, 1.0f}}; rpi.clearValueCount = static_cast<uint32_t>(cv.size()); rpi.pClearValues = cv.data(); vkCmdBeginRenderPass(cb, &rpi, VK_SUBPASS_CONTENTS_INLINE); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline); VkBuffer vb[] = {vertexBuffers[0]}; VkDeviceSize off[] = {0}; vkCmdBindVertexBuffers(cb, 0, 1, vb, off); vkCmdBindIndexBuffer(cb, indexBuffer, 0, VK_INDEX_TYPE_UINT32); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSets[currentFrame], 0, nullptr); float pc = 1.0f; vkCmdPushConstants(cb, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(float), &pc); vkCmdDrawIndexed(cb, 36, 1, 0, 0, 0); pc = 0.0f; vkCmdPushConstants(cb, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(float), &pc); vkCmdDrawIndexed(cb, 36, 1, 36, 0, 0); vkCmdDrawIndexed(cb, 6, 1, 72, 0, 0); vkCmdEndRenderPass(cb); if (vkEndCommandBuffer(cb) != VK_SUCCESS) throw std::runtime_error("failed to record!"); }
    void createSyncObjects() { imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT); renderFinishedSemaphores.resize(MAX_FRAMES_IN_FLIGHT); inFlightFences.resize(MAX_FRAMES_IN_FLIGHT); VkSemaphoreCreateInfo si{}; si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO; VkFenceCreateInfo fi{}; fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) { if (vkCreateSemaphore(device, &si, nullptr, &imageAvailableSemaphores[i]) != VK_SUCCESS || vkCreateSemaphore(device, &si, nullptr, &renderFinishedSemaphores[i]) != VK_SUCCESS || vkCreateFence(device, &fi, nullptr, &inFlightFences[i]) != VK_SUCCESS) throw std::runtime_error("failed to create sync objects!"); } }
    void updateUniformBuffer(uint32_t ci) { static auto st = std::chrono::high_resolution_clock::now(); auto ct = std::chrono::high_resolution_clock::now(); float t = std::chrono::duration<float, std::chrono::seconds::period>(ct - st).count(); UniformBufferObject ubo{}; ubo.model = glm::rotate(glm::mat4(1.0f), t * glm::radians(30.0f), glm::vec3(0.0f, 1.0f, 0.0f)); ubo.view = glm::lookAt(glm::vec3(0.0f, 5.0f, 10.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f)); ubo.proj = glm::perspective(glm::radians(45.0f), swapChainExtent.width / (float)swapChainExtent.height, 0.1f, 100.0f); ubo.proj[1][1] *= -1; memcpy(uniformBuffersMapped[ci], &ubo, sizeof(ubo)); }
    void drawFrame() { vkWaitForFences(device, 1, &inFlightFences[currentFrame], VK_TRUE, UINT64_MAX); uint32_t ii; VkResult res = vkAcquireNextImageKHR(device, swapChain, UINT64_MAX, imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &ii); if (res == VK_ERROR_OUT_OF_DATE_KHR) { recreateSwapChain(); return; } else if (res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR) throw std::runtime_error("failed to acquire swap chain image!"); updateUniformBuffer(currentFrame); recordCommandBuffer(commandBuffers[currentFrame], ii); VkSubmitInfo si{}; si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO; VkSemaphore ws[] = {imageAvailableSemaphores[currentFrame]}; VkPipelineStageFlags wst[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT}; si.waitSemaphoreCount = 1; si.pWaitSemaphores = ws; si.pWaitDstStageMask = wst; si.commandBufferCount = 1; si.pCommandBuffers = &commandBuffers[currentFrame]; VkSemaphore ss[] = {renderFinishedSemaphores[currentFrame]}; si.signalSemaphoreCount = 1; si.pSignalSemaphores = ss; vkResetFences(device, 1, &inFlightFences[currentFrame]); if (vkQueueSubmit(graphicsQueue, 1, &si, inFlightFences[currentFrame]) != VK_SUCCESS) throw std::runtime_error("failed to submit!"); VkPresentInfoKHR pi{}; pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = ss; VkSwapchainKHR sc[] = {swapChain}; pi.swapchainCount = 1; pi.pSwapchains = sc; pi.pImageIndices = &ii; res = vkQueuePresentKHR(presentQueue, &pi); if (res == VK_ERROR_OUT_OF_DATE_KHR || res == VK_SUBOPTIMAL_KHR || framebufferResized) { framebufferResized = false; recreateSwapChain(); } else if (res != VK_SUCCESS) throw std::runtime_error("failed to present!"); currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT; }
    void recreateSwapChain() { int w = 0, h = 0; glfwGetFramebufferSize(window, &w, &h); while (w == 0 || h == 0) { glfwGetFramebufferSize(window, &w, &h); glfwWaitEvents(); } vkDeviceWaitIdle(device); cleanupSwapChain(); createSwapChain(); createImageViews(); createFramebuffers(); }
    void cleanupSwapChain() { for (auto fb : swapChainFramebuffers) vkDestroyFramebuffer(device, fb, nullptr); for (auto iv : swapChainImageViews) vkDestroyImageView(device, iv, nullptr); }
    void cleanup() { vkDeviceWaitIdle(device); cleanupSwapChain(); vkDestroySampler(device, textureSampler, nullptr); vkDestroyImageView(device, textureImageView, nullptr); vkDestroyImage(device, textureImage, nullptr); vkFreeMemory(device, textureImageMemory, nullptr); for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) { vkDestroyBuffer(device, uniformBuffers[i], nullptr); vkFreeMemory(device, uniformBuffersMemory[i], nullptr); } vkDestroyBuffer(device, indexBuffer, nullptr); vkFreeMemory(device, indexBufferMemory, nullptr); vkDestroyBuffer(device, vertexBuffers[0], nullptr); vkFreeMemory(device, vertexBufferMemory[0], nullptr); vkDestroyDescriptorPool(device, descriptorPool, nullptr); vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr); vkDestroyPipeline(device, graphicsPipeline, nullptr); vkDestroyPipelineLayout(device, pipelineLayout, nullptr); vkDestroyRenderPass(device, renderPass, nullptr); vkDestroyCommandPool(device, commandPool, nullptr); vkDestroyDevice(device, nullptr); vkDestroySurfaceKHR(instance, surface, nullptr); vkDestroyInstance(instance, nullptr); glfwDestroyWindow(window); glfwTerminate(); }
    void mainLoop() { while (!glfwWindowShouldClose(window)) { glfwPollEvents(); drawFrame(); } vkDeviceWaitIdle(device); }
};

int main() { VulkanApp app; try { app.run(); } catch (const std::exception& e) { std::cerr << e.what() << std::endl; return EXIT_FAILURE; } return EXIT_SUCCESS; }
