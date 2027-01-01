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
							Glob()													{ allocator = NULL; }
							~Glob()													{ unsetup(); }

			bool			setup(Allocator *allocator, u16 atlas_dim, gos::Engine *engine);
			void 			unsetup();

			Desktop* 		get_desktop() const										{ return desktop; }
			bool			input_is_enabled() const								{ return is_input_enabled; }
			void			input_enable(bool b=true);
			void			input_disable()										 	{ input_enable(false); }
			void 			input_toggle();
			void 			schedule_resolve (const GUIHandle h);
			void 			handle_input();
			void 			on__render(gui::Renderer *renderer);


			//====================== font
			FontFamily*		font_family_create (const char *family_name, const char *filename_regular_font);
			FontFamily*		font_family_get_by_name (const char *family_name);
			Font* 			font_create (const char *font_name, const char *family_name, u8 font_size, bool bAdd_default_ASCII);
			Font* 			font_get_by_name (const char *font_name);


			//====================== text
			void 			character_get (UTF8Char c, FontData *font, u32 font_size, CharInfo *out);
			void			text_render__single_line (FontData *fd, u8 font_size, const char *str, RCharList *out, gos::BBox2 *out_bbox);

			//====================== mouse
			GUIHandle 		mouse_get_object_that_owns_me() const					{ return hObjThatCapturedTheMouse; }
			bool 			mouse_is_captured() const								{ return hObjThatCapturedTheMouse.is_valid(); }
			bool 			mouse_capture (GUIHandle h);
			void 			mouse_release_capture (GUIHandle h);

			//====================== gui object
			Object* 		object_get_from_handle(const GUIHandle h);
			void 			object_delete (const GUIHandle h);
			bool 			object_bind (gui::Object *o);
			Object* 		object_unbind (const GUIHandle h);
			

			//====================== atlas
			bool			atlas_get_image (u32 key, gos::Rect2 *out) const		{ return atlas.image_get(key, out); }
			bool			atlas_get_image_bianca (gos::Rect2 *out) const			{ return atlas.image_get(key_image_bianca, out); }
			bool 			atlas_get_image_quarto_di_cerchio_pieno (u8 radius, gos::Rect2 *out);
			bool 			atlas_get_image_quarto_di_circonferenza (u8 radius, u8 spessore_bordo, gos::Rect2 *out);
			bool 			atlas_get_image_quarto_di_rect (u8 lato, u8 spessore_bordo, gos::Rect2*out);
			bool 			atlas_get_image_line_ori (u8 spessore_bordo, gos::Rect2*out);

#ifdef _DEBUG
			void 			debug__save_atlas_to_TGA(const char *filename);
			bool 			debug__checkIsInToBeResolvedList(GUIHandle h);
#endif

		private:
			struct SpecialImages
			{
				u32	atlas_key;
				u32	user_data;
			};

		private:
			void 			priv_handle_resolve();
			u32 			priv_add_white_image_to_atlas();
			void 			priv_setup_input();
			
		private:
			Allocator				*allocator;
			gos::Engine				*eng;
			Atlas					atlas;
			u32						atlas_last_time_updated;
			input::Context     		*input_ctx;
			bool					is_input_enabled;

			FastArray<FontFamily*>	font_family;
			FastArray<Font>			font_list;
			TextureH				handle_texture_atlas;
			HandleList<GUIHandle,gui::Object*>	handleList;
			FastArray<GUIHandle>	childThatNeedAResolve;
			FastArray<GUIHandle>	childThatNeedAResolve2;
			gui::Desktop			*desktop;
			GUIHandle				hObjThatCapturedTheMouse;
			u32						key_image_bianca;
			FastArray<SpecialImages>	quarti_di_cerchio_pieno;
			FastArray<SpecialImages>	quarti_di_circonferenza;
			FastArray<SpecialImages>	quarti_di_rect;
			FastArray<SpecialImages>	line_ori;

		};
	} //namespace gui
} //namespace gos

#endif //_gosGUIGlob_h_