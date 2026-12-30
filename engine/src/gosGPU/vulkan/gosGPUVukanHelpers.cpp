#include "gosGPUVukanHelpers.h"
#include "../gosGPU.h"
#include "../gosGPUUtils.h"
#include "../../gos/gos.h"

using namespace gos;



//*********************************************
void gos::vulkanMemoryPropertyFlagsToString (const VkMemoryPropertyFlags flags, char *s, u32 sizeof_s)
{
	assert (NULL != s);
	memset (s, 0, sizeof_s);

	sprintf_s (s, sizeof_s, "0x%08X", flags);
            
	char s2[128];
	if ((flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", DEVICE_LOCAL"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", HOST_VISIBLE"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0)		{ sprintf_s (s2, sizeof(s2), ", HOST_COHERENT"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", HOST_CACHED"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT) != 0)		{ sprintf_s (s2, sizeof(s2), ", LAZILY_ALLOCATED"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_MEMORY_PROPERTY_PROTECTED_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", PROTECTED"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_MEMORY_PROPERTY_DEVICE_COHERENT_BIT_AMD) != 0)	{ sprintf_s (s2, sizeof(s2), ", DEVICE_COHERENT_BIT_AMD"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_MEMORY_PROPERTY_DEVICE_UNCACHED_BIT_AMD) != 0)	{ sprintf_s (s2, sizeof(s2), ", DEVICE_UNCACHED_BIT_AMD"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_MEMORY_PROPERTY_RDMA_CAPABLE_BIT_NV) != 0)		{ sprintf_s (s2, sizeof(s2), ", RDMA_CAPABLE");	 strcat_s (s, sizeof_s, s2); }
}

//*********************************************
void gos::vulkanBufferUsageFlagsToString (const VkBufferUsageFlags flags, char *s, u32 sizeof_s)
{
	assert (NULL != s);
	memset (s, 0, sizeof_s);

	sprintf_s (s, sizeof_s, "0x%08X", flags);
            
	char s2[128];
	if ((flags & VK_BUFFER_USAGE_UNIFORM_TEXEL_BUFFER_BIT) != 0)	{ sprintf_s (s2, sizeof(s2), ", UNIFORM_TEXEL_BUFFER"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_STORAGE_TEXEL_BUFFER_BIT) != 0)	{ sprintf_s (s2, sizeof(s2), ", STORAGE_TEXEL_BUFFER_"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", UNIFORM_BUFFER"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", STORAGE_BUFFER"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_INDEX_BUFFER_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", INDEX_BUFFER"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", VERTEX_BUFFER"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", INDIRECT_BUFFER");	 strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) != 0)	{ sprintf_s (s2, sizeof(s2), ", SHADER_DEVICE_ADDRESS");	 strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_VIDEO_DECODE_SRC_BIT_KHR) != 0)	{ sprintf_s (s2, sizeof(s2), ", VIDEO_DECODE_SRC");	 strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_VIDEO_DECODE_DST_BIT_KHR) != 0)	{ sprintf_s (s2, sizeof(s2), ", VIDEO_DECODE_DST");	 strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_TRANSFER_SRC_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", TRANSFER_SRC"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_BUFFER_USAGE_TRANSFER_DST_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", TRANSFER_DST"); strcat_s (s, sizeof_s, s2); }
}

//*********************************************
void gos::vulkanImageUsageFlagsToString (const VkImageUsageFlags flags, char *s, u32 sizeof_s)
{
	assert (NULL != s);
	memset (s, 0, sizeof_s);

	sprintf_s (s, sizeof_s, "0x%08X", flags);
            
	char s2[128];
	if ((flags & VK_IMAGE_USAGE_SAMPLED_BIT) != 0)					{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_SAMPLED"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_STORAGE_BIT) != 0)					{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_STORAGE"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_COLOR_ATTACHMENT"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0)	{ sprintf_s (s2, sizeof(s2), ", USAGE_DEPTH_STENCIL"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT) != 0)		{ sprintf_s (s2, sizeof(s2), ", MAGE_USAGE_TRANSIENT_ATTACHMENT"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_INPUT_ATTACHMENT"); strcat_s (s, sizeof_s, s2); }
	//if ((flags & VK_IMAGE_USAGE_HOST_TRANSFER_BIT) != 0)			{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_HOST_TRANSFER");	 strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_VIDEO_DECODE_DST_BIT_KHR) != 0)		{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_VIDEO_DECODE_DST");	 strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_VIDEO_DECODE_SRC_BIT_KHR) != 0)		{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_VIDEO_DECODE_SRC");	 strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_VIDEO_DECODE_DPB_BIT_KHR) != 0)		{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_VIDEO_DECODE_DPB");	 strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_FRAGMENT_DENSITY_MAP_BIT_EXT) != 0)	{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_FRAGMENT_DENSITY_MAP");	 strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0)				{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_TRANSFER_SRC"); strcat_s (s, sizeof_s, s2); }
	if ((flags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) != 0)				{ sprintf_s (s2, sizeof(s2), ", IMAGE_USAGE_TRANSFER_DST"); strcat_s (s, sizeof_s, s2); }
}

/*************************************************************************************+
 * 
 * VkInstanceValidationLayersList
 * 
 * 
 ************************************/
void VkInstanceValidationLayersList::build (gos::Allocator *allocatorIN)
{
    this->free();
    u32 nElem;
    vkEnumerateInstanceLayerProperties(&nElem, nullptr);
    if (nElem)
    {
        this->alloc (allocatorIN, nElem);
        vkEnumerateInstanceLayerProperties(&nElem, this->_getRawBuffer());
    }            
}
        
void VkInstanceValidationLayersList::printInfo () const
{
    gos::logger::log_3 ("available validation layers (%d):\n", getCount());
    gos::logger::inc_indent();
    for (u32 i=0; i<getCount(); i++)
        gos::logger::log_3 ("[%s]  ", get(i)->layerName);
    gos::logger::log_3 ("\n");
    gos::logger::dec_indent();    
}

u32 VkInstanceValidationLayersList::find (const char *layerName) const
{
    for (u32 i=0; i<getCount(); i++)
    {
        if (strcasecmp(layerName, get(i)->layerName) == 0)
            return i;
    }
    return u32MAX;
}


/*************************************************************************************+
 * 
 * VkInstanceExtensionList
 * 
 * 
 ************************************/
void VkInstanceExtensionList::build (gos::Allocator *allocatorIN)
{
    this->free();
    u32 nElem;
    vkEnumerateInstanceExtensionProperties(nullptr, &nElem, nullptr);
    if (nElem)
    {
        this->alloc (allocatorIN, nElem);
        vkEnumerateInstanceExtensionProperties(nullptr, &nElem, this->_getRawBuffer());
    }            
}

void VkInstanceExtensionList::printInfo () const
{
    gos::logger::log_3 ("available extensions (%d):\n", getCount());
    gos::logger::inc_indent();
    for (u32 i=0; i<getCount(); i++)
        gos::logger::log_3 ("[%s]  ", get(i)->extensionName);
    gos::logger::log_3 ("\n");
    gos::logger::dec_indent();
}            

u32 VkInstanceExtensionList::find (const char *extensionName) const
{
    for (u32 i=0; i<getCount(); i++)
    {
        if (strcasecmp(extensionName, get(i)->extensionName) == 0)
            return i;
    }
    return u32MAX;
}



/*************************************************************************************+
 * 
 * VkPhyDeviceExtensionList
 * 
 * 
 ************************************/
void VkPhyDeviceExtensionList::build (gos::Allocator *allocatorIN, VkPhysicalDevice &phyDevice)
{
    this->free();
    u32 nElem;
    vkEnumerateDeviceExtensionProperties(phyDevice, nullptr, &nElem, nullptr);
    if (nElem)
    {
        this->alloc (allocatorIN, nElem);
        vkEnumerateDeviceExtensionProperties(phyDevice, nullptr, &nElem, this->_getRawBuffer());
    }            
}

void VkPhyDeviceExtensionList::printInfo () const
{
    gos::logger::log_3 ("supported extensions:\n");
    gos::logger::inc_indent();
    for (u32 i2=0; i2<getCount(); i2++)
        gos::logger::log_3 ("[%s]  ", get(i2)->extensionName);
    gos::logger::log_3 ("\n");
    gos::logger::dec_indent();
}            

u32 VkPhyDeviceExtensionList::find (const char *extensionName) const
{
    for (u32 i=0; i<getCount(); i++)
    {
        if (strcasecmp(extensionName, get(i)->extensionName) == 0)
            return i;
    }
    return u32MAX;
}



/*************************************************************************************+
 * 
 * VkPhyDeviceQueueList
 * 
 * 
 ************************************/
void VkPhyDeviceQueueList::build (gos::Allocator *allocatorIN, VkPhysicalDevice &phyDevice)
{
    this->free();
    u32 nElem;
    vkGetPhysicalDeviceQueueFamilyProperties(phyDevice, &nElem, nullptr);
    if (nElem)
    {
        this->alloc (allocatorIN, nElem);
        vkGetPhysicalDeviceQueueFamilyProperties(phyDevice, &nElem, this->_getRawBuffer());
    }            
}

void VkPhyDeviceQueueList::printQueueFamilyInfo (u32 i) const
{
    gos::logger::log_3 ("count = %d\n", get(i)->queueCount);
    gos::logger::log_3 ("flags = ");
    if (support_VK_QUEUE_GRAPHICS_BIT(i)) gos::logger::log_3 ("[VK_QUEUE_GRAPHICS_BIT]  ");
    if (support_VK_QUEUE_COMPUTE_BIT(i)) gos::logger::log_3 ("[VK_QUEUE_COMPUTE_BIT]  ");
    if (support_VK_QVK_QUEUE_TRANSFER_BIT(i)) gos::logger::log_3 ("[VK_QUEUE_TRANSFER_BIT]  ");
    if (support_VK_QUEUE_SPARSE_BINDING_BIT(i)) gos::logger::log_3 ("[VK_QUEUE_SPARSE_BINDING_BIT]  ");
    if ((get(i)->queueFlags & VK_QUEUE_VIDEO_DECODE_BIT_KHR)) gos::logger::log_3 ("[VK_QUEUE_VIDEO_DECODE_BIT_KHR]  ");
    if ((get(i)->queueFlags & VK_QUEUE_VIDEO_ENCODE_BIT_KHR)) gos::logger::log_3 ("[VK_QUEUE_VIDEO_ENCODE_BIT_KHR]  ");
    if ((get(i)->queueFlags & VK_QUEUE_OPTICAL_FLOW_BIT_NV)) gos::logger::log_3 ("[VK_QUEUE_OPTICAL_FLOW_BIT_NV]  ");
    if ((get(i)->queueFlags & VK_QUEUE_PROTECTED_BIT)) gos::logger::log_3 ("[VK_QUEUE_PROTECTED_BIT]  ");
    if ((get(i)->queueFlags & VK_DEVICE_QUEUE_CREATE_PROTECTED_BIT)) gos::logger::log_3 ("[VK_DEVICE_QUEUE_CREATE_PROTECTED_BIT]  ");
    gos::logger::log_3 ("\n");
}



/*************************************************************************************+
 * 
 * VPhyDevicekSurfaceFormatKHRList
 * 
 * 
 ************************************/
void VPhyDevicekSurfaceFormatKHRList::build (gos::Allocator *allocatorIN, VkPhysicalDevice &phyDevice, const VkSurfaceKHR &vkSurface)
{
    this->free();
    u32 nElem;
    vkGetPhysicalDeviceSurfaceFormatsKHR(phyDevice, vkSurface, &nElem, nullptr);
    if (nElem)
    {
        this->alloc (allocatorIN, nElem);
        vkGetPhysicalDeviceSurfaceFormatsKHR(phyDevice, vkSurface, &nElem, this->_getRawBuffer());
    }            
}


bool VPhyDevicekSurfaceFormatKHRList::isSupportedFormat (VkFormat fmt) const
{
    for (u32 i2=0; i2<getCount(); i2++)
    {
        if (fmt == get(i2)->format)
            return true;
    }

    return false;
}


void VPhyDevicekSurfaceFormatKHRList::printInfo() const
{
    gos::logger::log_3 ("supported format:\n");
    gos::logger::inc_indent();
    for (u32 i2=0; i2<getCount(); i2++)
        gos::logger::log_3 ("%s, %s\n", string_VkFormat(get(i2)->format), string_VkColorSpaceKHR (get(i2)->colorSpace));
    gos::logger::dec_indent();
}




/*************************************************************************************+
 * 
 * VPhyDevicekSurfacePresentModesKHRList
 * 
 * 
 ************************************/
void VPhyDevicekSurfacePresentModesKHRList::build (gos::Allocator *allocatorIN, VkPhysicalDevice &phyDevice, const VkSurfaceKHR &vkSurface)
{
    this->free();
    u32 nElem;
    vkGetPhysicalDeviceSurfacePresentModesKHR(phyDevice, vkSurface, &nElem, nullptr);
    if (nElem)
    {
        this->alloc (allocatorIN, nElem);
        vkGetPhysicalDeviceSurfacePresentModesKHR(phyDevice, vkSurface, &nElem, this->_getRawBuffer());
    }            
}

void VPhyDevicekSurfacePresentModesKHRList::printInfo() const
{
    gos::logger::log_3 ("present mode:\n");
    gos::logger::inc_indent();
    for (u32 i2=0; i2<getCount(); i2++)
        gos::logger::log_3 ("%s\n", string_VkPresentModeKHR (*get(i2)));
    gos::logger::dec_indent();
}

bool VPhyDevicekSurfacePresentModesKHRList::exists (VkPresentModeKHR mode) const
{
    for (u32 i2=0; i2<getCount(); i2++)
    {
        if ( *get(i2) == mode)
            return true;
    }
    return false;
}


