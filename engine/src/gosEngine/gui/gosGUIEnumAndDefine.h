#ifndef _gosGUIEnumAndDefine_h_
#define _gosGUIEnumAndDefine_h_
#include "../gos/gos.h"
#include "../gos/dataTypes/gosPoint2.h"
#include "../gosImage/gosImageBufferRGBA.h"
#include "../gosEngine.h"


GOS_DECL_HANDLE(65536, 1024, GUIHandle);			//65536 => num totale di oggetti, divisi in chunk da 1024

namespace gos
{
	namespace gui
	{
		class Renderer;	//fwd
		class FontFamily;	//fwd decl
		class FontData;	//fwd decl
		class Object;
		class Container;
		class Desktop;
		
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

		struct Font
		{
		public:
			static constexpr u8 REGULAR		= 0;
			static constexpr u8 BOLD 		= 1;
			static constexpr u8 ITALIC 		= 2;
			static constexpr u8 BOLD_ITALIC	= 3;

		public:
			FontData*	get_regular()		{ return fonts[REGULAR]; }
			FontData*	get_bold()			{ return fonts[BOLD]; }
			FontData*	get_italic()		{ return fonts[ITALIC]; }
			FontData*	get_bold_italic()	{ return fonts[BOLD_ITALIC]; }

		public:
			char		name[64];
			FontFamily	*family;
			FontData	*fonts[4];
			u8			font_size;
		};

		struct RChar	
		{
			i16	x;
			i16	y;
			u16	tu;
			u16	tv;
			u8	dimx;
			u8	dimy;
		};

		typedef gos::FastArray<RChar>	RCharList;



		Allocator*		get_allocator();
		
	} //namespace gui
} //namespace gos

#endif //_gosGUIEnumAndDefine_h_
