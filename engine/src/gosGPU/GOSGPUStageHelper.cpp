#include "GOSGPUStageHelper.h"
#include "gosGPU.h"

using namespace gos;
using namespace gos::gpu;


//**********************************
StageHelper::StageHelper()
{
	gpu = NULL;
}

//**********************************
void StageHelper::setup (GPU *gpuIN, u32 sizeof_stagingBufferIN)
{
	gpu = gpuIN;
	sizeof_stagingBuffer = sizeof_stagingBufferIN;

	if (!gpu->cmdBuffer_create (eGPUQueueFamily::transfer, &handle_cmdBuffer))
	{
		logger::err ("StageHelper::setup => can't create cmd buffer\n");
		return;
	}

	if (!gpu->stagingBuffer_create (sizeof_stagingBuffer, &handle_stgBuffer))
	{
		logger::err ("StageHelper::setup => can't create stage buffer\n");
		return;
	}

	job.setup (gpu);
}

//**********************************
void StageHelper::unsetup ()
{
	if (NULL == gpu)
		return;
	gpu->deleteResource (handle_stgBuffer);
	gpu->deleteResource (handle_cmdBuffer);
	job.unsetup();
	gpu = NULL;
}

//**********************************
StageHelper& StageHelper::begin()
{
	cw.begin (gpu, handle_cmdBuffer);
	ct = 0;
	return *this;
}

//**********************************
StageHelper& StageHelper::imageTransition (const VkImage &image, const eImageLayout currentLayout, const eImageLayout newLayout)						{ cw.imageTransition (image, currentLayout, newLayout); return *this;}
StageHelper& StageHelper::imageTransition (const GPURenderTargetHandle &rtHandle, const eImageLayout currentLayout, const eImageLayout newLayout)		{ cw.imageTransition (rtHandle, currentLayout, newLayout); return *this;}
StageHelper& StageHelper::imageTransition (const GPUZBufferHandle &zbHandle, const eImageLayout currentLayout, const eImageLayout newLayout)			{ cw.imageTransition (zbHandle, currentLayout, newLayout); return *this;}

StageHelper& StageHelper::copyImageToImage (const VkImage &source, const VkImage &destination, const VkExtent2D &srcSize, const VkExtent2D &dstSize)						{ cw.copyImageToImage (source, destination, srcSize, dstSize); return *this;}
StageHelper& StageHelper::copyImageToImage (const GPURenderTargetHandle &rtHandle, const VkImage &destination, const VkExtent2D &srcSize, const VkExtent2D &dstSize)		{ cw.copyImageToImage (rtHandle, destination, srcSize, dstSize); return *this;}
StageHelper& StageHelper::copyImageToImage (const GPURenderTargetHandle &rtSRC, const GPURenderTargetHandle &rtDST, const VkExtent2D &srcSize, const VkExtent2D &dstSize)	{ cw.copyImageToImage (rtSRC, rtDST, srcSize, dstSize); return *this;}

void StageHelper::priv_mem_to_stgBuffer (const void *src, u32 sizeof_src, u32 stgBuffer_offset)
{
	assert (sizeof_stagingBuffer >= stgBuffer_offset + sizeof_src);

    const gpu::Buffer *s = gpu->get_info (handle_stgBuffer);

    //memcpy di dataSRC nello stagin buffer
    assert (s->mapped_size >= sizeof_src);
    memcpy (&s->mapped_host_pt[stgBuffer_offset], src, sizeof_src);	
}

//**********************************
void StageHelper::priv_stgBuffer_to_buffer (u32 stgBuffer_offset, GPUVtxBufferHandle dstBufferHandle, u32 offsetDST, u32 howManyByteToCopy)	{ cw.copyBuffer (handle_stgBuffer, dstBufferHandle, stgBuffer_offset, offsetDST, howManyByteToCopy); }
void StageHelper::priv_stgBuffer_to_buffer (u32 stgBuffer_offset, GPUIdxBufferHandle dstBufferHandle, u32 offsetDST, u32 howManyByteToCopy)	{ cw.copyBuffer (handle_stgBuffer, dstBufferHandle, stgBuffer_offset, offsetDST, howManyByteToCopy); }

//**********************************
StageHelper& StageHelper::mem_to_buffer (const void *src, u32 sizeof_src, GPUVtxBufferHandle dstBufferHandle, u32 offsetDST)
{
	assert (ct + sizeof_src <= sizeof_stagingBuffer);
	priv_mem_to_stgBuffer (src, sizeof_src, ct);
	priv_stgBuffer_to_buffer (ct, dstBufferHandle, offsetDST, sizeof_src);
	ct += sizeof_src;
	return *this;
}

//**********************************
StageHelper& StageHelper::mem_to_buffer (const void *src, u32 sizeof_src, GPUIdxBufferHandle dstBufferHandle, u32 offsetDST)
{
	assert (ct + sizeof_src <= sizeof_stagingBuffer);
	priv_mem_to_stgBuffer (src, sizeof_src, ct);
	priv_stgBuffer_to_buffer (ct, dstBufferHandle, offsetDST, sizeof_src);
	ct += sizeof_src;
	return *this;
}

//**********************************
StageHelper& StageHelper::mem_to_stgBuffer (const void *src, u32 sizeof_src, u32 *out_stgBuffer_offset)
{
	assert (ct + sizeof_src <= sizeof_stagingBuffer);
	
	if (NULL != out_stgBuffer_offset)
		*out_stgBuffer_offset = ct;
	priv_mem_to_stgBuffer (src, sizeof_src, ct);
	ct += sizeof_src;
	return *this;
}



//**********************************
void StageHelper::submit()
{
	cw.end();
	assert (false == cw.any_error());

	job.submit (handle_cmdBuffer);

    while (!job.hasFinished())
    {
    }	
}

//**********************************
StageHelper& StageHelper::rawDataToTexture (const void *srcDATA, GPUTextureHandle tex_handle, u8 mip_map)
{
	//Per poter copiare srcDATA dentro la texture devo trasformarla in VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
    const gpu::Texture *tex_info = gpu->get_info (tex_handle);
    assert (NULL != tex_info);
	const u16 image_format_size = gos::utils::getFormatSize (tex_info->fmt);


	imageTransition (tex_info->vkHandle, eImageLayout::undefined, eImageLayout::transfer_dst);

	//copio srcData nello stage buffer
	u32 w = tex_info->dimx;
	u32 h = tex_info->dimy;
	for (u8 i=0; i<mip_map; i++)
	{
		w >>= 1;
		h >>= 1;
	}
	const u32 srcDataSize = w* h * image_format_size;
	u32 offset_in_stage_buffer;
	mem_to_stgBuffer (srcDATA, srcDataSize, &offset_in_stage_buffer);


	VkBufferImageCopy regionList = {0};
	regionList.bufferOffset = offset_in_stage_buffer;
	regionList.bufferRowLength = 0;
	regionList.bufferImageHeight = 0;

	regionList.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	regionList.imageSubresource.mipLevel = mip_map;
	regionList.imageSubresource.baseArrayLayer = 0;
	regionList.imageSubresource.layerCount = 1;

	regionList.imageOffset = { 0, 0, 0};
	regionList.imageExtent = { w, h, 1};


	cw.copyBufferToImage (handle_stgBuffer, tex_info->vkHandle, 1, &regionList);
	return *this;
}
