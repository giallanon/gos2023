#ifndef _gosGUIEnumAndDefine_h_
#define _gosGUIEnumAndDefine_h_
#include "../gos/gos.h"
#include "../gos/dataTypes/gosPoint2.h"
#include "../gosImage/gosImageBufferRGBA.h"
#include "../gosEngine.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"


namespace gos
{
	namespace gui
	{
		class Renderer;	//fwd
		
		struct CharInfo
		{
			u32	glyph_index;

			u16	atlas_x;
			u16	atlas_y;
			u16	atlas_width;	//dimx della bmp che rappresenta il char
			u16	atlas_height;
			
			i16	char_x0;	//posizionamento del char rispetto alla baseline
			i16	char_y0;
			i16	char_x1;
			i16	char_y1;

			i16	advance_width;
			i16	advance_height;
			i16 left_side_bearing;
			i16 top_side_bearing;

		};		
		
	} //namespace gui
} //namespace gos

#endif //_gosGUIEnumAndDefine_h_
