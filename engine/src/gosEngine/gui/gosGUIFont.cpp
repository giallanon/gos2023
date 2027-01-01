#include "gosGUIFont.h"



using namespace gos;
using namespace gos::gui;


/***********************************************************************************************************
 * 
 * 		F O N T  D A T A
 * 
 * 
 ************************************************************************************************************/
bool FontData::setup (Allocator *allocatorIN, const char *filename, bool is_bold, bool is_italic)
{
	assert (NULL == allocator);
	flag.zero();
	
	u32 fsize;
	u8 *font_buffer = fs::file_load_in_memory (allocatorIN, filename, &fsize);
	if (NULL == font_buffer)
	{
		logger::err ("FontData::setup => can't load file %s\n", filename);
		return false;
	}

	if (0 == stbtt_InitFont(&fi, font_buffer, 0))
	{
		GOSFREE(allocatorIN, font_buffer);
		logger::err ("FontData::setup => stbtt_InitFont error for file %s\n", filename);
		return false;
	}

	allocator = allocatorIN;
	if (is_bold)	flag.set(FLAG__IS_BOLD);
	if (is_italic)	flag.set(FLAG__IS_ITALIC);


	//recupera la dimensione (non scalata) dello "spazio"
	int glyph_index = stbtt_FindGlyphIndex (&fi, (int)' ');
	int advanceWidth, leftSideBearing;
	stbtt_GetGlyphHMetrics(&fi, glyph_index, &advanceWidth, &leftSideBearing);
	size_of_a_space = (u16)advanceWidth;

	return true;

}

//*************************************************
void FontData::unsetup()
{
	if (NULL == allocator)
		return;
	
	GOSFREE(allocator, fi.data);
	allocator = NULL;
}

//*************************************************
u8 FontData::get_size_of_a_space(u8 font_size)
{
	priv_set_font_size(font_size);
	return curent_size_of_a_space;
}

//*************************************************
void FontData::priv_set_font_size (u8 size)
{
	if (current_font_size != size)
	{
		current_font_size = size;
		font_scale = stbtt_ScaleForPixelHeight(&fi, size);
		curent_size_of_a_space = (u8)(size_of_a_space * font_scale);
	}
}

i16 FontData::get_kern_advance(u8 font_size, u32 glyph_index1, u32 glyph_index2)
{
	int ret = stbtt_GetGlyphKernAdvance(&fi, (int)glyph_index1, (int)glyph_index2);
	priv_set_font_size(font_size);
	return (i16)(ret * font_scale);
}

//*************************************************
bool FontData::get_char_bitmap (UTF8Char c, u8 font_size, u8 *out_buffer, u32 out_buffer_dimx, u32 out_buffer_dimy, CharInfo *out)
{
	assert (NULL != out);
	priv_set_font_size(font_size);

	u32 unicode;
	if (!c.to_unicode(&unicode))
	{
		DBGBREAK;
		return false;
	}

	int glyph_index = stbtt_FindGlyphIndex (&fi, (int)unicode);
	if (0 == glyph_index)
	{
		return false;
	}
	out->glyph_index = glyph_index;

	//dimensioni del rect che ospita il char
	int x0, y0, x1, y1;
	stbtt_GetGlyphBitmapBox (&fi, glyph_index, font_scale, font_scale, &x0, &y0, &x1, &y1);
	out->atlas_width  = (u16)(x1 - x0);
	out->atlas_height = (u16)(y1 - y0);

	if (out->atlas_width > out_buffer_dimx || out->atlas_height > out_buffer_dimy)
	{
		return false;
	}

	stbtt_MakeGlyphBitmap(&fi, out_buffer, out_buffer_dimx, out_buffer_dimy, out_buffer_dimx, font_scale, font_scale, glyph_index);



	stbtt_GetGlyphBox(&fi, glyph_index, &x0, &y0, &x1, &y1);
	out->char_x0 = (i16)(x0 * font_scale);
	//out->char_y0 = (i16)(y0 * font_scale);
	// out->char_x1 = (i16)(x1 * font_scale);
	out->char_y1 = (i16)(y1 * font_scale);

	int advanceWidth, leftSideBearing;
	stbtt_GetGlyphHMetrics(&fi, glyph_index, &advanceWidth, &leftSideBearing);
	out->advance_width = (i16)(advanceWidth * font_scale);
	// out->left_side_bearing = (i16)(leftSideBearing * font_scale);;

	// int advanceHeight, topSideBearing;
	// stbtt_GetGlyphVMetrics(&fi, glyph_index, &advanceHeight, &topSideBearing);	
	// out->advance_height = (i16)(advanceHeight * font_scale);
	// out->top_side_bearing = (i16)(topSideBearing * font_scale);

	return true;
}

/***********************************************************************************************************
 * 
 * 		F O N T    F A M I L Y
 * 
 * 
 ************************************************************************************************************/
void FontFamily::unsetup()
{
	if (NULL == allocator)
		return;

	for (u8 i=0; i<4; i++)
		font_list[i].unsetup();

	allocator = NULL;
}

//****************************************
bool FontFamily::setup (Allocator *allocatorIN, const char *family_name, const char *filename_regular_font)
{
	assert (NULL == allocator);
	allocator = allocatorIN;
	sprintf_s (name, sizeof(name), "%s", family_name);
	return priv_add_font (filename_regular_font, false, false);
}

//****************************************
u8 FontFamily::priv_make_index (bool is_bold, bool is_italic) const
{
	u8 index = 0;
	if (is_bold)	index |= 0x01;
	if (is_italic)	index |= 0x02;
	return index;
}

//****************************************
bool FontFamily::priv_add_font (const char *filename, bool is_bold, bool is_italic)
{
	const u8 index = priv_make_index(is_bold, is_italic);
	if (font_list[index].is_loaded())
	{
		logger::err ("FontFamiliy[%s] already has a font @ intex %d\n", name, index);
		return false;
	}

	if (!font_list[index].setup (allocator, filename, is_bold, is_italic))
	{
		logger::err ("FontFamiliy[%s] error loading font [%s] @ intex %d\n", name, filename, index);
		return false;
	}

	return true;
}

//****************************************
FontData* FontFamily::get_font(bool is_bold, bool is_italic)
{
	if (is_bold)
	{
		if (is_italic)
		{
			if (font_list[INDEX__BOLD_ITALIC].is_loaded())	return &font_list[INDEX__BOLD_ITALIC];
			if (font_list[INDEX__BOLD].is_loaded())			return &font_list[INDEX__BOLD];
			if (font_list[INDEX__ITALIC].is_loaded())		return &font_list[INDEX__ITALIC];
			return &font_list[INDEX__REGULAR];
		}

		if (font_list[INDEX__BOLD].is_loaded())			return &font_list[INDEX__BOLD];
		return &font_list[INDEX__REGULAR];
	}

	if (is_italic)
	{
		if (font_list[INDEX__ITALIC].is_loaded())		return &font_list[INDEX__ITALIC];
	}


	return &font_list[INDEX__REGULAR];
}
