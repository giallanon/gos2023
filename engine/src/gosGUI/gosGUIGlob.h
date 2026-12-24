#ifndef _gosGUIGlob_h_
#define _gosGUIGlob_h_
#include "gosGUIEnumAndDefine.h"
#include "gosGUIFont.h"
#include "gosGUIAtlas.h"
#include "gosGUIRenderer.h"

namespace gos
{ 
	namespace gui
	{
		/************************************
		 * @brief	gui::Glob
		 * 			Manager per uso interno, contiene
		 * 			tutte le "globali" per gestire la GUI
		 */
		class Glob
		{
		public:
							Glob()							{ allocator = NULL; }
							~Glob()							{ unsetup(); }

			bool			setup(Allocator *allocator, u16 atlas_dim, gos::Engine *engine);
			void 			unsetup();

			FontFamily*		font_family_create (const char *family_name, const char *filename_regular_font);
			FontFamily*		font_family_get_by_name (const char *family_name);
			void 			character_get (UTF8Char c, Font *font, u32 font_size, CharInfo *out);

			void 			on__render();
			void 			debug__save_atlas_to_TGA(const char *filename);
			void			debug_render (Font *font, u32 font_size, image::BufferRGBA &dst, const char *str);
			
		private:
			Allocator				*allocator;
			gos::Engine				*eng;
			Atlas					atlas;
			u32						atlas_last_time_updated;
			FastArray<FontFamily*>	font_family;
			Renderer				*renderer;
			TextureH				handle_texture_atlas;
			gpu::StageHelper		stageHelper;
		};
	} //namespace gui
} //namespace gos

#endif //_gosGUIGlob_h_