#ifndef _gosGUI_h_
#define _gosGUI_h_
#include "gosGUIEnumAndDefine.h"
#include "gosGUIFont.h"



namespace gos
{ 
	namespace gui
	{
		bool	init(gos::Engine *engine);
		void	deinit();

		FontFamily*		font_family_create (const char *family_name, const char *filename_regular_font);
		FontFamily*		font_family_get_by_name (const char *family_name);

		void			character_get (UTF8Char c, Font *font, u32 font_size, gui::CharInfo *out);


		void			on__render();


		void			debug_render (Font *font, u32 font_size, image::BufferRGBA &dst, const char *str);
		void 			debug__save_atlas_to_TGA(const char *filename);

	} //namespace image
 } //namespace gos

#endif //_gosImage_h_