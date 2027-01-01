#include "gosBufferLinear.h"
#include "gosString.h"

using namespace gos;

//******************************************
void BufferLinear::priv_free_cur_buffer ()
{
	if (bFreeMemBlock && mem)
		GOSFREE_AND_NULL(allocator, mem);
}

//******************************************
void BufferLinear::unsetup ()
{ 
	if (allocator)
		priv_free_cur_buffer(); 
	mem = NULL; 
	allocatedSize = 0;
	bFreeMemBlock = 0;
	allocator = NULL; 
}


//******************************************
void BufferLinear::setup_with_base (void *startingBlock, u32 sizeOfStartingBlock, Allocator *backingallocator)
{
	assert (NULL == mem);
	allocator = backingallocator;
	mem = (u8*)startingBlock;
	bFreeMemBlock = 0;
	allocatedSize = sizeOfStartingBlock;
}

//******************************************
void BufferLinear::setup (Allocator *backingallocator, u32 preallocNumBytes)
{
	assert (NULL == mem);
	allocator = backingallocator;
	
	bFreeMemBlock = 1;

	if (preallocNumBytes)
	{
		mem = (u8*)GOSALLOC(allocator, preallocNumBytes);
		allocatedSize = preallocNumBytes;
	}
	else
	{
		mem = NULL;
		allocatedSize = 0;
	}
}

//******************************************
bool BufferLinear::read  (void *dest, u32 offset, u32 nBytesToread) const
{
	if (nBytesToread == 0)
		return true;
	if (offset + nBytesToread > allocatedSize)
		return false;
	memcpy (dest, &mem[offset], nBytesToread);
	return true;
}

//******************************************
bool BufferLinear::write  (const void *src, u32 offset, u32 nBytesTowrite, bool bCangrow)
{
	if (nBytesTowrite == 0)
		return true;
	if (offset + nBytesTowrite > allocatedSize)
	{
		if (!bCangrow)
			return false;
		if (!grow_up_to (offset + nBytesTowrite))
			return false;
	}
	memcpy (&mem[offset], src, nBytesTowrite);
	return true;
}

//******************************************
bool BufferLinear::append (const void *src, u32 *in_out_offset, u32 nBytesTowrite, bool bCangrow)
{
	if (!write (src, *in_out_offset, nBytesTowrite, bCangrow))
		return false;
	 *in_out_offset += nBytesTowrite;
	 return true;
}

//******************************************
bool BufferLinear::append_str (const char *s, u32 *in_out_offset, bool bCangrow)
{
	const u32 n = gos::string::utf8::length_in_byte (s);
	if (0 == n)
		return true;
	const bool ret = append (s, in_out_offset, n+1 , bCangrow);
	(*in_out_offset)--;
	return ret;
}

//******************************************
bool BufferLinear::grow_up_to (u32 finalSize)
{
	if (allocatedSize >= finalSize)
		return true;
	return grow_incremental (finalSize - allocatedSize);
}

//******************************************
bool BufferLinear::grow_incremental (u32 howManyBytesToAdd)
{
	if (howManyBytesToAdd == 0)
		return true;
	u8 *newBuffer = (u8*)GOSALLOC(allocator, allocatedSize + howManyBytesToAdd);
	if (NULL == newBuffer)
	{
		DBGBREAK;
		return false;
	}

	if (allocatedSize)
		memcpy (newBuffer, mem, allocatedSize);

	priv_free_cur_buffer();
	mem = newBuffer;
	bFreeMemBlock = 1;
	allocatedSize += howManyBytesToAdd;
	return true;
}

//******************************************
bool BufferLinear::copy_from (const BufferLinear &src, u32 srcOffset, u32 nBytesToCopy, u32 dstOffset, bool bCangrow)
{
	if (nBytesToCopy == 0)
		return true;
	assert (srcOffset < src.get_total_size_allocated());
	assert (srcOffset + nBytesToCopy <= src.get_total_size_allocated());

	assert (dstOffset < allocatedSize);

	if (dstOffset + nBytesToCopy > allocatedSize)
	{
		if (!bCangrow)
			return false;
		if (!grow_up_to (dstOffset + nBytesToCopy))
			return false;
	}

	memcpy (&mem[dstOffset], &src.mem[srcOffset], nBytesToCopy);
	return true;
}

//******************************************
void BufferLinear::shrink (u32 newSize, Allocator *newAllocator)
{
	assert (newSize && newSize <= allocatedSize);

	if (newAllocator == NULL)
		newAllocator = allocator;

	u8	*temp = (u8*)GOSALLOC(newAllocator, newSize);
	memcpy (temp, mem, newSize);

	unsetup ();
	allocatedSize = newSize;
	bFreeMemBlock = 1;
	mem = temp;
	allocator = newAllocator;
}