#ifndef _gosGUIFont_h_
#define _gosGUIFont_h_
#include "gosGUIEnumAndDefine.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

namespace gos
{ 
	namespace gui
	{
		class Glob;	//fwd decl
		class FontFamily;	//fwd decl


		/**********************************
		 * @brief	gui::FontData
		 * 			
		 */
		class FontData
		{
		public:
					~FontData()									{ unsetup(); }

			bool 	get_char_bitmap (UTF8Char c, u8 font_size, u8 *out_buffer, u32 out_buffer_dimx, u32 out_buffer_dimy, CharInfo *out);
			i16 	get_kern_advance(u8 font_size, u32 glyph_index1, u32 glyph_index2);

			bool 	is_loaded() const							{ return allocator != NULL; }
			bool 	is_bold() const								{ return flag.isBitSet(FLAG__IS_BOLD); }
			bool 	is_italic() const							{ return flag.isBitSet(FLAG__IS_ITALIC); }
			
			u8		get_size_of_a_space(u8 font_size);

		protected:
					FontData()					{ allocator = NULL; current_font_size=0; }
			bool 	setup (Allocator *allocator, const char *filename, bool is_bold, bool is_italic);
			void 	unsetup();

		protected:
			stbtt_fontinfo	fi;

		private:
			static constexpr u8 FLAG__IS_BOLD 	= 0;
			static constexpr u8 FLAG__IS_ITALIC	= 1;

		private:
			void	priv_set_font_size (u8 size);

		private:
			Allocator 	*allocator;
			gos::Flag8	flag;
			u16			size_of_a_space;
			u8			current_font_size;
			u8 			curent_size_of_a_space;
			f32 		font_scale;

		friend gos::gui::FontFamily;
		};


		/**********************************
		 * @brief	gui::FontFamily
		 * 
		 */
		class FontFamily
		{
		public:
						~FontFamily()										{ unsetup(); }

			bool 		add_font_bold (const char *filename)				{ return priv_add_font(filename, true, false); }
			bool 		add_font_italic (const char *filename)				{ return priv_add_font(filename, false, true); }
			bool 		add_font_bold_italic (const char *filename)			{ return priv_add_font(filename, true, true); }

			FontData*	get_font(bool is_bold, bool is_italic);
			const char*	get_name() const									{ return name; }


		protected:
						FontFamily()										{ allocator = NULL; name[0] = 0x00; }

			bool		setup (Allocator *allocator, const char *family_name, const char *filename_regular_font);
			void 		unsetup();
			

		private:
			static constexpr u8 INDEX__REGULAR		= 0;
			static constexpr u8 INDEX__BOLD 		= 1;
			static constexpr u8 INDEX__ITALIC 		= 2;
			static constexpr u8 INDEX__BOLD_ITALIC 	= 3;

		private:
			u8 			priv_make_index (bool is_bold, bool is_italic) const;
			bool 		priv_add_font (const char *filename, bool is_bold, bool is_italic);

		private:
			Allocator 	*allocator;
			FontData		font_list[4];
			char		name[64];

		friend gos::gui::Glob;
		};
	} //namespace gui
} //namespace gos

#endif //_gosGUIFont_h_