#include "gosPosDim2D.h"


using namespace gos;

//***********************************************
static i16	PosDim2D_priv_numFromStr (const char *s, char *out_lastChar)
{
	assert(s && s[0]!=0);

	char tmp[16];
	u32 n = 0;

	if (s[0] == '-' || s[0]=='+')
		tmp[n++] = s[0];
	while (s[n]>='0' && s[n]<='9')
	{
		tmp[n] = s[n];
		++n;
	}
	tmp[n] = 0;

	*out_lastChar = s[n];
	assert (s[n] == 0x00 || s[n] == '-' || s[n] == '%');
	return (i16)atoi(tmp);
}

/**********************************************************************************************
 * 
 *  P O S 2 D
 * 
 ***********************************************************************************************/
void Pos2D::set_from_string (const char *s)
{
	assert(s && s[0]!=0);
	
	if (s[0] == '!')
	{
		char lastChar;
		value = PosDim2D_priv_numFromStr (&s[1], &lastChar);
		switch (lastChar)
		{
		default:
			DBGBREAK; //simbolo non consentito
			mode = eMode::somePixelAfterCenter;
			break;
		case '-':	mode = eMode::somePixelBeforeCenter; break;
		case 0x00:	mode = eMode::somePixelAfterCenter; break;
		}
	}
	else
	{
		char lastChar;
		value = PosDim2D_priv_numFromStr (s, &lastChar);
		switch (lastChar)
		{
		default:
			DBGBREAK; //simbolo non consentito
			mode = eMode::absolute;
			break;

		case '-':
			mode = eMode::somePixelFromRight;
			break;

		case 0x00:
			assert (s[0] >= '0' && s[0] <= '9');
			mode = eMode::absolute;
			break;

		case '%':
			assert (value > 0);
			mode = eMode::perc;
			break;
		}
	}
}

//***********************************************
i16	Pos2D::resolve (i16 w) const
{
	switch (mode)
	{
	default:							DBGBREAK; return 0;
	case eMode::absolute:				return value;
	case eMode::somePixelFromRight:		return w - value;
	case eMode::somePixelAfterCenter:	return (w/2) + value;
	case eMode::somePixelBeforeCenter:	return (w/2) - value;
	case eMode::perc:					return (w*value) / 100;
	}
}





/**********************************************************************************************
 * 
 *  D I M 2 D
 * 
 ***********************************************************************************************/
void Dim2D::set_from_string (const char *s)
{
	assert(s && s[0]!=0);
		
	if (s[0] == '!')
	{
		char lastChar;
		value = PosDim2D_priv_numFromStr (&s[1], &lastChar);
		switch (lastChar)
		{
		default:
			DBGBREAK; //simbolo non consentito
			mode = MODE__UP_TO_SOME_PIXEL_AFTER_CENTER;
			break;
		case '-':	mode = MODE__SOME_PIXEL_BEFORE_CENTER; break;
		case 0x00:	mode = MODE__UP_TO_SOME_PIXEL_AFTER_CENTER; break;
		}
	}
	else if (s[0] == 'a')
	{
		if (s[1] == 'u' && s[2] == 't' && s[3] == 'o')
		{
			value = 0;
			mode = MODE__AUTO;
		}
		else
		{
			DBGBREAK;
			value = 0;
			mode = MODE__ABSOLUTE;
		}
	}
	else
	{
		char lastChar;
		value = PosDim2D_priv_numFromStr (s, &lastChar);
		switch (lastChar)
		{
		default:
			DBGBREAK; //simbolo non consentito
			mode = MODE__ABSOLUTE;
			break;

		case '-':
			mode = MODE__UP_TO_SOME_PIXEL_FROM_RIGHT;
			break;

		case 0x00:
			assert (s[0] >= '0' && s[0] <= '9');
			mode = MODE__ABSOLUTE;
			break;

		case '%':
			assert (value > 0);
			mode = MODE__PERC;
			break;
		}
	}
}

//***********************************************
i16	Dim2D::resolve (i16 x1, i16 w) const
{
	i16 x2;
	switch (mode)
	{
	default:									DBGBREAK; return 0;
	case MODE__ABSOLUTE:						return value;
	case MODE__UP_TO_SOME_PIXEL_FROM_RIGHT:		x2 = w - value;			if (x2 > x1) return (x2-x1); return 0;
	case MODE__UP_TO_SOME_PIXEL_AFTER_CENTER:	x2 = (w/2) + value;		if (x2 > x1) return (x2-x1); return 0;
	case MODE__SOME_PIXEL_BEFORE_CENTER:		x2 = (w/2) - value;		if (x2 > x1) return (x2-x1); return 0;
	case MODE__PERC:							return (w*value) / 100;
	case MODE__AUTO:							return value;
	}
}
