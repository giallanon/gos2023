#include "gosBitfield.h"
#include "gos.h"

using namespace gos;

//***********************************************
void Bitfield::setup (gos::Allocator *allocator, u32 numBitIN)
{
	assert (NULL == p);
	numBit = numBitIN;
	numU64Allocati = numBit / 64;
	if (numU64Allocati * 64 < numBit)
		numU64Allocati++;

	p = GOSALLOCT(u64*, allocator, numU64Allocati * sizeof(u64));
}

//***********************************************
void Bitfield::unsetup (gos::Allocator *allocator)
{
	if (NULL != p)
	{
		GOSFREE(allocator, p);
		p = NULL;
		numU64Allocati = 0;
	}
}

//***********************************************
void Bitfield::zero()
{
	assert (NULL != p);
	memset (p, 0, numU64Allocati * sizeof(u64));
}

//***********************************************
void Bitfield::set (u32 pos)
{
	assert (NULL != p);
	assert (pos < numBit);

	const u32	byte = (pos >> 6); //pos / 64;
	const u32	bit  = (pos & 63); //pos % 64;
	const u64 	mask = (u64)1 << bit;
	p[byte] |= mask;
}

//***********************************************
void Bitfield::clear (u32 pos)
{
	assert (NULL != p);
	assert (pos < numBit);

	const u32	byte = (pos >> 6); //pos / 64;
	const u32	bit  = (pos & 63); //pos % 64;
	const u64 	mask = (u64)1 << bit;
	p[byte] &= ~mask;
}

//***********************************************
bool Bitfield::isBitSet (u32 pos) const
{
	assert (NULL != p);
	assert (pos < numBit);

	const u32	byte = (pos >> 6); //pos / 64;
	const u32	bit  = (pos & 63); //pos % 64;
	const u64 	mask = (u64)1 << bit;
	return ((p[byte] & mask) != 0);
}

//***********************************************
bool Bitfield::findAndSetFirstFreeBit (u32 *out_pos) const
{
	assert (NULL != out_pos);
	for (u32 i=0; i<numU64Allocati; i++)
	{
		if (p[i] == u64MAX)
			continue;

		u64 mask = (u64)1;
		for (u32 t=0; t<64; t++)
		{
			if ((p[i] & mask) == 0)
			{
				p[i] |= mask;

				*out_pos = 64*i + t;
				if ((*out_pos) >= numBit)
					return false;

				return true;
			}
			mask <<= 1;
		}
	}

	return false;
}

//***********************************************
bool Bitfield::findFirstFreeBit (u32 startBit, u32 *out_pos) const
{
	assert (NULL != out_pos);

	u32 byte = (startBit >> 6);
	u32 bit  = (startBit & 63);

	while (byte <numU64Allocati)
	{
		if (p[byte] != u64MAX)
		{
			u64 mask = (u64)1 << bit;
			while (bit < 64)
			{
				if ((p[byte] & mask) == 0)
				{
					*out_pos = 64*byte + bit;
					if ((*out_pos) >= numBit)
						return false;

					return true;
				}

				mask <<= 1;
				bit++;
			}
		}

		byte++;
		bit = 0;
	}

	return false;
}

//***********************************************
bool Bitfield::findFirstSetBit (u32 startBit, u32 *out_pos) const
{
	assert (NULL != out_pos);

	u32 byte = (startBit >> 6);
	u32 bit  = (startBit & 63);

	while (byte <numU64Allocati)
	{
		if (p[byte] != 0)
		{
			u64 mask = (u64)1 << bit;
			while (bit < 64)
			{
				if ((p[byte] & mask) != 0)
				{
					*out_pos = 64*byte + bit;
					if ((*out_pos) >= numBit)
						return false;

					return true;
				}

				mask <<= 1;
				bit++;
			}
		}

		byte++;
		bit = 0;
	}

	return false;
}


