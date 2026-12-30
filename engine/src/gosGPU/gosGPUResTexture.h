#ifndef _gosGPUResTexture_h_
#define _gosGPUResTexture_h_
#include "gosGPUEnumAndDefine.h"


namespace gos
{
    namespace gpu
    {
        /**
         * @brief Texture
         * 
         * struttura interna accessibile tramite i metodi di GPU utilizzando uno GPUTextureHandle
         */
        struct Texture
        {
        public:
                            Texture()                        { reset(); }

            void            reset ()
                            {
                                vkHandle = VK_NULL_HANDLE;
                                mem_handle.set_invalid();
								memFlags = 0;
                                view = VK_NULL_HANDLE;
                                dimx = dimy = 0;
                                nMipMap = 0;
                                nArray = 0;
								fmt = eImageFormat::U8_RGBA;
                            }


        public:
            VkImage         vkHandle;
            VulkanMemHandle	mem_handle;
			VkMemoryPropertyFlags	memFlags;
            VkImageView     view;

            u16             dimx;
            u16             dimy;
            u8              nMipMap;
            u8              nArray;
			eImageFormat 	fmt;
        };

    } //namespace gpu
} //namespace gos


#endif //_gosGPUResTexture_h_