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


		struct QuadStyle
		{
		public:
					QuadStyle()								{ set_default(); }
			void 	set_default()							{ bg_color.set(0xFF000000); rounded_corner_mask.zero(); corner_radius=4; border_color.set(0xFFFFFFFF); border_size=0; }

			bool 	any_rounded_corner() const				{ return !rounded_corner_mask.isZero(); }

			void 	rounded_corner__set_top_left()			{ rounded_corner_mask.set(FLAG__ROUNDED_CORNER_TOP_LEFT); }
			void 	rounded_corner__set_top_right()			{ rounded_corner_mask.set(FLAG__ROUNDED_CORNER_TOP_RIGHT); }
			void 	rounded_corner__set_bottom_left()		{ rounded_corner_mask.set(FLAG__ROUNDED_CORNER_BOTTOM_LEFT); }
			void 	rounded_corner__set_bottom_right()		{ rounded_corner_mask.set(FLAG__ROUNDED_CORNER_BOTTOM_RIGHT); }

			bool 	rounded_corner__is_top_left() const			{ return rounded_corner_mask.isBitSet(FLAG__ROUNDED_CORNER_TOP_LEFT); }
			bool 	rounded_corner__is_top_right() const		{ return rounded_corner_mask.isBitSet(FLAG__ROUNDED_CORNER_TOP_RIGHT); }
			bool 	rounded_corner__is_bottom_left() const		{ return rounded_corner_mask.isBitSet(FLAG__ROUNDED_CORNER_BOTTOM_LEFT); }
			bool 	rounded_corner__is_bottom_right() const		{ return rounded_corner_mask.isBitSet(FLAG__ROUNDED_CORNER_BOTTOM_RIGHT); }





		public:
			ColorU32	bg_color;
			u8			corner_radius;	//un radius > 0 ha senso solo se c'e' almeno un rounded_corner impostato

			ColorU32	border_color;
			u8			border_size;

		private:
			static constexpr u8	FLAG__ROUNDED_CORNER_TOP_LEFT = 0;
			static constexpr u8	FLAG__ROUNDED_CORNER_TOP_RIGHT = 1;
			static constexpr u8	FLAG__ROUNDED_CORNER_BOTTOM_LEFT = 2;
			static constexpr u8	FLAG__ROUNDED_CORNER_BOTTOM_RIGHT = 3;

		private:
			Flag8		rounded_corner_mask;

		};

		Allocator*		get_allocator();
		
	} //namespace gui
} //namespace gos

#endif //_gosGUIEnumAndDefine_h_
