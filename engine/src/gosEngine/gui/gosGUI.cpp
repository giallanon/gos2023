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
gui::FontFamily* gui::font_family_create (const char *family_name, const char *filename_regular_font)		{ return theGUI.font_family_create (family_name, filename_regular_font); }
gui::FontFamily* gui::font_family_get_by_name (const char *family_name)										{ return theGUI.font_family_get_by_name (family_name); }
void gui::character_get (UTF8Char c, Font *font, u32 font_size, gui::CharInfo *out)							{ return theGUI.character_get(c, font, font_size, out); }
void gui::debug__save_atlas_to_TGA(const char *filename)													{ theGUI.debug__save_atlas_to_TGA(filename); }
void gui::debug_render (Font *font, u32 font_size, image::BufferRGBA &dst, const char *str)					{ theGUI.debug_render (font, font_size, dst, str); }
void gui::internal_on__render(gui::Renderer *renderer)														{ theGUI.on__render(renderer); }
