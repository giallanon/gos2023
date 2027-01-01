#include "gosGUI.h"
#include "../gos/memory/gosAllocatorHeap.h"
#include "gosGUIGlob.h"

using namespace gos;

typedef gos::AllocatorHeap<gos::AllocPolicy_Track_simple, gos::AllocPolicy_Thread_Safe>		GOSGUIAllocatorTS;


static GOSGUIAllocatorTS	*guiAllocator = NULL;
static gos::gui::Glob		theGUI;

//***********************************************************
void gui::internal_deinit()
{
	if (NULL == guiAllocator)
		return;

	theGUI.unsetup();

	delete guiAllocator;
	guiAllocator = NULL;
}

//***********************************************************
bool gui::internal_init(gos::Engine *engine)
{
	guiAllocator = new GOSGUIAllocatorTS("GUI");
	guiAllocator->setup (128 * 1024 * 1024);

	return theGUI.setup (guiAllocator, 1024, engine);
}

//***********************************************************
Allocator*	gui::get_allocator()	{ return guiAllocator; }

//***********************************************************
gui::FontFamily* gui::font_family_create (const char *family_name, const char *filename_regular_font)		{ return theGUI.font_family_create (family_name, filename_regular_font); }
gui::FontFamily* gui::font_family_get_by_name (const char *family_name)										{ return theGUI.font_family_get_by_name (family_name); }
void gui::internal_on__render(gui::Renderer *renderer)														{ theGUI.on__render(renderer); }
gui::Font* gui::font_create (const char *font_name, const char *family_name, u8 font_size, bool bAdd_default_ASCII)		{ return theGUI.font_create (font_name, family_name, font_size, bAdd_default_ASCII); }
gui::Font* gui::font_get_by_name (const char *font_name)													{ return theGUI.font_get_by_name(font_name); }
gui::Font* gui::font_get_default()																			{ return theGUI.font_get_by_name("default"); }
gui::Object* gui::object_get_from_handle(const GUIHandle h)													{ return theGUI.object_get_from_handle(h); }
void gui::object_delete (const GUIHandle h)																	{ theGUI.object_delete(h); }
bool gui::object_bind (gui::Object *o)																		{ return theGUI.object_bind(o); }
gui::Object* gui::object_unbind (const GUIHandle h)															{ return theGUI.object_unbind(h); }

gui::Desktop* gui::get_desktop()																			{ return theGUI.get_desktop(); }

GUIHandle gui::mouse_get_object_that_owns_me()																{ return theGUI.mouse_get_object_that_owns_me(); }
bool gui::mouse_is_captured()																				{ return theGUI.mouse_is_captured(); }
bool gui::mouse_capture (GUIHandle h)																		{ return theGUI.mouse_capture(h); }
void gui::mouse_release_capture (GUIHandle h)																{ theGUI.mouse_release_capture(h); }
void gui::internal_schedule_resolve(GUIHandle h)															{ theGUI.schedule_resolve(h); }
void gui::internal_handle_input()																			{ theGUI.handle_input(); }

bool gui::internal_input_is_enabled()																		{ return theGUI.input_is_enabled(); }
void gui::internal_input_enable(bool b)																		{ theGUI.input_enable(b); }
void gui::internal_input_disable()																			{ theGUI.input_disable(); }
void gui::internal_input_toggle()																			{ theGUI.input_toggle(); }

void gui::text_render__single_line (FontData *fd, u8 font_size, const char *strIN, RCharList *out, gos::BBox2 *out_bbox)
{
	theGUI.text_render__single_line (fd, font_size, strIN, out, out_bbox);
}

#ifdef _DEBUG
bool gui::debug__checkIsInToBeResolvedList (GUIHandle h)													{ return theGUI.debug__checkIsInToBeResolvedList(h); }
void gui::debug__save_atlas_to_TGA(const char *filename)													{ theGUI.debug__save_atlas_to_TGA(filename); }

#endif