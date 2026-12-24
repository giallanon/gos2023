#include "gosGUIGlob.h"

using namespace gos;
using namespace gos::gui;

//***********************************************************
void Glob::unsetup()
{
	if (NULL == allocator)
		return;

	eng->renderPipe.remove_renderer(renderer);
	renderer = NULL;

	stageHelper.unsetup();
	eng->release(handle_texture_atlas);

	atlas.unsetup();

	const u32 N = font_family.getNElem();
	for (u32 i=0; i<N; i++)	
	{
		GOSDELETE(allocator, font_family[i]);
	}
	font_family.unsetup();


	allocator = NULL;
}

//***********************************************************
bool Glob::setup (Allocator *allocatorIN, u16 atlas_dim, gos::Engine *engine)
{
	allocator = allocatorIN;
	eng = engine;
	atlas.setup(allocator, atlas_dim);
	atlas_last_time_updated = u32MAX;
	
	font_family.setup (allocator, 8);
	
	stageHelper.setup(engine->gpu, atlas_dim * atlas_dim * 4);
	renderer = eng->renderPipe.add_gui_renderer<gui::Renderer>();
	eng->texture2D_create (atlas_dim, atlas_dim, 1, eImageFormat::U8_RGBA, eMemAccessMode::shared_cpuW, atlas.getRGBA()->_bufferRGBA, &handle_texture_atlas, stageHelper);
	return true;
}

//***********************************************************
FontFamily* Glob::font_family_get_by_name (const char *family_name)
{
	const u32 N = font_family.getNElem();
	for (u32 i=0; i<N; i++)
	{
		if (string::utf8::areEqual(family_name, font_family(i)->get_name(), true))
			return font_family[i];
	}

	return NULL;
}

//***********************************************************
FontFamily* Glob::font_family_create (const char *family_name, const char *filename_regular_font)
{
	assert (NULL == font_family_get_by_name(family_name));

	FontFamily *ff = GOSNEW(allocator, FontFamily)();
	if (!ff->setup(allocator, family_name, filename_regular_font))
		return NULL;

	font_family.append(ff);

	{
		//ApQ
		//<current_point+x0,baseline+y0> to <current_point+x1,baseline+y1>.
		gui::CharInfo ci;
		character_get ('A', ff->get_font(false, false), 20, &ci);
		character_get ('p', ff->get_font(false, false), 20, &ci);
		character_get ('Q', ff->get_font(false, false), 20, &ci);
		character_get ('O', ff->get_font(false, false), 20, &ci);
	}



	//aggiungo d'ufficio i caratteri ASCII convenzionali
	for (u8 size=20; size<24; size++)
	{
		for (u8 i=33; i<127; i++)
		{
			gui::CharInfo ci;
			UTF8Char c(i);
			character_get (c, ff->get_font(false, false), size, &ci);
		}
	}
	return ff;
}

//***********************************************************
void Glob::character_get (UTF8Char c, Font *font, u32 font_size, gui::CharInfo *out)
{
	assert (NULL != out);
	atlas.character_get_or_alloc (c, font, font_size, out);
}

//***********************************************************
void Glob::debug__save_atlas_to_TGA(const char *filename)
{
	atlas.save_to_TGA(filename);
}


//***********************************************************
void Glob::debug_render (Font *font, u32 font_size, image::BufferRGBA &dst, const char *str)
{
	const image::BufferRGBA	*src = atlas.getRGBA();
	i16 pen_x = 50;
	i16 pen_y = 50;	//baseline

	u32 prev_glyph_index = u32MAX;
	u32 i=0;
	while (str[i])
	{
		const char cur_char = str[i++];

		CharInfo ci;
		character_get (cur_char, font, font_size, &ci);

		if (u32MAX != prev_glyph_index)
			pen_x += font->get_kern_advance(font_size, prev_glyph_index, ci.glyph_index);
		prev_glyph_index = ci.glyph_index;


		i16 y1 = pen_y - ci.char_y1;
		i16 x1 = pen_x + ci.char_x0;
		image::BufferRGBA::blt (dst, x1, y1, *src, ci.atlas_x, ci.atlas_y, ci.atlas_width, ci.atlas_height, image::BufferRGBA::eAlphaOP::copyOnlyIfAlphaIsNotZero);

		pen_x += ci.advance_width;

	}
}

/***********************************************************
 * chiamata da DefaulApp
 */
void Glob::on__render()
{
	if (atlas_last_time_updated != atlas.get_last_time_updated())
	{
		atlas_last_time_updated = atlas.get_last_time_updated();
		const TextureData *tex_data;
		eng->get(handle_texture_atlas, &tex_data);
		stageHelper.begin();
		stageHelper.rawDataToTexture (atlas.getRGBA()->_bufferRGBA, tex_data->texHandle, 0);
		stageHelper.submit();
	}


	renderer->begin();
	renderer->set_texture (handle_texture_atlas, atlas.get_width(), atlas.get_height());
	renderer->add_quad(50, 50, 11, 13, 0, 0, 11, 13, ColorU32(0xFF00FF00));
	//renderer->add_quad(0, 0, 1024, 1024, 0, 0, 11, 13, ColorU32(0xFF00FF00));
	renderer->end();

}

