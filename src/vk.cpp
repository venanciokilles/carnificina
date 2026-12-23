#include "falha.h"
#include "ordena.h"
#include "orgaos.h"
#include <thread>
#include "renderer.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <cstdio>
#include <cstdlib>
#include <map>

[[noreturn]] static void erroVk(VkResult r, int linha, const char* chamada);
#define VK(x) do { VkResult r_ = (x); if (r_ < 0) erroVk(r_, __LINE__, #x); } while (0)
static const uint32_t s_gen[] = {
#include "../build/spv/gen.comp.inc"
};
static const uint32_t s_meshv[] = {
#include "../build/spv/mesh.vert.inc"
};
static const uint32_t s_meshf[] = {
#include "../build/spv/mesh.frag.inc"
};
static const uint32_t s_charv[] = {
#include "../build/spv/char.vert.inc"
};
static const uint32_t s_charf[] = {
#include "../build/spv/char.frag.inc"
};
static const uint32_t s_msv[] = {
#include "../build/spv/meshsh.vert.inc"
};
static const uint32_t s_csv[] = {
#include "../build/spv/charsh.vert.inc"
};
static const uint32_t s_csf[] = {
#include "../build/spv/charsh.frag.inc"
};
static const uint32_t s_full[] = {
#include "../build/spv/full.vert.inc"
};
static const uint32_t s_dropv[] = {
#include "../build/spv/drop.vert.inc"
};
static const uint32_t s_dropf[] = {
#include "../build/spv/drop.frag.inc"
};
static const uint32_t s_decv[] = {
#include "../build/spv/decal.vert.inc"
};
static const uint32_t s_decf[] = {
#include "../build/spv/decal.frag.inc"
};
static const uint32_t s_ao[] = {
#include "../build/spv/ao.frag.inc"
};
static const uint32_t s_vol[] = {
#include "../build/spv/vol.frag.inc"
};
static const uint32_t s_light[] = {
#include "../build/spv/light.frag.inc"
};
static const uint32_t s_lightrt[] = {
#include "../build/spv/light_rt.frag.inc"
};
static const uint32_t s_partv[] = {
#include "../build/spv/part.vert.inc"
};
static const uint32_t s_partf[] = {
#include "../build/spv/part.frag.inc"
};
static const uint32_t s_taa[] = {
#include "../build/spv/taa.frag.inc"
};
static const uint32_t s_bloom[] = {
#include "../build/spv/bloom.frag.inc"
};
static const uint32_t s_tone[] = {
#include "../build/spv/tone.frag.inc"
};
static const uint32_t s_refl[] = {
#include "../build/spv/refl.frag.inc"
};
static const uint32_t s_reflrt[] = {
#include "../build/spv/refl_rt.frag.inc"
};
static const uint32_t s_gi[] = {
#include "../build/spv/gi.frag.inc"
};
static const uint32_t s_giblur[] = {
#include "../build/spv/giblur.frag.inc"
};
static const uint32_t s_expo[] = {
#include "../build/spv/expo.frag.inc"
};
static const uint32_t s_mblur[] = {
#include "../build/spv/mblur.frag.inc"
};
static const uint32_t s_hudv[] = {
#include "../build/spv/hud.vert.inc"
};
static const uint32_t s_hudf[] = {
#include "../build/spv/hud.frag.inc"
};

namespace {
struct FrameData {
    M4 view, proj, vp, vpNJ, prevVP, invVP;
    V4 cam, prevCam, res, misc, gridMin, gridDim, fx, fx2;
    GLight L[16];
    uint64_t wv, wi;
};
struct PC { uint64_t f, a; V4 p; int i[4]; };
struct Img { VkImage i = 0; VkImageView v = 0; VkDeviceMemory m = 0; int w = 0, h = 0; VkFormat f{}; std::vector<VkImageView> layers; };
struct Buf { VkBuffer b = 0; VkDeviceMemory m = 0; uint64_t a = 0; uint8_t* p = nullptr; VkDeviceSize n = 0; };
struct Pipe { VkPipeline p = 0; };

int TEXRES = 4096; // 4K; cai para 2K se faltar memoria de video livre
constexpr int FIF = 2, SHRES = 2048, MAXL = 12, NLAY = 12, NBLOOM = 6, MAXQ = 32;
enum { T_ALB, T_NRM, T_MAT, T_VEL, T_DEP, T_AO, T_HDR, T_HIST, T_HIST1, T_VOL, T_BLOOM, T_LDR = 16, T_GI, T_GH0, T_GH1, T_GB, T_EX0, T_EX1, T_MB, T_GN, T_RFL, T_COUNT };
static_assert(T_GI == 17 && T_GN == 24 && T_RFL == 25); // iguais aos de common.glsl
constexpr VkImageLayout GEN = VK_IMAGE_LAYOUT_GENERAL;

VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; uint32_t qf;
VkSurfaceKHR surf; VkSwapchainKHR sc; std::vector<VkImage> scImg; std::vector<VkSemaphore> scSem; VkExtent2D scExt;
SDL_Window* win; bool vsync_;
VkCommandPool pool; VkCommandBuffer cbs[FIF]; VkFence fen[FIF]; VkSemaphore acq[FIF]; VkQueryPool qp[FIF];
std::vector<std::string> qn[FIF];
VkPhysicalDeviceMemoryProperties mp; float tsPeriod = 1;
VkDescriptorSetLayout dsl; VkPipelineLayout pl; VkDescriptorPool dp; VkDescriptorSet ds;
VkSampler sLin, sRep, sCmp, sNear;
Img T[T_COUNT], mats[2], sdf[NVAR], gi, shadow, orgaos;
Buf vb, ib, ring[FIF], readback;
VkPipeline pRefl, pMeshZ, pMesh, pChar, pMeshS, pCharS, pDrop, pDecal, pAO, pVol, pLight, pPart, pTAA, pBlD, pBlU, pTone, pHud, pGen, pGI, pGB, pExpo, pMB;
struct Range { uint32_t first, count; int32_t base; };
Range rr[R_N], hr[NVAR][3]; std::vector<Bloco> blocos;
VkAccelerationStructureKHR blas, tlas; Buf blasB, tlasB, instB, scr;
PFN_vkCreateAccelerationStructureKHR fCreateAS; PFN_vkGetAccelerationStructureBuildSizesKHR fSizes; PFN_vkCmdBuildAccelerationStructuresKHR fBuild; PFN_vkGetAccelerationStructureDeviceAddressKHR fAddr;
uint64_t frameNo = 0; M4 prevVP; V3 prevEye; V4 gmin, gdim;

uint32_t memType(uint32_t bits, VkMemoryPropertyFlags f) {
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
    return ~0u;
}
Buf mkBuf(VkDeviceSize n, VkBufferUsageFlags u, bool host) {
    Buf b; b.n = n;
    VkBufferCreateInfo ci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; ci.size = n; ci.usage = u | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    VK(vkCreateBuffer(dev, &ci, 0, &b.b));
    VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r);
    VkMemoryPropertyFlags hv = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    uint32_t t = ~0u;
    if (host) {
        t = memType(r.memoryTypeBits, hv | ((u & VK_BUFFER_USAGE_TRANSFER_DST_BIT) ? VK_MEMORY_PROPERTY_HOST_CACHED_BIT : n < (100u << 20) ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT : 0));
        if (t == ~0u) t = memType(r.memoryTypeBits, hv);
    } else t = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VkMemoryAllocateFlagsInfo fl{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO}; fl.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &fl, r.size, t};
    VK(vkAllocateMemory(dev, &ai, 0, &b.m)); VK(vkBindBufferMemory(dev, b.b, b.m, 0));
    if (host) VK(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p));
    VkBufferDeviceAddressInfo da{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO, 0, b.b}; b.a = vkGetBufferDeviceAddress(dev, &da);
    return b;
}
void freeBuf(Buf& b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); b = {}; }
VkImageAspectFlags asp(VkFormat f) { return f == VK_FORMAT_D32_SFLOAT ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT; }
Img mkImg(int w, int h, VkFormat f, VkImageUsageFlags u, int d = 1, int layers = 1, int mips = 1, bool perLayer = false) {
    Img o; o.w = w; o.h = h; o.f = f;
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.imageType = d > 1 ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = {(uint32_t)w, (uint32_t)h, (uint32_t)d};
    ci.mipLevels = mips; ci.arrayLayers = layers; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = u;
    VK(vkCreateImage(dev, &ci, 0, &o.i));
    VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, o.i, &r);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, 0, r.size, memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)};
    VK(vkAllocateMemory(dev, &ai, 0, &o.m)); VK(vkBindImageMemory(dev, o.i, o.m, 0));
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO}; vi.image = o.i; vi.format = f;
    vi.viewType = d > 1 ? VK_IMAGE_VIEW_TYPE_3D : (layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D);
    vi.subresourceRange = {asp(f), 0, (uint32_t)mips, 0, (uint32_t)layers};
    VK(vkCreateImageView(dev, &vi, 0, &o.v));
    if (mips > 1) { vi.subresourceRange.levelCount = 1; VkImageView v; VK(vkCreateImageView(dev, &vi, 0, &v)); o.layers.push_back(v); }
    if (perLayer) for (int l = 0; l < layers; l++) { vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.subresourceRange = {asp(f), 0, 1, (uint32_t)l, 1}; VkImageView v; VK(vkCreateImageView(dev, &vi, 0, &v)); o.layers.push_back(v); }
    return o;
}
void freeImg(Img& o) { for (auto v : o.layers) vkDestroyImageView(dev, v, 0); vkDestroyImageView(dev, o.v, 0); vkDestroyImage(dev, o.i, 0); vkFreeMemory(dev, o.m, 0); o = {}; }
void trans(VkCommandBuffer c, VkImage i, VkImageAspectFlags a, VkImageLayout from, VkImageLayout to) {
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = b.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; b.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT; b.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
    b.oldLayout = from; b.newLayout = to; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = i; b.subresourceRange = {a, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &b; vkCmdPipelineBarrier2(c, &d);
}
void bar(VkCommandBuffer c) {
    VkMemoryBarrier2 b{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, 0, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; d.memoryBarrierCount = 1; d.pMemoryBarriers = &b; vkCmdPipelineBarrier2(c, &d);
}
template <class F> void once(F f) {
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, 0, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1}; VkCommandBuffer c; VK(vkAllocateCommandBuffers(dev, &ai, &c));
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, 0, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT}; vkBeginCommandBuffer(c, &bi); f(c); VK(vkEndCommandBuffer(c));
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &c; VK(vkQueueSubmit(q, 1, &si, 0)); VK(vkQueueWaitIdle(q)); vkFreeCommandBuffers(dev, pool, 1, &c);
}
VkShaderModule mod(const uint32_t* c, size_t n) { VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, 0, 0, n, c}; VkShaderModule m; VK(vkCreateShaderModule(dev, &ci, 0, &m)); return m; }
struct PD { std::vector<VkFormat> col; bool depth = false, vtx = false, bias = false; VkCullModeFlags cull = 0; VkCompareOp cmp = VK_COMPARE_OP_GREATER; int blend = 0; };
template <size_t A> VkShaderModule M(const uint32_t (&a)[A]) { return mod(a, sizeof a); }
VkPipeline gfx(VkShaderModule v, VkShaderModule f, PD d) {
    VkPipelineShaderStageCreateInfo st[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_VERTEX_BIT, v, "main"}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_FRAGMENT_BIT, f, "main"}};
    VkVertexInputBindingDescription b{0, sizeof(Vtx), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription at[6]{{0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0}, {1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12}, {2, 0, VK_FORMAT_R32_SFLOAT, 24}, {3, 0, VK_FORMAT_R8G8B8A8_UINT, 28}, {4, 0, VK_FORMAT_R8G8B8A8_UNORM, 32}, {5, 0, VK_FORMAT_R8G8B8A8_UNORM, 36}};
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO}; if (d.vtx) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &b; vi.vertexAttributeDescriptionCount = 6; vi.pVertexAttributeDescriptions = at; }
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, 0, 0, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkPipelineViewportStateCreateInfo vs{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; vs.viewportCount = vs.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO}; rs.lineWidth = 1; rs.cullMode = d.cull; rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    if (d.bias) { rs.depthBiasEnable = 1; rs.depthBiasConstantFactor = 2; rs.depthBiasSlopeFactor = 2.f; }
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo dss{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO}; dss.depthTestEnable = dss.depthWriteEnable = d.depth; dss.depthCompareOp = d.cmp;
    std::vector<VkPipelineColorBlendAttachmentState> ba(d.col.size());
    for (auto& a : ba) {
        a.colorWriteMask = d.blend == 1 ? 7 : 15; a.blendEnable = d.blend > 0; a.colorBlendOp = a.alphaBlendOp = VK_BLEND_OP_ADD;
        a.srcColorBlendFactor = d.blend == 2 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_SRC_ALPHA; a.dstColorBlendFactor = d.blend == 3 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        if (d.blend == 3) a.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        a.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; a.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    }
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb.attachmentCount = ba.size(); cb.pAttachments = ba.data();
    VkDynamicState ds_[2]{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR}; VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, 0, 0, 2, ds_};
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO}; ri.colorAttachmentCount = d.col.size(); ri.pColorAttachmentFormats = d.col.data(); ri.depthAttachmentFormat = d.depth ? VK_FORMAT_D32_SFLOAT : VK_FORMAT_UNDEFINED;
    VkGraphicsPipelineCreateInfo ci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri}; ci.stageCount = f ? 2 : 1; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vs; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dss; ci.pColorBlendState = &cb; ci.pDynamicState = &dy; ci.layout = pl;
    VkPipeline p; VK(vkCreateGraphicsPipelines(dev, 0, 1, &ci, 0, &p)); return p;
}

void mkTargets(int W, int H, int OW, int OH) {
    auto U = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    auto H16 = VK_FORMAT_R16G16B16A16_SFLOAT;
    T[T_ALB] = mkImg(W, H, VK_FORMAT_R8G8B8A8_UNORM, U); T[T_NRM] = mkImg(W, H, H16, U); T[T_MAT] = mkImg(W, H, VK_FORMAT_R8G8B8A8_UNORM, U); T[T_VEL] = mkImg(W, H, H16, U);
    T[T_DEP] = mkImg(W, H, VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
    T[T_AO] = mkImg(W, H, VK_FORMAT_R8_UNORM, U); T[T_HDR] = mkImg(W, H, H16, U); T[T_HIST] = mkImg(W, H, H16, U); T[T_HIST1] = mkImg(W, H, H16, U); T[T_VOL] = mkImg(W / 2, H / 2, H16, U);
    for (int i = 0; i < NBLOOM; i++) T[T_BLOOM + i] = mkImg(std::max(1, W >> (i + 1)), std::max(1, H >> (i + 1)), H16, U);
    for (int i = T_GI; i <= T_GB; i++) T[i] = mkImg(W / 2, H / 2, H16, U);
    T[T_EX0] = mkImg(1, 1, H16, U); T[T_EX1] = mkImg(1, 1, H16, U); T[T_MB] = mkImg(W, H, H16, U); T[T_GN] = mkImg(W / 2, H / 2, H16, U); T[T_RFL] = mkImg(W, H, H16, U);
    T[T_LDR] = mkImg(OW, OH, VK_FORMAT_R8G8B8A8_UNORM, U);
    once([&](VkCommandBuffer c) {
        for (auto& t : T) { trans(c, t.i, asp(t.f), VK_IMAGE_LAYOUT_UNDEFINED, GEN); if (asp(t.f) == VK_IMAGE_ASPECT_COLOR_BIT) { VkClearColorValue z{}; VkImageSubresourceRange r{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}; vkCmdClearColorImage(c, t.i, GEN, &z, 1, &r); } }
    });
    std::vector<VkDescriptorImageInfo> ii(32);
    for (int i = 0; i < 32; i++) ii[i] = {(i == T_DEP || i < 4) ? sNear : sLin, T[i < T_COUNT ? i : 0].v, GEN};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds, 0, 0, 32, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, ii.data()}; vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
}
void mkSwap() {
    if (!surf) return;
    VkSurfaceCapabilitiesKHR cap; VK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &cap));
    int w, h; SDL_GetWindowSizeInPixels(win, &w, &h);
    scExt = cap.currentExtent.width != ~0u ? cap.currentExtent : VkExtent2D{std::clamp((uint32_t)w, cap.minImageExtent.width, cap.maxImageExtent.width), std::clamp((uint32_t)h, cap.minImageExtent.height, cap.maxImageExtent.height)};
    uint32_t n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data());
    VkSurfaceFormatKHR sf = f[0]; for (auto& x : f) if ((x.format == VK_FORMAT_B8G8R8A8_UNORM || x.format == VK_FORMAT_R8G8B8A8_UNORM) && x.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = x; break; }
    vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> pm(n); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, pm.data());
    VkPresentModeKHR m = VK_PRESENT_MODE_FIFO_KHR; if (!vsync_) for (auto want : {VK_PRESENT_MODE_MAILBOX_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR}) if (std::find(pm.begin(), pm.end(), want) != pm.end()) m = want;
    VkSwapchainCreateInfoKHR ci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR}; ci.surface = surf; ci.minImageCount = std::max(3u, cap.minImageCount); if (cap.maxImageCount) ci.minImageCount = std::min(ci.minImageCount, cap.maxImageCount);
    ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = scExt; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.preTransform = cap.currentTransform; ci.compositeAlpha = (cap.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR; ci.presentMode = m; ci.clipped = 1; ci.oldSwapchain = sc;
    VkSwapchainKHR ns; VK(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns;
    vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data());
    for (auto s : scSem) vkDestroySemaphore(dev, s, 0);
    scSem.resize(n);
    for (auto& s : scSem) { VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO}; VK(vkCreateSemaphore(dev, &si, 0, &s)); }
}
// marcas que a propria placa grava ao terminar cada etapa (VK_AMD_buffer_marker): se ela travar, sabemos onde
PFN_vkCmdWriteBufferMarkerAMD fMarca = nullptr; Buf marcas; std::vector<const char*> etapa[FIF]; int cenaN[7] = {};
} // namespace
[[noreturn]] static void erroVk(VkResult r, int linha, const char* chamada) {
    static bool ja = false; if (ja) exit(1); ja = true; std::string s; char b[512]; auto L = [&](auto... a) { snprintf(b, sizeof b, a...); s += b; };
    L("Carnificina - erro de video\nerro Vulkan %d na linha %d: %s\n", (int)r, linha, chamada);
    if (pd) { VkPhysicalDeviceDriverProperties dr{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES}; VkPhysicalDeviceProperties2 p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &dr}; vkGetPhysicalDeviceProperties2(pd, &p); L("placa: %s\ndriver: %s %s\n", p.properties.deviceName, dr.driverName, dr.driverInfo); }
    L("ray tracing: %s\ncena: %d pecas, %d pessoas, %d gotas, %d manchas, %d particulas, %d luzes, quadro %d\n", tlas ? "sim" : "nao", cenaN[0], cenaN[1], cenaN[2], cenaN[3], cenaN[4], cenaN[5], cenaN[6]);
    if (!marcas.p) L("etapa: este driver nao informa\n");
    else for (int f = 0; f < FIF; f++) { uint32_t n = ((volatile uint32_t*)marcas.p)[f * 16]; if (n < etapa[f].size()) L("etapa: parou em \"%s\" (%u de %zu prontas, fila %d)\n", etapa[f][n], n, etapa[f].size(), f); else if (etapa[f].size()) L("etapa: fila %d terminou\n", f); }
    const char* base = SDL_GetBasePath(); std::string arq = std::string(base ? base : "") + "erro-video.txt"; FILE* f = semJanela ? nullptr : fopen(arq.c_str(), "w"); if (f) { fwrite(s.data(), 1, s.size(), f); fclose(f); s += "\nIsto foi salvo em erro-video.txt, na pasta do jogo."; }
    falha("%s\n", s.c_str()); exit(1);
}
static int interno(int n, float e) { return std::max(2, (int)std::lround(n * e) & ~1); }
bool Renderer::init(SDL_Window* w_, int w, int h, bool vs, bool noRT, bool validate, int gpu) {
    win = w_; vsync_ = vs; W = w; H = h; RW = interno(W, escala); RH = interno(H, escala);
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.pApplicationName = "Carnificina"; app.apiVersion = VK_API_VERSION_1_3;
    std::vector<const char*> ex, ly;
    if (win) { uint32_t n; auto e = SDL_Vulkan_GetInstanceExtensions(&n); ex.assign(e, e + n); }
    if (validate) {
        uint32_t n = 0; vkEnumerateInstanceLayerProperties(&n, 0); std::vector<VkLayerProperties> l(n); vkEnumerateInstanceLayerProperties(&n, l.data());
        for (auto& x : l) if (!strcmp(x.layerName, "VK_LAYER_KHRONOS_validation")) ly.push_back("VK_LAYER_KHRONOS_validation");
        if (ly.empty()) fprintf(stderr, "aviso: camada de validacao nao instalada (pacote vulkan-validation-layers)\n");
    }
    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ci.pApplicationInfo = &app; ci.enabledExtensionCount = ex.size(); ci.ppEnabledExtensionNames = ex.data(); ci.enabledLayerCount = ly.size(); ci.ppEnabledLayerNames = ly.data();
    VK(vkCreateInstance(&ci, 0, &inst));
    if (win && !SDL_Vulkan_CreateSurface(win, inst, 0, &surf)) { falha("surface: %s\n", SDL_GetError()); return false; }
    uint32_t n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> ps(n); vkEnumeratePhysicalDevices(inst, &n, ps.data());
    int best = -1;
    for (uint32_t i = 0; i < n; i++) {
        VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(ps[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
        int s = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if ((int)i == gpu) s = 9;
        if (s > best) { best = s; pd = ps[i]; gpuName = p.deviceName; tsPeriod = p.limits.timestampPeriod; }
    }
    if (best < 0) { falha("Nenhuma GPU com Vulkan 1.3\n"); return false; }
    vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &n, 0); std::vector<VkQueueFamilyProperties> qs(n); vkGetPhysicalDeviceQueueFamilyProperties(pd, &n, qs.data());
    qf = ~0u;
    for (uint32_t i = 0; i < n; i++) { VkBool32 ok = 1; if (surf) vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, surf, &ok); if (ok && (qs[i].queueFlags & 3) == 3) { qf = i; break; } }
    if (qf == ~0u) { falha("Sem fila grafica com apresentacao\n"); return false; }
    vkEnumerateDeviceExtensionProperties(pd, 0, &n, 0); std::vector<VkExtensionProperties> ep(n); vkEnumerateDeviceExtensionProperties(pd, 0, &n, ep.data());
    auto has = [&](const char* s) { for (auto& e : ep) if (!strcmp(e.extensionName, s)) return true; return false; };
    std::vector<const char*> de; if (win) de.push_back("VK_KHR_swapchain");
    rt = !noRT && has("VK_KHR_ray_query") && has("VK_KHR_acceleration_structure");
    if (rt) for (auto e : {"VK_KHR_ray_query", "VK_KHR_acceleration_structure", "VK_KHR_deferred_host_operations"}) de.push_back(e);
    bool temMarca = has(VK_AMD_BUFFER_MARKER_EXTENSION_NAME); if (temMarca) de.push_back(VK_AMD_BUFFER_MARKER_EXTENSION_NAME);
    VkPhysicalDeviceRayQueryFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR}; rq.rayQuery = 1;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR as{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq}; as.accelerationStructure = 1;
    VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES}; v13.dynamicRendering = v13.synchronization2 = v13.maintenance4 = 1; v13.shaderDemoteToHelperInvocation = 1; if (rt) v13.pNext = &as;
    VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &v13}; v12.bufferDeviceAddress = v12.scalarBlockLayout = v12.descriptorIndexing = v12.runtimeDescriptorArray = v12.shaderSampledImageArrayNonUniformIndexing = v12.hostQueryReset = 1;
    VkPhysicalDeviceVulkan11Features v11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, &v12}; v11.shaderDrawParameters = 1;
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v11}; f2.features.shaderStorageImageWriteWithoutFormat = f2.features.samplerAnisotropy = f2.features.shaderInt64 = f2.features.independentBlend = f2.features.shaderSampledImageArrayDynamicIndexing = f2.features.shaderStorageImageArrayDynamicIndexing = 1;
    float pr = 1; VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, 0, 0, qf, 1, &pr};
    VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2}; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = de.size(); di.ppEnabledExtensionNames = de.data();
    VK(vkCreateDevice(pd, &di, 0, &dev)); vkGetDeviceQueue(dev, qf, 0, &q);
    if (rt) {
#define GP(v, n) v = (decltype(v))vkGetDeviceProcAddr(dev, #n)
        GP(fCreateAS, vkCreateAccelerationStructureKHR); GP(fSizes, vkGetAccelerationStructureBuildSizesKHR); GP(fBuild, vkCmdBuildAccelerationStructuresKHR); GP(fAddr, vkGetAccelerationStructureDeviceAddressKHR);
    }
    if (temMarca) { fMarca = (PFN_vkCmdWriteBufferMarkerAMD)vkGetDeviceProcAddr(dev, "vkCmdWriteBufferMarkerAMD"); marcas = mkBuf(256, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true); memset(marcas.p, 0, 256); }
    VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, 0, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, qf}; VK(vkCreateCommandPool(dev, &pi, 0, &pool));
    VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, 0, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, FIF}; VK(vkAllocateCommandBuffers(dev, &ca, cbs));
    for (int i = 0; i < FIF; i++) {
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, 0, VK_FENCE_CREATE_SIGNALED_BIT}; vkCreateFence(dev, &fi, 0, &fen[i]);
        VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO}; vkCreateSemaphore(dev, &si, 0, &acq[i]);
        VkQueryPoolCreateInfo qc{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, 0, 0, VK_QUERY_TYPE_TIMESTAMP, MAXQ}; vkCreateQueryPool(dev, &qc, 0, &qp[i]);
        ring[i] = mkBuf(48u << 20, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
    }
    VkSamplerCreateInfo sm{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO}; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sm.maxLod = 16; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; vkCreateSampler(dev, &sm, 0, &sLin);
    auto s2 = sm; s2.magFilter = s2.minFilter = VK_FILTER_NEAREST; s2.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST; vkCreateSampler(dev, &s2, 0, &sNear);
    s2 = sm; s2.compareEnable = 1; s2.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; vkCreateSampler(dev, &s2, 0, &sCmp);
    s2 = sm; s2.addressModeU = s2.addressModeV = s2.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; s2.anisotropyEnable = 1; s2.maxAnisotropy = 16; s2.mipLodBias = -.35f; vkCreateSampler(dev, &s2, 0, &sRep);

    VkDescriptorSetLayoutBinding b[7]{}; int cnt[7] = {32, 8, 2, 1, 1, 2, 1};
    for (int i = 0; i < 7; i++) { b[i].binding = i; b[i].descriptorCount = cnt[i]; b[i].stageFlags = VK_SHADER_STAGE_ALL; b[i].descriptorType = i == 5 ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : i == 6 ? VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; }
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, 0, 0, rt ? 7u : 6u, b}; VK(vkCreateDescriptorSetLayout(dev, &li, 0, &dsl));
    VkPushConstantRange pcr{VK_SHADER_STAGE_ALL, 0, sizeof(PC)}; VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, 0, 0, 1, &dsl, 1, &pcr}; VK(vkCreatePipelineLayout(dev, &pli, 0, &pl));
    VkDescriptorPoolSize sz[3]{{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 64}, {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 4}, {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1}};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, 0, 0, 1, rt ? 3u : 2u, sz}; VK(vkCreateDescriptorPool(dev, &dpi, 0, &dp));
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, 0, dp, 1, &dsl}; VK(vkAllocateDescriptorSets(dev, &dai, &ds));

    auto H16 = VK_FORMAT_R16G16B16A16_SFLOAT; auto R8 = VK_FORMAT_R8G8B8A8_UNORM; auto BK = VK_CULL_MODE_BACK_BIT; auto LE = VK_COMPARE_OP_LESS_OR_EQUAL;
    std::vector<VkFormat> gb{R8, H16, R8, H16}, gd{R8, H16, R8}; auto full = M(s_full);
    pMeshZ = gfx(M(s_meshv), 0, {{}, true, true, false, VkCullModeFlags(BK)}); pMesh = gfx(M(s_meshv), M(s_meshf), {gb, true, true, false, VkCullModeFlags(BK), VK_COMPARE_OP_GREATER_OR_EQUAL}); pChar = gfx(M(s_charv), M(s_charf), {gb, true, true, false, VkCullModeFlags(BK)});
    pMeshS = gfx(M(s_msv), 0, {{}, true, true, true, 0, LE}); pCharS = gfx(M(s_csv), M(s_csf), {{}, true, true, true, 0, LE});
    pDrop = gfx(M(s_dropv), M(s_dropf), {gb, true}); pDecal = gfx(M(s_decv), M(s_decf), {gd, false, false, false, VK_CULL_MODE_FRONT_BIT, VK_COMPARE_OP_GREATER, 1});
    pAO = gfx(full, M(s_ao), {{VK_FORMAT_R8_UNORM}}); pVol = gfx(full, M(s_vol), {{H16}});
    pLight = gfx(full, rt ? M(s_lightrt) : M(s_light), {{H16}});
    pRefl = gfx(full, rt ? M(s_reflrt) : M(s_refl), {{H16}});
    if (rt) pGI = gfx(full, M(s_gi), {{H16, H16}});
    pGB = gfx(full, M(s_giblur), {{H16}}); pExpo = gfx(full, M(s_expo), {{H16}}); pMB = gfx(full, M(s_mblur), {{H16}});
    PD pt{{H16}}; pt.blend = 2; pPart = gfx(M(s_partv), M(s_partf), pt); pTAA = gfx(full, M(s_taa), {{H16}}); pBlD = gfx(full, M(s_bloom), {{H16}});
    pt.blend = 3; pBlU = gfx(full, M(s_bloom), pt); pTone = gfx(full, M(s_tone), {{R8}}); PD ph{{R8}}; ph.blend = 1; pHud = gfx(M(s_hudv), M(s_hudf), ph);
    VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cp.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_COMPUTE_BIT, M(s_gen), "main"}; cp.layout = pl; VK(vkCreateComputePipelines(dev, 0, 1, &cp, 0, &pGen));
    mkTargets(RW, RH, W, H); mkSwap();
    return true;
}

static void upImg(Img& o, const void* data, size_t n, int d) {
    Buf s = mkBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(s.p, data, n);
    once([&](VkCommandBuffer c) { trans(c, o.i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, GEN); VkBufferImageCopy r{}; r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; r.imageExtent = {(uint32_t)o.w, (uint32_t)o.h, (uint32_t)d}; vkCmdCopyBufferToImage(c, s.b, o.i, GEN, 1, &r); });
    freeBuf(s);
}
void Renderer::upload(const Mesh rigid[R_N], const HumanAsset hu[NVAR], const Level& L) {
    std::vector<Vtx> v; std::vector<uint32_t> i;
    auto add = [&](const Mesh& m) { Range r{(uint32_t)i.size(), (uint32_t)m.i.size(), (int32_t)v.size()}; v.insert(v.end(), m.v.begin(), m.v.end()); i.insert(i.end(), m.i.begin(), m.i.end()); return r; };
    for (int k = 0; k < R_N; k++) { Mesh m = k == R_WORLD ? L.mesh : rigid[k]; if (k == R_WORLD) blocos = emBlocos(m); else ordena(m); rr[k] = add(m); }
    std::vector<Mesh> hm(NVAR * 3); { std::vector<std::thread> th; for (int q = 0; q < 6; q++) th.emplace_back([&, q] { for (int k = q; k < NVAR * 3; k += 6) { int a = k / 3; hm[k] = k % 3 == 0 ? hu[a].lod0 : k % 3 == 1 ? hu[a].lod1 : hu[a].lodM; ordena(hm[k]); } }); for (auto& t : th) t.join(); }
    for (int k = 0; k < NVAR * 3; k++) hr[k / 3][k % 3] = add(hm[k]);
    VkBufferUsageFlags as = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | (rt ? VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR : 0);
    size_t nv = v.size() * sizeof(Vtx), ni = i.size() * 4;
    vb = mkBuf(nv, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | as, false); ib = mkBuf(ni, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | as, false);
    Buf s = mkBuf(nv + ni, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(s.p, v.data(), nv); memcpy(s.p + nv, i.data(), ni);
    once([&](VkCommandBuffer c) { VkBufferCopy a{0, 0, nv}, b{nv, 0, ni}; vkCmdCopyBuffer(c, s.b, vb.b, 1, &a); vkCmdCopyBuffer(c, s.b, ib.b, 1, &b); bar(c); });
    freeBuf(s);
    printf("geometria: %zu vertices, %zu triangulos (humano: %zu tri)\n", v.size(), i.size() / 3, hu[0].lod0.i.size() / 3);
    auto U = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    { std::vector<int16_t> o; buildOrgaos(o); orgaos = mkImg(ORG_X, ORG_Y, VK_FORMAT_R16G16B16A16_SNORM, U, ORG_Z); upImg(orgaos, o.data(), o.size() * 2, ORG_Z); }
    for (int a = 0; a < NVAR; a++) { sdf[a] = mkImg(SDF_X, SDF_Y, VK_FORMAT_R16G16_SNORM, U, SDF_Z); upImg(sdf[a], hu[a].sdf.data(), hu[a].sdf.size() * 2, SDF_Z); }
    gi = mkImg(L.gx, L.gy, VK_FORMAT_R32G32B32A32_SFLOAT, U, L.gz * 6); upImg(gi, L.gi.data(), L.gi.size() * 4, L.gz * 6);
    gmin = v4(L.gridMin, 0); gdim = {(float)L.gx, (float)L.gy, (float)L.gz, 0};
    shadow = mkImg(SHRES, SHRES, VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, 1, MAXL, 1, true);
    { // 4K ocupa uns 3 GB: usa a memoria livre agora (nao so a total) para decidir
        uint32_t n = 0; vkEnumerateDeviceExtensionProperties(pd, 0, &n, 0); std::vector<VkExtensionProperties> ex(n); vkEnumerateDeviceExtensionProperties(pd, 0, &n, ex.data()); bool has = false; for (auto& e : ex) has |= !strcmp(e.extensionName, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
        VkPhysicalDeviceMemoryBudgetPropertiesEXT bu{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT}; VkPhysicalDeviceMemoryProperties2 mp{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2, has ? &bu : nullptr}; vkGetPhysicalDeviceMemoryProperties2(pd, &mp);
        VkDeviceSize vr = 0; auto& P = mp.memoryProperties; for (uint32_t k = 0; k < P.memoryHeapCount; k++) if (P.memoryHeaps[k].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) vr = std::max(vr, has ? bu.heapBudget[k] - std::min(bu.heapBudget[k], bu.heapUsage[k]) : P.memoryHeaps[k].size * 6 / 10);
        if (vr < (3800ull << 20)) TEXRES = 2048;
        printf("texturas: %dx%d, relevo de 16 bits (%llu MB de video livres)\n", TEXRES, TEXRES, (unsigned long long)(vr >> 20));
    }
    int mips = 1 + (int)std::log2(TEXRES); int mk = 0;
    for (auto& m : mats) m = mkImg(TEXRES, TEXRES, mk++ ? VK_FORMAT_R16G16B16A16_UNORM : VK_FORMAT_R8G8B8A8_UNORM, // relevo em 16 bits
         U | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, 1, NLAY, mips);
    VkDescriptorImageInfo a3[8], am[2], as_[2]{{0, mats[0].layers[0], GEN}, {0, mats[1].layers[0], GEN}}, sh1{sCmp, shadow.v, GEN}, sh2{sNear, shadow.v, GEN};
    for (int k = 0; k < 8; k++) a3[k] = {sLin, k < NVAR ? sdf[k].v : k == 6 ? orgaos.v : gi.v, GEN};
    for (int k = 0; k < 2; k++) am[k] = {sRep, mats[k].v, GEN};
    auto W_ = [&](int b, int n, VkDescriptorImageInfo* p, VkDescriptorType t = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER) { return VkWriteDescriptorSet{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds, (uint32_t)b, 0, (uint32_t)n, t, p, 0, 0}; };
    VkWriteDescriptorSet w[5]{W_(1, 8, a3), W_(2, 2, am), W_(3, 1, &sh1), W_(4, 1, &sh2), W_(5, 2, as_, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)}; vkUpdateDescriptorSets(dev, 5, w, 0, 0);
    if (rt) {
        VkAccelerationStructureGeometryKHR g{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR}; g.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR; g.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
        auto& t = g.geometry.triangles; t = {VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR}; t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT; t.vertexData.deviceAddress = vb.a; t.vertexStride = sizeof(Vtx); t.maxVertex = L.mesh.v.size() - 1; t.indexType = VK_INDEX_TYPE_UINT32; t.indexData.deviceAddress = ib.a;
        auto build = [&](VkAccelerationStructureTypeKHR ty, VkAccelerationStructureGeometryKHR& ge, uint32_t cnt, VkAccelerationStructureKHR& o, Buf& ob) {
            VkAccelerationStructureBuildGeometryInfoKHR bi{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR}; bi.type = ty; bi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR; bi.geometryCount = 1; bi.pGeometries = &ge;
            VkAccelerationStructureBuildSizesInfoKHR sz{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR}; fSizes(dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bi, &cnt, &sz);
            ob = mkBuf(sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, false); scr = mkBuf(sz.buildScratchSize + 256, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
            VkAccelerationStructureCreateInfoKHR ci{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR}; ci.buffer = ob.b; ci.size = sz.accelerationStructureSize; ci.type = ty; VK(fCreateAS(dev, &ci, 0, &o));
            bi.dstAccelerationStructure = o; bi.scratchData.deviceAddress = (scr.a + 255) & ~255ull; VkAccelerationStructureBuildRangeInfoKHR ri{cnt, 0, 0, 0}; const auto* pr = &ri;
            once([&](VkCommandBuffer c) { fBuild(c, 1, &bi, &pr); bar(c); }); freeBuf(scr);
        };
        build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, g, L.mesh.i.size() / 3, blas, blasB);
        VkAccelerationStructureDeviceAddressInfoKHR ai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR, 0, blas};
        VkAccelerationStructureInstanceKHR in{}; in.transform.matrix[0][0] = in.transform.matrix[1][1] = in.transform.matrix[2][2] = 1; in.mask = 255; in.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR; in.accelerationStructureReference = fAddr(dev, &ai);
        instB = mkBuf(sizeof in, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR, true); memcpy(instB.p, &in, sizeof in);
        VkAccelerationStructureGeometryKHR gi_{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR}; gi_.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR; gi_.geometry.instances = {VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR}; gi_.geometry.instances.data.deviceAddress = instB.a;
        build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, gi_, 1, tlas, tlasB);
        VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR, 0, 1, &tlas}; VkWriteDescriptorSet wd{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &wa, ds, 6, 0, 1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR}; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0);
    }
    once([&](VkCommandBuffer c) { for (auto& m : mats) trans(c, m.i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, GEN); trans(c, shadow.i, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, GEN); });
    for (int l = 0; l < NLAY; l++) for (int y = 0; y < TEXRES; y += 512) once([&](VkCommandBuffer c) { // uma submissão por faixa: evita travar a GPU
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, pGen); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, 0); int p[3] = {l, TEXRES, y}; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_ALL, 0, 12, p); vkCmdDispatch(c, TEXRES / 8, 64, 1);
    });
    once([&](VkCommandBuffer c) {
        bar(c);
        for (int k = 1; k < mips; k++) { for (auto& m : mats) { VkImageBlit b{}; b.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, (uint32_t)k - 1, 0, NLAY}; b.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, (uint32_t)k, 0, NLAY}; b.srcOffsets[1] = {TEXRES >> (k - 1), TEXRES >> (k - 1), 1}; b.dstOffsets[1] = {TEXRES >> k, TEXRES >> k, 1}; vkCmdBlitImage(c, m.i, GEN, m.i, GEN, 1, &b, VK_FILTER_LINEAR); } bar(c); }
    });
}

void Renderer::resize(int w, int h) {
    vkDeviceWaitIdle(dev);
    if (w != W || h != H) { W = w; H = h; RW = interno(W, escala); RH = interno(H, escala); for (auto& t : T) freeImg(t); mkTargets(RW, RH, W, H); frameNo = 0; }
    mkSwap();
}
void Renderer::nitidez(float e) { if (e == escala) return; escala = e; vkDeviceWaitIdle(dev); RW = interno(W, e); RH = interno(H, e); for (auto& t : T) freeImg(t); mkTargets(RW, RH, W, H); frameNo = 0; }

void Renderer::frame(Scene& s, const char* shot) {
    const int OW = this->W, OH = this->H, W = RW, H = RH;
    int fi = frameNo % FIF; auto c = cbs[fi];
    VK(vkWaitForFences(dev, 1, &fen[fi], 1, ~0ull));
    if (qn[fi].size() > 1) {
        uint64_t t[MAXQ]; if (vkGetQueryPoolResults(dev, qp[fi], 0, qn[fi].size(), sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
            times.resize(qn[fi].size()); cru.assign(qn[fi].size(), 0);
            for (size_t k = 1; k < qn[fi].size(); k++) { double ms = (t[k] - t[k - 1]) * tsPeriod * 1e-6; cru[k - 1] = ms; auto& o = times[k - 1]; if (o.first != qn[fi][k]) o = {qn[fi][k], ms}; else o.second += (ms - o.second) * .05; }
            double ms = (t[qn[fi].size() - 1] - t[0]) * tsPeriod * 1e-6; cru.back() = ms; auto& o = times.back(); if (o.first != "GPU TOTAL") o = {"GPU TOTAL", ms}; else o.second += (ms - o.second) * .05;
        }
    }
    uint32_t si = 0; bool pres = sc != 0;
    if (pres) { VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, acq[fi], 0, &si); if (r == VK_ERROR_OUT_OF_DATE_KHR) { vkDeviceWaitIdle(dev); mkSwap(); return; } if (r < 0) erroVk(r, __LINE__, "vkAcquireNextImageKHR"); }
    vkResetFences(dev, 1, &fen[fi]);

    // ---- dados do quadro
    size_t off = 0; Buf& R = ring[fi];
    auto push = [&](const void* d, size_t n) -> uint64_t { off = (off + 255) & ~size_t(255); if (off + n > R.n) { falha("ring cheio\n"); exit(1); } if (n) memcpy(R.p + off, d, n); uint64_t a = R.a + off; off += n; return a; };
    static FrameData F; const float ZN = .03f;
    auto hal = [](int i, int b) { float f = 1, r = 0; while (i) { f /= b; r += f * (i % b); i /= b; } return r; };
    float jx = (hal(frameNo % 16 + 1, 2) - .5f) * 2 / W, jy = (hal(frameNo % 16 + 1, 3) - .5f) * 2 / H;
    F.view = viewOf(s.cam, s.eye); F.proj = perspRev(s.fov, (float)W / H, ZN); F.vpNJ = F.proj * F.view;
    M4 pj = F.proj; pj.m[8] += jx; pj.m[9] += jy; F.vp = pj * F.view; F.invVP = inverse(F.vp);
    bool cut = s.cut || frameNo == 0; F.prevVP = cut ? F.vpNJ : prevVP; prevVP = F.vpNJ; F.cam = v4(s.eye, 1); F.prevCam = v4(cut ? s.eye : prevEye, 1); prevEye = s.eye; s.cut = false;
    F.res = {(float)W, (float)H, 1.f / W, 1.f / H}; F.misc = {s.time, (float)(frameNo % 65536), s.dt, ZN}; F.gridMin = gmin; F.gridDim = gdim; F.fx = s.fx; F.fx2 = s.fx2;
    int nl = std::min((int)s.lights.size(), 16); F.fx2.x = nl; for (int k = 0; k < nl; k++) F.L[k] = s.lights[k];
    F.wv = vb.a; F.wi = ib.a;
    PC pc{}; pc.f = push(&F, sizeof F);
    std::vector<Inst> all; Inst id; int fs[R_N], ns[R_N], nv[R_N];
    for (int m = 0; m < R_N; m++) { fs[m] = all.size(); if (m == R_WORLD) all.push_back(id); all.insert(all.end(), s.inst[m].begin(), s.inst[m].end()); ns[m] = all.size() - fs[m]; all.insert(all.end(), s.view[m].begin(), s.view[m].end()); nv[m] = all.size() - fs[m]; }
    uint64_t aI = push(all.data(), all.size() * sizeof(Inst)), aC = push(s.chars.data(), s.chars.size() * sizeof(CharInst)), aD = push(s.drops.data(), s.drops.size() * sizeof(Drop)), aK = push(s.decals.data(), s.decals.size() * sizeof(Decal)), aP = push(s.parts.data(), s.parts.size() * sizeof(Part)), aH = push(s.hud.data(), s.hud.size() * sizeof(Quad));

    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, 0, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT}; vkResetCommandBuffer(c, 0); vkBeginCommandBuffer(c, &bi);
    vkResetQueryPool(dev, qp[fi], 0, MAXQ); qn[fi].clear();
    etapa[fi].clear(); if (marcas.p) ((volatile uint32_t*)marcas.p)[fi * 16] = 0; int cn[7] = {(int)all.size(), (int)s.chars.size(), (int)s.drops.size(), (int)s.decals.size(), (int)s.parts.size(), nl, (int)frameNo}; std::copy(cn, cn + 7, cenaN);
    auto marca = [&](const char* n) { etapa[fi].push_back(n); if (fMarca) fMarca(c, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, marcas.b, fi * 64, (uint32_t)etapa[fi].size()); };
    auto stamp = [&](const char* n) { if (*n) marca(n); vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp[fi], qn[fi].size()); qn[fi].push_back(n); };
    auto pushc = [&](uint64_t a, int x = 0, int y = 0, V4 p = {}) { pc.a = a; pc.p = p; pc.i[0] = x; pc.i[1] = y; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_ALL, 0, sizeof pc, &pc); };
    auto begin = [&](std::vector<VkImageView> col, VkImageView dep, int w, int h, bool clear, float cd = 0, bool mantemZ = false) {
        std::vector<VkRenderingAttachmentInfo> a(col.size()); for (size_t k = 0; k < col.size(); k++) { a[k] = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO}; a[k].imageView = col[k]; a[k].imageLayout = GEN; a[k].loadOp = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD; a[k].storeOp = VK_ATTACHMENT_STORE_OP_STORE; }
        VkRenderingAttachmentInfo d{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO}; d.imageView = dep; d.imageLayout = GEN; d.loadOp = clear && !mantemZ ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD; d.storeOp = VK_ATTACHMENT_STORE_OP_STORE; d.clearValue.depthStencil.depth = cd;
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO}; ri.renderArea.extent = {(uint32_t)w, (uint32_t)h}; ri.layerCount = 1; ri.colorAttachmentCount = a.size(); ri.pColorAttachments = a.data(); ri.pDepthAttachment = dep ? &d : 0; vkCmdBeginRendering(c, &ri);
        VkViewport v{0, (float)h, (float)w, -(float)h, 0, 1}; VkRect2D r{{0, 0}, {(uint32_t)w, (uint32_t)h}}; vkCmdSetViewport(c, 0, 1, &v); vkCmdSetScissor(c, 0, 1, &r);
    };
    auto end = [&](bool espera = true) { vkCmdEndRendering(c); if (espera) bar(c); };
    auto bind = [&](VkPipeline p) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); };
    auto fsq = [&](VkPipeline p, int target, int x = 0, int y = 0, V4 v = {}, bool clr = false, bool espera = true) { begin({T[target].v}, 0, T[target].w, T[target].h, clr); bind(p); pushc(0, x, y, v); vkCmdDraw(c, 3, 1, 0, 0); end(espera); };
    vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, 0); VkDeviceSize z = 0; vkCmdBindVertexBuffers(c, 0, 1, &vb.b, &z); vkCmdBindIndexBuffer(c, ib.b, 0, VK_INDEX_TYPE_UINT32);
    auto outCone = [](V3 d, V3 ax, float ca) { float t = dot(d, ax), q = std::sqrt(std::max(0.f, dot(d, d) - t * t)); return q * ca - t * std::sqrt(1 - ca * ca) > 1.5f; }; // corpo (raio 1,5 m) fora do cone
    float diag = std::tan(s.fov * .5f) * std::sqrt(1 + (float)W * W / ((float)H * H)), coneCos = 1 / std::sqrt(1 + diag * diag);
    auto chp = [&](const CharInst& ch) { return mulP(ch.b[(int)ch.misc.w], REST[BONES[(int)ch.misc.w].a]); };
    stamp("");
    auto mundo = [&](const M4& vp) { for (size_t k = 0; k < blocos.size();) { if (foraDaVista(vp, blocos[k])) { k++; continue; } uint32_t f = blocos[k].first, n = 0; for (; k < blocos.size() && !foraDaVista(vp, blocos[k]); k++) n += blocos[k].count; vkCmdDrawIndexed(c, n, 1, rr[R_WORLD].first + f, rr[R_WORLD].base, fs[R_WORLD]); } };
    // ---- sombras
    int layerDone = -1; static uint64_t feita[64]; if (frameNo == 0) std::fill(feita, feita + 64, 0);
    auto mistura = [](uint64_t h, const void* d, size_t n) { const char* p = (const char*)d; for (; n >= 8; n -= 8, p += 8) { uint64_t x; memcpy(&x, p, 8); h = (h ^ x) * 0x9E3779B97F4A7C15ull; h ^= h >> 29; } uint32_t y = 0; memcpy(&y, p, n); return (h ^ y) * 0x9E3779B97F4A7C15ull; };
    std::vector<uint64_t> hch(s.chars.size()); for (size_t k = 0; k < hch.size(); k++) { auto& a = s.chars[k]; uint64_t h = mistura(k + 1, a.b, sizeof a.b); h = mistura(h, (const char*)&a + sizeof a.b * 2, sizeof a - sizeof a.b * 2); hch[k] = h; } // tudo menos a pose do quadro anterior
    for (int l = 0; l < nl; l++) {
        int ly = (int)F.L[l].sh.x; if (ly < 0 || ly == layerDone) continue; layerDone = ly;
        V3 lp{F.L[l].posR.x, F.L[l].posR.y, F.L[l].posR.z}, ld{F.L[l].dirC.x, F.L[l].dirC.y, F.L[l].dirC.z}; std::vector<int> quem; uint64_t hs = mistura(7, &F.L[l].vp, sizeof F.L[l].vp);
        for (size_t k = 0; k < s.chars.size(); k++) { V3 d = chp(s.chars[k]) - lp; if (len(d) > F.L[l].posR.w + 1 || outCone(d, ld, F.L[l].dirC.w)) continue; quem.push_back(k); hs = mistura(hs, &hch[k], 8); }
        for (int m = 0; m < R_N; m++) for (int k = 0; k < ns[m]; k++) { auto& a = all[fs[m] + k]; V3 d = V3{a.m.m[12], a.m.m[13], a.m.m[14]} - lp; if (m != R_WORLD && len(d) < F.L[l].posR.w + 2) { hs = mistura(hs, &a.m, sizeof a.m); hs = mistura(hs, &m, 4); } }
        if (feita[ly] == hs) continue; feita[ly] = hs;
        begin({}, shadow.layers[ly], SHRES, SHRES, true, 1.f); bind(pMeshS); pushc(aI, l);
        mundo(F.L[l].vp); for (int m = 0; m < R_N; m++) if (ns[m] && m != R_WORLD) vkCmdDrawIndexed(c, rr[m].count, ns[m], rr[m].first, rr[m].base, fs[m]);
        bind(pCharS); pushc(aC, l);
        for (int k : quem) { auto& r = hr[(int)s.chars[k].info.z][1]; vkCmdDrawIndexed(c, r.count, 1, r.first, r.base, k); }
        vkCmdEndRendering(c);
    }
    bar(c); stamp("SOMBRAS");
    // ---- G-buffer
    auto cenario = [&] { pushc(aI); for (int m = R_N - 1; m > 0; m--) if (ns[m]) vkCmdDrawIndexed(c, rr[m].count, ns[m], rr[m].first, rr[m].base, fs[m]); mundo(F.vp); };
    begin({}, T[T_DEP].v, W, H, true, 0.f); bind(pMeshZ); cenario(); end(); // só a profundidade: depois ninguém pinta o que vai ficar coberto
    begin({T[T_ALB].v, T[T_NRM].v, T[T_MAT].v, T[T_VEL].v}, T[T_DEP].v, W, H, true, 0.f, true); bind(pMesh); pushc(aI); for (int m = R_N - 1; m >= 0; m--) if (nv[m] > ns[m]) vkCmdDrawIndexed(c, rr[m].count, nv[m] - ns[m], rr[m].first, rr[m].base, fs[m] + ns[m]); // arma e mãos primeiro: tampam o resto
    bind(pChar); pushc(aC);
    std::vector<std::pair<float, int>> fila; for (size_t k = 0; k < s.chars.size(); k++) { V3 d = chp(s.chars[k]) - s.eye; if (!outCone(d, -s.cam.c[2], coneCos)) fila.push_back({len(d), (int)k}); } std::sort(fila.begin(), fila.end()); // do mais perto para o mais longe
    for (auto [dist, k] : fila) { auto& r = hr[(int)s.chars[k].info.z][dist > 8 ? 1 : dist > 2.6f ? 2 : 0]; vkCmdDrawIndexed(c, r.count, 1, r.first, r.base, k); }
    stamp("PESSOAS"); bind(pMesh); cenario();
    if (!s.drops.empty()) { bind(pDrop); pushc(aD); vkCmdDraw(c, 6, s.drops.size(), 0, 0); marca("GOTAS"); }
    end(); stamp("CENARIO");
    begin({T[T_ALB].v, T[T_NRM].v, T[T_MAT].v}, 0, W, H, false); if (!s.decals.empty()) { bind(pDecal); pushc(aK); vkCmdDraw(c, 36, s.decals.size(), 0, 0); } end(); stamp("DECALQUES");
    // oclusão, neblina e raios não dependem um do outro: a placa faz os três ao mesmo tempo
    fsq(pAO, T_AO, 0, 0, {}, false, false); marca("OCLUSAO"); fsq(pVol, T_VOL, 0, 0, {}, false, false); marca("NEBLINA"); int gc = T_GH0 + frameNo % 2, gp = T_GH0 + (frameNo + 1) % 2;
    if (rt) { begin({T[gc].v, T[T_GN].v}, 0, T[gc].w, T[gc].h, false); bind(pGI); pushc(0, gp, 0, {cut ? 1.f : 0.f}); vkCmdDraw(c, 3, 1, 0, 0); end(false); marca("RAIOS"); }
    int cur = T_HIST + frameNo % 2, prv = T_HIST + (frameNo + 1) % 2; fsq(pRefl, T_RFL, prv, 0, {}, false, false);
    bar(c); stamp(rt ? "RAIOS E REFLEXO" : "NEBLINA E AO");
    if (rt) { fsq(pGB, T_GI, gc, 1); fsq(pGB, T_GB, T_GI, 2); fsq(pGB, T_GI, T_GB, 4); stamp("LUZ REBATIDA"); }
    fsq(pLight, T_HDR, prv); stamp(rt ? "LUZ + RT" : "LUZ");
    if (!s.parts.empty()) { begin({T[T_HDR].v}, 0, W, H, false); bind(pPart); pushc(aP); vkCmdDraw(c, 6, s.parts.size(), 0, 0); end(); } stamp("PARTICULAS");
    fsq(pTAA, cur, prv, 0, {cut ? 1.f : 0.f}); stamp("TAA");
    fsq(pMB, T_MB, cur, 0, {cut ? 1.f : 0.f}); cur = T_MB;
    for (int k = 0; k < NBLOOM; k++) { int sr = k ? T_BLOOM + k - 1 : cur; fsq(pBlD, T_BLOOM + k, sr, 0, {1.f / T[sr].w, 1.f / T[sr].h}); }
    for (int k = NBLOOM - 1; k > 0; k--) { int sr = T_BLOOM + k; fsq(pBlU, T_BLOOM + k - 1, sr, 1, {1.f / T[sr].w, 1.f / T[sr].h}); }
    int ec = T_EX0 + frameNo % 2; fsq(pExpo, ec, T_EX0 + (frameNo + 1) % 2, 0, {cut ? 1.f : 0.f});
    fsq(pTone, T_LDR, cur, ec);
    if (!s.hud.empty()) { begin({T[T_LDR].v}, 0, OW, OH, false); bind(pHud); pushc(aH, 0, 0, {1.f / OW, 1.f / OH, 0, 0}); vkCmdDraw(c, 6, s.hud.size(), 0, 0); end(); }
    stamp("BLOOM + POS");
    if (pres) {
        trans(c, scImg[si], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageBlit b{}; b.srcSubresource = b.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; b.srcOffsets[1] = {OW, OH, 1}; b.dstOffsets[1] = {(int)scExt.width, (int)scExt.height, 1};
        vkCmdBlitImage(c, T[T_LDR].i, GEN, scImg[si], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);
        trans(c, scImg[si], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    }
    if (shot) {
        if (readback.n < size_t(OW * OH * 4)) { if (readback.b) { vkDeviceWaitIdle(dev); freeBuf(readback); } readback = mkBuf(OW * OH * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true); }
        VkBufferImageCopy r{}; r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; r.imageExtent = {(uint32_t)OW, (uint32_t)OH, 1}; vkCmdCopyImageToBuffer(c, T[T_LDR].i, GEN, readback.b, 1, &r); bar(c);
    }
    VK(vkEndCommandBuffer(c));
    VkCommandBufferSubmitInfo cs{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO, 0, c};
    VkSemaphoreSubmitInfo ws{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO, 0, acq[fi], 0, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT}, ss = ws; if (pres) ss.semaphore = scSem[si];
    VkSubmitInfo2 sb{VK_STRUCTURE_TYPE_SUBMIT_INFO_2}; sb.commandBufferInfoCount = 1; sb.pCommandBufferInfos = &cs; if (pres) { sb.waitSemaphoreInfoCount = sb.signalSemaphoreInfoCount = 1; sb.pWaitSemaphoreInfos = &ws; sb.pSignalSemaphoreInfos = &ss; }
    VK(vkQueueSubmit2(q, 1, &sb, fen[fi]));
    if (shot) {
        VK(vkWaitForFences(dev, 1, &fen[fi], 1, ~0ull)); FILE* f = fopen(shot, "wb");
        if (f) { fprintf(f, "P6\n%d %d\n255\n", OW, OH); std::vector<uint8_t> o(OW * OH * 3); for (int k = 0; k < OW * OH; k++) for (int j = 0; j < 3; j++) o[k * 3 + j] = readback.p[k * 4 + j]; fwrite(o.data(), 1, o.size(), f); fclose(f); }
    }
    frameNo++;
    if (pres) { VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR}; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &scSem[si]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &si; VkResult r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR) { vkDeviceWaitIdle(dev); mkSwap(); } else if (r < 0) erroVk(r, __LINE__, "vkQueuePresentKHR"); }
}
void Renderer::shutdown() {
    vkDeviceWaitIdle(dev);
    if (sc) vkDestroySwapchainKHR(dev, sc, 0);
    if (surf) vkDestroySurfaceKHR(inst, surf, 0);
    // o restante é liberado pelo driver no fim do processo
}

// ---------------------------------------------------------------- HUD: fonte 5x7
void Scene::rect(float x, float y, float w, float h, V4 c) { uint32_t f = 1u << 30; float g; memcpy(&g, &f, 4); hud.push_back({{x, y, w, h}, c, {0, g, 0, 0}}); }
void Scene::text(float x, float y, float s, V4 c, const char* t) {
    static const std::map<char, const char*> G = {
        {'A', "01110100011000111111100011000110001"}, {'B', "11110100011000111110100011000111110"}, {'C', "01111100001000010000100001000001111"}, {'D', "11110100011000110001100011000111110"}, {'E', "11111100001000011110100001000011111"}, {'F', "11111100001000011110100001000010000"}, {'G', "01111100001000010011100011000101111"}, {'H', "10001100011000111111100011000110001"}, {'I', "11111001000010000100001000010011111"}, {'J', "00111000100001000010000101001001100"}, {'K', "10001100101010011000101001001010001"}, {'L', "10000100001000010000100001000011111"}, {'M', "10001110111010110101100011000110001"}, {'N', "10001110011010110011100011000110001"}, {'O', "01110100011000110001100011000101110"}, {'P', "11110100011000111110100001000010000"}, {'Q', "01110100011000110001101011001001101"}, {'R', "11110100011000111110101001001010001"}, {'S', "01111100001000001110000010000111110"}, {'T', "11111001000010000100001000010000100"}, {'U', "10001100011000110001100011000101110"}, {'V', "10001100011000110001100010101000100"}, {'W', "10001100011000110101101011101110001"}, {'X', "10001100010101000100010101000110001"}, {'Y', "10001100010101000100001000010000100"}, {'Z', "11111000010001000100010001000011111"},
        {'0', "01110100011001110101110011000101110"}, {'1', "00100011000010000100001000010001110"}, {'2', "01110100010000100010001000100011111"}, {'3', "11110000010000101110000010000111110"}, {'4', "00010001100101010010111110001000010"}, {'5', "11111100001111000001000010000111110"}, {'6', "01110100001000011110100011000101110"}, {'7', "11111000010001000100010000100001000"}, {'8', "01110100011000101110100011000101110"}, {'9', "01110100011000101111000010000101110"},
        {'.', "00000000000000000000000000110001100"}, {':', "00000011000110000000011000110000000"}, {'/', "00001000010001000100010001000010000"}, {'-', "00000000000000011111000000000000000"}, {'+', "00000001000010011111001000010000000"}, {'%', "11001110010001000100010001001110011"}, {'(', "00010001000100001000010000010000010"}, {')', "01000001000001000010000100010001000"}, {'!', "00100001000010000100001000000000100"}};
    for (; *t; t++, x += 6 * s) {
        auto i = G.find((char)toupper(*t)); if (i == G.end()) continue;
        uint64_t b = 0; for (int k = 0; k < 35; k++) if (i->second[k] == '1') b |= 1ull << k;
        uint32_t lo = b & ((1u << 30) - 1), hi = b >> 30; V4 g; memcpy(&g.x, &lo, 4); memcpy(&g.y, &hi, 4);
        hud.push_back({{x + s * .4f, y + s * .4f, 5 * s, 7 * s}, {0, 0, 0, c.w * .6f}, g}); hud.push_back({{x, y, 5 * s, 7 * s}, c, g});
    }
}
