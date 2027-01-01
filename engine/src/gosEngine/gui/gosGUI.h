#ifndef _gosGUI_h_
#define _gosGUI_h_
#include "gosGUIEnumAndDefine.h"
#include "gosGUIFont.h"
#include "gosGUIDiv.h"


namespace gos
{ 
	namespace gui
	{
		bool			internal_init(gos::Engine *engine);
		void			internal_deinit();
		void			internal_on__render(gui::Renderer *renderer);
		void 			internal_schedule_resolve(GUIHandle h);
		void 			internal_handle_input();

		bool			internal_input_is_enabled();
		void			internal_input_enable(bool b);
		void			internal_input_disable();
		void			internal_input_toggle();
		
		Desktop* 		get_desktop();

		//====================== font
		FontFamily*		font_family_create (const char *family_name, const char *filename_regular_font);
		FontFamily*		font_family_get_by_name (const char *family_name);
		
		Font*			font_create(const char *font_name, const char *family_name, u8 font_size, bool bAdd_default_ASCII);
		Font*			font_get_by_name (const char *font_name);
		Font*			font_get_default();

		//====================== text
		void 			text_render__single_line (FontData *fd, u8 font_size, const char *strIN, RCharList *out, gos::BBox2 *out_bbox);

		//====================== mouse
		GUIHandle 		mouse_get_object_that_owns_me();
		bool 			mouse_is_captured();
		bool 			mouse_capture (GUIHandle h);
		void 			mouse_release_capture (GUIHandle h);

		//====================== gui object
		Object* 		object_get_from_handle(const GUIHandle h);
		void 			object_delete (const GUIHandle h);
		bool 			object_bind (gui::Object *o);
		Object* 		object_unbind (const GUIHandle h);
		

#ifdef _DEBUG
		void 			debug__save_atlas_to_TGA(const char *filename);
		bool 			debug__checkIsInToBeResolvedList (GUIHandle h);
#endif

	} //namespace image
 } //namespace gos

#endif //_gosImage_h_