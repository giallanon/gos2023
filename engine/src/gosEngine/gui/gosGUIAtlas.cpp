#include "gosGUIAtlas.h"
#include "gosGUIFont.h"

using namespace gos;
using namespace gos::gui;


//***********************************************************
void Atlas::unsetup()
{
	if (NULL == allocator)
		return;

	//rgba.free(allocator);
	alpha_buffer.free(allocator);

	free_space.unsetup();
	image_list.unsetup();
	charInfo_list.unsetup();

	GOSFREE(allocator, temp_char_buffer);

	allocator = NULL;
}

//***********************************************************
bool Atlas::setup (Allocator *allocatorIN, u16 atlas_dim)
{
	allocator = allocatorIN;

	// rgba.alloc (allocator, atlas_dim, atlas_dim);
	// rgba.clear (0, 0, 0, 0);
	alpha_buffer.alloc (allocator, atlas_dim, atlas_dim);
	alpha_buffer.clear (0);

	temp_char_buffer = GOSALLOCT(u8*, allocator, TEMP_CHAR_BUFFER__DIMX * TEMP_CHAR_BUFFER__DIMY);

	free_space.setup(allocator, atlas_dim, atlas_dim, 1);

	next_image_key = FIRST_IMAGE_KEY;
	image_list.setup (allocator, 256);
	charInfo_list.setup (allocator, 1024);
	return true;
}

//***********************************************************
void Atlas::save_to_TGA(const char *filename)
{
	//rgba.save_as_TGA (filename);
	alpha_buffer.save_as_TGA(filename);
}

//***********************************************************
u32 Atlas::priv_image_alloc (u32 dimx, u32 dimy, Rect2 *out)
{
	assert (NULL != out);
	const u32 key = next_image_key++;

	u32 x, y;
	if (free_space.alloc(dimx+1, dimy+1, &x, &y))
	{
		last_time_updated++;
		out->x = (u16)x;
		out->y = (u16)y;
		out->dimx = (u16)dimx;
		out->dimy = (u16)dimy;
		return key;
	}

	logger::err ("gui::Atlas::image_alloc() => can't reserve space in atlas\n");
	return u32MAX;
}

//***********************************************************
bool Atlas::image_get (u32 key, Rect2 *out) const
{
	assert (NULL != out);
	assert (key >= FIRST_IMAGE_KEY);
	const u32 index = key - FIRST_IMAGE_KEY;
	if (index >= image_list.getNElem())
	{
		DBGBREAK;
		out->x = out->y = out->dimx = out->dimy = 0;
		return false;
	}

	*out = image_list(index);
	return true;
}

//***********************************************************
u32 Atlas::image_add (const image::BufferA &src)
{
	const u32 dimx = src.getW();
	const u32 dimy = src.getH();
	gos::Rect2 r;
	const u32 key = priv_image_alloc(dimx, dimy, &r);
	if (u32MAX == key)
	{
		DBGBREAK;
		return key;
	}

	image_list.append(r);
	image::BufferA::blt (alpha_buffer, (i16)r.x, (i16)r.y, src, 0, 0, (i16)dimx, (i16)dimy);
	return key;
}

//***********************************************************
u32 Atlas::priv_make_key_from_utf8 (UTF8Char c, const FontData *font, u32 font_size) const
{
	/*
		il max unicode val e' 0x0010FFFF
		Il bit MSB e' riservato per le immagini quindi utilizzo i 10 bit MSB (escluso il + singificativo)
		per memorizzare il font_size e il tipo di font (regular, bold, italic..(

		BSSAAAAA AAA1xxxx xxxxxxxx xxxxxxxx
			B = riservato per discriminare tra unicode e immagini (0 = unicode, 1 = immagine)
			SS = 2 bit usati per memorizzare il tipo di font
			AAAAAAAA = 8 bit, usati per memorizzare font_size
			1xxxxxxxxxxx = 21 bit per memorizzare unicode
	*/

	assert (c.isValidUTF8Sequence());
	u32 unicode;
	if (!c.to_unicode(&unicode))
	{
		DBGBREAK;
		return u32MAX;
	}
	assert(unicode <= 0x0010FFFF);
	assert(font_size <= 0xff);

	u32 key = unicode | (font_size << 21);
	
	if (font->is_bold())	key |= (0x00000001 << 29);
	if (font->is_italic())	key |= (0x00000001 << 30);
	
	assert (0 == (key & 0x10000000));
	assert (unicode == (key & 0x0010FFFF) );
	assert (font_size == ((key >> 21) & 0xFF) );
		
	return key;
}

//***********************************************************
u32 Atlas::character_get_or_alloc (UTF8Char c, FontData *font, u32 font_size, CharInfo *out)
{
	assert (NULL != out);
	assert (font_size <= 0xFF);
	const u32 key = priv_make_key_from_utf8 (c, font, font_size);

	CharInfoList::Position pos;
	if (charInfo_list.findWithPos (key, out, &pos))
	{
		//char gia' esistente nell'atlas
		return key;
	}

	//recupera la bitmap del char
	if (!font->get_char_bitmap (c, font_size, temp_char_buffer, TEMP_CHAR_BUFFER__DIMX, TEMP_CHAR_BUFFER__DIMY, out))
	{
		return character_get_or_alloc('?', font, font_size, out);
		//return u32MAX;
	}

	//riservo spazio nell'atlas e ci copio il char
	u32 x, y;
	if (free_space.alloc (out->atlas_width+1, out->atlas_height+1, &x, &y))
	{
		out->atlas_x = (u16)x;
		out->atlas_y = (u16)y;

		charInfo_list.insertInPosition(pos, *out);

		//copio la bmp nell'atlas e mi segno che l'atlas e' stato modificato
		last_time_updated++;
		for (u32 y=0; y<out->atlas_height; y++)
		{
			const u32 yy = out->atlas_y +y;

			for (u32 x=0; x<out->atlas_width; x++)
			{
				const u8 a = temp_char_buffer[x + TEMP_CHAR_BUFFER__DIMX*y];
			
				//if (a > 0)	rgba.putPixel (out->atlas_x+x, yy, a,a,a,a);
				alpha_buffer.putPixel(out->atlas_x+x, yy, a);
			}
		}		
		return key;
	}
                
	logger::err ("gui::Atlas::alloc_character() => can't reserve space in atlas\n");
	return u32MAX;
}

