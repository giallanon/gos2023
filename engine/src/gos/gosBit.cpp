#include "gosBit.h"
#include "gos.h"

using namespace gos;

//******************************************
void gos::bitZERO  (void *dst, u32 sizeof_dst)
{
	assert (NULL != dst);
	assert (sizeof_dst);
	memset (dst, 0, sizeof_dst);
}

//******************************************
void gos::bitSET (void *dst, u32 sizeof_dst, u32 pos)
{
	assert (NULL != dst);
	assert (sizeof_dst);
	assert (pos < 8*sizeof_dst);

	const u32	byte = (pos >> 3); //pos / 8;
	const u32	bit  = (pos & 0x07); //pos % 8;
	const u8 mask = 0x01 << bit;

	u8 *p = reinterpret_cast<u8*>(dst);
	p[byte] |= mask;
}

//******************************************
void gos::bitCLEAR (void *dst, u32 sizeof_dst, u32 pos)
{
	assert (NULL != dst);
	assert (sizeof_dst);
	assert (pos < 8*sizeof_dst);

	const u32	byte = (pos >> 3); //pos / 8;
	const u32	bit  = (pos & 0x07); //pos % 8;
	const u8 mask = 0x01 << bit;

	u8 *p = reinterpret_cast<u8*>(dst);
	p[byte] &= ~mask;
}

//******************************************
bool gos::isBitSET (const void *src, u32 sizeof_src, u32 pos)
{
	assert (NULL != src);
	assert (sizeof_src);
	assert (pos < 8*sizeof_src);

	const u32	byte = (pos >> 3); //pos / 8;
	const u32	bit  = (pos & 0x07); //pos % 8;
	const u8 mask = 0x01 << bit;

	const u8 *p = reinterpret_cast<const u8*>(src);
	return ((p[byte] & mask) != 0);
}


//***************************************************************
void gos::bit::set_MSB_LSB (void *dst, u32 sizeof_dst, u32 pos)
{
	assert (NULL != dst);
	assert (sizeof_dst);
	assert (pos < 8*sizeof_dst);

	const u32	byte = (pos >> 3); //pos / 8;
	const u32	bit  = (pos & 0x07); //pos % 8;
	const u8 	mask = 0x80 >> bit;
	u8 *p = reinterpret_cast<u8*>(dst);
	p[byte] |= mask;
}

//***************************************************************
void gos::bit::clear_MSB_LSB (void *dst, u32 sizeof_dst, u32 pos)
{
	assert (NULL != dst);
	assert (sizeof_dst);
	assert (pos < 8*sizeof_dst);

	const u32	byte = (pos >> 3); //pos / 8;
	const u32	bit  = (pos & 0x07); //pos % 8;
	const u8 mask = 0x80 >> bit;
	u8 *p = reinterpret_cast<u8*>(dst);
	p[byte] &= (~mask);
}

//***************************************************************
bool gos::bit::is_set_MSB_LSB (const void *src, u32 sizeof_src, u32 pos)
{
	assert (NULL != src);
	assert (sizeof_src);
	assert (pos < 8*sizeof_src);

	const u32	byte = (pos >> 3); //pos / 8;
	const u32	bit  = (pos & 0x07); //pos % 8;
	const u8 	mask = 0x80 >> bit;
	const u8 *p = reinterpret_cast<const u8*>(src);
	return ((p[byte] & mask) != 0);
}


//***************************************************************
void gos::bit::setMany_MSB_LSB (void *dst, u32 sizeof_dst, u32 pos, u32 nBitToSet)
{
	assert (NULL != dst);
	assert (sizeof_dst);
	assert (pos < 8*sizeof_dst);

	u32 byte = (pos >> 3); //pos / 8;
	u32 bit  = (pos & 0x07); //pos % 8;
	u8 *p = reinterpret_cast<u8*>(dst);

	//fillo il primo byte
	/*
	0 1 2 3 4 5 6 7    0 1 2 3 4 5 6 7
	0 0 0 0 0 0 0 0    0 0 0 0 0 0 0 0
	*/
	if (bit != 0)
	{
		u8 mask = 0;
		while (bit != 8 && nBitToSet)
		{
			mask |= (0x80 >> bit);
			++bit;
			--nBitToSet;
		}
		p[byte] |= mask;
		++byte;
	}

	//a questo punto devo fillare N byte pieni
	const u32 nByteToFill = nBitToSet / 8;
	if (nByteToFill)
	{
		assert (byte + nByteToFill <= sizeof_dst);
		memset (&p[byte], 0xff, nByteToFill);
		nBitToSet -= nByteToFill * 8;
		byte += nByteToFill;
	}

	//arrivati qui devo fillare i primi nBit
	if (nBitToSet)
	{
		assert (byte < sizeof_dst && nBitToSet < 8);
		u32 mask = 0x80;
		for (u32 i=1; i<nBitToSet; i++)
			mask |= (0x80 >> i);
		p[byte] |= mask;
	}
}

//***************************************************************
void gos::bit::clearMany_MSB_LSB (void *dst, u32 sizeof_dst, u32 pos, u32 nBitToClear)
{
	assert (NULL != dst);
	assert (sizeof_dst);
	assert (pos < 8*sizeof_dst);

	u32 byte = (pos >> 3); //pos / 8;
	u32 bit  = (pos & 0x07); //pos % 8;
	u8 *p = reinterpret_cast<u8*>(dst);
		
	//fillo il primo byte
	/*
	0 1 2 3 4 5 6 7    0 1 2 3 4 5 6 7
	0 0 0 0 0 0 0 0    0 0 0 0 0 0 0 0
	*/
	if (bit != 0)
	{
		u8 mask = 0;
		while (bit != 8 && nBitToClear)
		{
			mask |= (0x80 >> bit);
			++bit;
			--nBitToClear;
		}
		p[byte] &= (~mask);
		++byte;
	}

	//a questo punto devo fillare N byte pieni
	const u32 nByteToFill = nBitToClear / 8;
	if (nByteToFill)
	{
		assert (byte + nByteToFill <= sizeof_dst);
		memset (&p[byte], 0, nByteToFill);
		nBitToClear -= nByteToFill * 8;
		byte += nByteToFill;
	}

	//arrivati qui devo fillare i primi nBit
	if (nBitToClear)
	{
		assert (byte < sizeof_dst && nBitToClear < 8);
		u32 mask = 0x80;
		for (u32 i=1; i<nBitToClear; i++)
			mask |= (0x80 >> i);
		p[byte] &= ~mask;
	}
}

//***************************************************************
u32 gos::bit::findFirstZERO_MSB_LSB (const void *src, u32 sizeof_src, u32 pos)
{
	assert (NULL != src);
	assert (sizeof_src);
		
	const u32 NBIT = sizeof_src * 8;
	assert (pos < NBIT);
	u32 byteR = (pos >> 3); //pos / 8;
	u32 bitR  = (pos & 0x07); //pos % 8;
	const u8 *p = reinterpret_cast<const u8*>(src);

	//i primi bit li controllo uno per uno
	if (bitR > 0)
	{
		while (bitR < 8)
		{
			const u8 mask = 0x80 >> bitR;
			if ((p[byteR] & mask) == 0)
				return pos;
			++pos;
			++bitR;
		}
		bitR = 0;
		++byteR;
	}

	//ora sono su un bit=0 il che vuol dire che posso controllare un byte alla volta
	u32 nbitToCheck = NBIT - pos;
	assert (nbitToCheck % 8 == 0);
	while (nbitToCheck)
	{
		assert (byteR < sizeof_src);
		const u8 b = p[byteR];
		if (b == 0xFF)
		{
			++byteR;
			nbitToCheck -= 8;
			continue;
		}

		//ho trovato un byte con dei bit a zero, cerco il primo
		for (u8 i=0; i<8; i++)
		{
			const u8 mask = 0x80 >> i;
			if ((b & mask) == 0)
				return byteR*8 + i;
		}

		//qui non ci devo mai arrivare!
		DBGBREAK;
		return u32MAX;
	}

	return u32MAX;	
}

//***************************************************************
u32 gos::bit::findFirstONE_MSB_LSB (const void *src, u32 sizeof_src, u32 pos)
{
	assert (NULL != src);
	assert (sizeof_src);
		
	const u32 NBIT = sizeof_src * 8;
	assert (pos < NBIT);
	u32 byteR = (pos >> 3); //pos / 8;
	u32 bitR  = (pos & 0x07); //pos % 8;
	const u8 *p = reinterpret_cast<const u8*>(src);

	//i primi bit li controllo uno per uno
	if (bitR > 0)
	{
		while (bitR < 8)
		{
			const u8 mask = 0x80 >> bitR;
			if ((p[byteR] & mask) != 0)
				return pos;
			++pos;
			++bitR;
		}
		bitR = 0;
		++byteR;
	}

	//ora sono su un bit=0 il che vuol dire che posso controllare un byte alla volta
	u32 nbitToCheck = NBIT - pos;
	assert (nbitToCheck % 8 == 0);
	while (nbitToCheck)
	{
		assert (byteR < sizeof_src);
		const u8 b = p[byteR];
		if (b == 0)
		{
			++byteR;
			nbitToCheck -= 8;
			continue;
		}

		//ho trovato un byte con dei bit a zero, cerco il primo
		for (u8 i=0; i<8; i++)
		{
			const u8 mask = 0x80 >> i;
			if ((b & mask) != 0)
				return byteR*8 + i;
		}

		//qui non ci devo mai arrivare!
		DBGBREAK;
		return u32MAX;
	}

	return u32MAX;	
}

//******************************************
bool gos::bit::isSequenceOfZERO_MSB_LSB (const void *src, u32 sizeof_src, u32 pos, u32 nBitToCheck)
{
	assert (NULL != src);
	assert (sizeof_src);
	assert (pos < 8*sizeof_src);
	assert (pos + nBitToCheck <= 8*sizeof_src);

	u32 byteR = (pos >> 3); //pos / 8;
	u32 bitR  = (pos & 0x07); //pos % 8;
	const u8 *p = reinterpret_cast<const u8*>(src);

	//i primi bit li controllo uno per uno
	if (bitR > 0)
	{
		while (bitR < 8 && nBitToCheck)
		{
			const u8 mask = 0x80 >> bitR;
			if ((p[byteR] & mask) != 0)
				return false;
			++bitR;
			--nBitToCheck;
		}
		++byteR;
	}

	//ora sono su un bit=0 il che vuol dire che posso controllare un byte alla volta
	u32 nByteToCheck = nBitToCheck / 8;
	while (nByteToCheck--)
	{
		assert (byteR < sizeof_src);
		const u8 b = p[byteR++];
		if (b != 0)
			return false;
	}

	const u32 nBitLeftToCheck = nBitToCheck % 8;
	for (u32 i=0; i<nBitLeftToCheck; i++)
	{
		const u8 mask = 0x80 >> i;
		if ((p[byteR] & mask) != 0)
			return false;
	}
	return true;
}	

//******************************************
bool gos::bit::isSequenceOfONE_MSB_LSB (const void *src, u32 sizeof_src, u32 pos, u32 nBitToCheck)
{
	assert (NULL != src);
	assert (sizeof_src);
	assert (pos < 8*sizeof_src);
	assert (pos + nBitToCheck <= 8*sizeof_src);

	u32 byteR = (pos >> 3); //pos / 8;
	u32 bitR  = (pos & 0x07); //pos % 8;
	const u8 *p = reinterpret_cast<const u8*>(src);

	//i primi bit li controllo uno per uno
	if (bitR > 0)
	{
		while (bitR < 8 && nBitToCheck)
		{
			const u8 mask = 0x80 >> bitR;
			if ((p[byteR] & mask) == 0)
				return false;
			++bitR;
			--nBitToCheck;
		}
		++byteR;
	}

	//ora sono su un bit=0 il che vuol dire che posso controllare un byte alla volta
	u32 nByteToCheck = nBitToCheck / 8;
	while (nByteToCheck--)
	{
		assert (byteR < sizeof_src);
		const u8 b = p[byteR++];
		if (b != 0xFF)
			return false;
	}

	const u32 nBitLeftToCheck = nBitToCheck % 8;
	for (u32 i=0; i<nBitLeftToCheck; i++)
	{
		const u8 mask = 0x80 >> i;
		if ((p[byteR] & mask) == 0)
			return false;
	}
	return true;
}

//***************************************************************
u32 gos::bit::findFirstSequenceOfZERO_MSB_LSB (const void *src, u32 sizeof_src, u32 pos, u32 nBitToFind)
{
	if (nBitToFind == 1)
		return bit::findFirstZERO_MSB_LSB (src, sizeof_src, pos);

	const u32 NBIT_MAX = sizeof_src * 8 - nBitToFind;
	while (pos < NBIT_MAX)
	{
		pos = bit::findFirstZERO_MSB_LSB (src, sizeof_src, pos);
		if (pos == u32MAX || pos >= NBIT_MAX)
			return u32MAX;

		u32	b2 = bit::findFirstONE_MSB_LSB (src, sizeof_src, pos + 1);
		if (b2 - pos >= nBitToFind)
			return pos;

		pos = b2+1;
	}
	return u32MAX;
}

//***************************************************************
u32 gos::bit::findFirstSequenceOfONE_MSB_LSB (const void *src, u32 sizeof_src, u32 pos, u32 nBitToFind)
{
	if (nBitToFind == 1)
		return bit::findFirstONE_MSB_LSB (src, sizeof_src, pos);

	const u32 NBIT_MAX = sizeof_src * 8 - nBitToFind;
	
	while (pos < NBIT_MAX)
	{
		pos = bit::findFirstONE_MSB_LSB (src, sizeof_src, pos);
		if (pos == u32MAX || pos >= NBIT_MAX)
			return u32MAX;

		u32	b2 = findFirstZERO_MSB_LSB (src, sizeof_src, pos + 1);
		if (b2 - pos >= nBitToFind)
			return pos;

		pos = b2+1;
	}
	return u32MAX;
}


//******************************************
void gos::bit32SET (u32 *dst, u32 pos)
{
	assert (NULL != dst);
	assert (pos < 32);
	(*dst) |= (0x00000001 << pos);
}	

//******************************************
void gos::bit32CLEAR (u32 *dst, u32 pos)
{
	assert (NULL != dst);
	assert (pos < 32);
	(*dst) &= ~(0x00000001 << pos);
}

//******************************************
bool gos::isBit32SET (u32 dst, u32 pos)
{
	assert (pos < 32);
	return ( ( dst & (0x00000001 << pos) ) != 0);
}


//******************************************
void gos::byte32SET (u32 *dst, u8 value, u32 pos)
{
	assert (NULL != dst); 
	assert (pos < 4);

	const u32 shift = (pos<<3);
	(*dst) &= ~(0x000000FF << shift );
	(*dst) |= (((u32)value) << shift);
}

//******************************************
u8 gos::byte32GET (u32 src, u32 pos)
{
	assert (pos < 4);

	const u32 shift = (pos<<3);
	return static_cast<u8>( (src >> shift) & 0x000000FF );
}


