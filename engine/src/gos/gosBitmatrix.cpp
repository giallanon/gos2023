#include "gosBitmatrix.h"
#include "gos.h"

using namespace gos;

//***********************************************
void Bitmatrix::unsetup ()
{
	if (NULL == allocator)
		return;
	GOSFREE(allocator, p);
	allocator = NULL;
}

//***********************************************
void Bitmatrix::setup (gos::Allocator *allocatorIN, u32 dimxIN, u32 dimyIN)
{
	assert (NULL == allocator);
	allocator = allocatorIN;
	dimx = dimxIN;
	dimy = dimyIN;

	stride_in_byte = dimx / 8;
	if (stride_in_byte * 8 < dimx)
		stride_in_byte++;

	size_in_byte = stride_in_byte * dimy;
	p = GOSALLOCT(u8*, allocator, size_in_byte);
	zero();
	
}

//***********************************************
void Bitmatrix::zero()
{
	memset(p, 0, size_in_byte);
}

//***********************************************
void Bitmatrix::set (u32 x, u32 y)
{
	if (x >= dimx || y >= dimy)
	{
		DBGBREAK;
		return;
	}
	bit::set_MSB_LSB (&p[stride_in_byte * y], stride_in_byte, x);
}

//***********************************************
void Bitmatrix::clear (u32 x, u32 y)
{
	if (x >= dimx || y >= dimy)
	{
		DBGBREAK;
		return;
	}
	bit::clear_MSB_LSB (&p[stride_in_byte * y], stride_in_byte, x);
}

//***********************************************
bool Bitmatrix::is_set (u32 x, u32 y) const
{
	if (x >= dimx || y >= dimy)
	{
		DBGBREAK;
		return false;
	}
	return bit::is_set_MSB_LSB(&p[stride_in_byte * y], stride_in_byte, x);
}

//***********************************************
bool Bitmatrix::find_zero_rect (u32 dx, u32 dy, u32 *out_x, u32 *out_y) const
{
	if (dx > dimx) return false;
	if (dy > dimy) return false;

	const u32 ddx = dimx - dx;
	for (u32 y=0; y<= dimy-dy; y++)
	{
		u32 ct = stride_in_byte*y;
		u32 starting_pos = 0;
		while (starting_pos <= ddx)
		{
			u32 x1 = bit::findFirstSequenceOfZERO_MSB_LSB( &p[ct], stride_in_byte, starting_pos, dx);
			if (u32MAX == x1)
				break;

			u32 n = dy-1;
			while (n--)
			{
				ct += stride_in_byte;
				if (!bit::isSequenceOfZERO_MSB_LSB( &p[ct], stride_in_byte, x1, dx))
				{
					n = u32MAX;
					break;
				}
			}

			if (u32MAX != n)
			{
				*out_x = x1;
				*out_y = y;
				return true;
			}

			starting_pos++;
		}		
	}

	return false;
}

//***********************************************
void Bitmatrix::set_rect (u32 x, u32 y, u32 dx, u32 dy)
{
	if (x >= dimx || y >= dimy)
		return;

	u32 num_bit_x = dx;
	if (x + dx > dimx)	num_bit_x = dimx - x;

	u32 num_bit_y = dy;
	if (y + dy > dimy)	num_bit_y = dimy - y;

	u32 ct = stride_in_byte * y;
	while (num_bit_y--)
	{
		bit::setMany_MSB_LSB ( &p[ct], stride_in_byte, x, num_bit_x);
		ct += stride_in_byte;
	}
}

//***********************************************
void Bitmatrix::clear_rect (u32 x, u32 y, u32 dx, u32 dy)
{
	if (x >= dimx || y >= dimy)
		return;

	u32 num_bit_x = dx;
	if (x + dx > dimx)	num_bit_x = dimx - x;

	u32 num_bit_y = dy;
	if (y + dy > dimy)	num_bit_y = dimy - y;

	u32 ct = stride_in_byte * y;
	while (num_bit_y--)
	{
		bit::clearMany_MSB_LSB ( &p[ct], stride_in_byte, x, num_bit_x);
		ct += stride_in_byte;
	}
}