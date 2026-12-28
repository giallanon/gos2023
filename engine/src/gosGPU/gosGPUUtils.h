#ifndef _gosGPUUtils_h_
#define _gosGPUUtils_h_
#include "gosGPUEnumAndDefine.h"
#include "vulkan/gosGPUVulkanEnumAndDefine.h"
#include "../gosImage/gosImageEnumAndDefine.h"

namespace gos
{
    namespace gpu
    {
        const char*     enumToString (eMemAccessMode s);
        const char*     enumToString (eGPUQueueFamily s);

        VkFormat                toVulkan (eDataFormat f);
        VkPrimitiveTopology     toVulkan (eDrawPrimitive f);
        VkCompareOp             toVulkan (eZFunc f);
        VkCompareOp             toVulkan (eStencilFunc f);
        VkStencilOp             toVulkan (eStencilOp f);
        VkFilter                toVulkan (eSamplerFilter s);
        VkFormat                toVulkan (eImageFormat fmt);
		VkBlendFactor			toVulkan (eBlendFactor f);
		VkBlendOp				toVulkan (eBlendOp f);
        VkImageLayout           toVulkan (eImageLayout s);
        VkImageLayout           toVulkan (eImageLayout s, eImageFormat fmt);
        VkAttachmentLoadOp      toVulkan (eAttachmentLoadOp s);
        VkAttachmentStoreOp     toVulkan (eAttachmentStoreOp s);
		VkComponentSwizzle		toVulkan (eTexChannelSwizzle s);

        eImageFormat            fromVulkan (VkFormat fmt);

    } //namespace gos
} //namespace gos

#endif //_gosGPUUtils_h_