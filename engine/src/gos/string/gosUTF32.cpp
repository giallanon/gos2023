#include "../gos.h"
#include "../gosString.h"


using namespace gos;

#define UTF16_UNI_SUR_HIGH_START	0xD800
#define UTF16_UNI_SUR_HIGH_END		0xDBFF
#define UTF16_UNI_SUR_LOW_START		0xDC00
#define UTF16_UNI_SUR_LOW_END		0xDFFF
#define UTF16_UNI_MAX_LEGAL_UTF32	0x0010FFFF
#define UTF16_HALFBASE				0x00010000

//***************************************************************
bool string::utf32::toUTF8(const UTF32Char &in, UTF8Char *out)
{
	return out->setFromUnicode(in.data);
}


//***************************************************************
bool string::utf32::toUTF16 (const UTF32Char &in, UTF16Char *out)
{
	if (in.data <= 0xFFFF)
	{ 
		/* UTF-16 surrogate values are illegal in UTF-32; 0xffff or 0xfffe are both reserved values */
		if (in.data >= UTF16_UNI_SUR_HIGH_START && in.data <= UTF16_UNI_SUR_LOW_END)
			return false;

		out->data[0] = (u16)in.data;
		out->data[1] = 0;
		return true;
	}

	if (in.data > UTF16_UNI_MAX_LEGAL_UTF32)
	{
		DBGBREAK; //codifica invalida
		return false;
	}

	/* target is a character in range 0xFFFF - 0x10FFFF. */
	u32 u = in.data;
	u -= UTF16_HALFBASE;
	out->data[0] = static_cast<u16>(((u >> 10) + UTF16_UNI_SUR_HIGH_START));
	out->data[1] = static_cast<u16>(((u & 0x000003FF) + UTF16_UNI_SUR_LOW_START));
	return true;
}

//**************************************************
u32 string::utf32::lengthInBytes (const u32* str)
{
	if (NULL == str)
		return 0;

	//il primo 0x0000 che trovo...
	u32 i = 0;
	while (str[i] != 0x0000)
	{
		i++;
#ifdef _DEBUG
		//se siamo arrivati cos� avanti, prob � un errore
		if (i >= 4096)
			DBGBREAK;
#endif
	}
	return i*4;
}

//**************************************************
u8 string::utf32::extractAChar (const u32* p, u32 lenInBytes, UTF32Char *out)
{
	if (NULL == p || lenInBytes<4)
		return 0;

	if (p[0] == 0x00)
	{
		out->data = 0;
		return 0;
	}

	out->data = p[0];
	return 4;
}