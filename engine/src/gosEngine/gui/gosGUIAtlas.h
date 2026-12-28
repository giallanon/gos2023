#ifndef _gosGUIAtlas_h_
#define _gosGUIAtlas_h_
#include "gosGUIEnumAndDefine.h"
#include "../gos/gosFreespaceTracker2D.h"
#include "../gos/gosHashMap.h"


namespace gos
{ 
	namespace gui
	{
		class FontData; //Fwd

		/******************************************
		 * @brief	gui:Atlas
		 * 
		 */
		class Atlas
		{
		public:
					Atlas()						{ allocator = NULL; last_time_updated=0; }
					~Atlas()					{ unsetup();  }

			bool 	setup (Allocator *allocatorIN, u16 atlas_dim);
			void 	unsetup();

			u32 	get_last_time_updated() const	{ return last_time_updated; }
			void 	save_to_TGA(const char *filename);

			/*	@brief 	image_add
			 *			ritorna u32MAX in caso di fallimento
			 *			altrimenti ritorna un intero da usarsi come <key> nelle successive chiamata
			*/
			u32		image_add (const image::BufferA &src);
			bool	image_get (u32 key, gos::Rect2 *out) const;

			/*	@brief 	character_get_or_alloc
			 *			ritorna u32MAX in caso di fallimento
			 *			altrimenti ritorna un intero da usarsi come <key> nelle successive chiamata
			 *			Se <c> era gia' in lista, non lo adda una seconda volta
			*/
			u32 	character_get_or_alloc (UTF8Char c, FontData *font, u32 font_size, CharInfo *out);


			const image::BufferA*		get_alpha_buffer() const 			{ return &alpha_buffer; }
			u16							get_width() const					{ return alpha_buffer.getW(); }		
			u16							get_height() const					{ return alpha_buffer.getH(); }


		private:
			static constexpr u32 	FIRST_IMAGE_KEY = 0x10000000;
			static constexpr u16	TEMP_CHAR_BUFFER__DIMX = 256;
			static constexpr u16	TEMP_CHAR_BUFFER__DIMY = 256;

		private:
			typedef FastHashMap<u32, CharInfo>	CharInfoList;

		private:
			u32		priv_make_key_from_utf8 (UTF8Char c, const FontData *font, u32 font_size) const;
			u32 	priv_image_alloc (u32 dimx, u32 dimy, gos::Rect2 *out);

		private:
			Allocator				*allocator;
			u8						*temp_char_buffer;
			//image::BufferRGBA		rgba;
			image::BufferA			alpha_buffer;
			FreespaceTracker2D		free_space;
			u32 					next_image_key;
			u32 					last_time_updated;
			FastArray<Rect2>		image_list;
			CharInfoList			charInfo_list;
		};


	} //namespace image
 } //

#endif //_gosGUIAtlas_h_