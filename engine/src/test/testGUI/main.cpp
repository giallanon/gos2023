#include "gosEngine.h"
#include "App.h"
#include "gosGUI.h"

using namespace gos;


void get_glyph_box (const stbtt_fontinfo *font, int glyph_index, f32 font_scale, gos::BBox2 *out)
{
	int x1, y1, x2, y2;
	stbtt_GetGlyphBitmapBox (font, glyph_index, font_scale, font_scale, &x1, &y1, &x2, &y2);
	out->x1 = (i16)x1;
	out->y1 = (i16)y1;
	out->x2 = (i16)x2;
	out->y2 = (i16)y2;
}

void test1()
{
	gos::Allocator *allocator = gos::getSysHeapAllocator();
	u32 fsize;
	u8 *font_buffer = fs::fileLoadInMemory (allocator, "/home/giallanon/gixprogram/gos2023/engine/common_assets/font/Ubuntu-Regular.ttf", &fsize);
	if (NULL == font_buffer)
	{
		logger::err ("can't load font file\n");
		return;
	}

	stbtt_fontinfo fi;
	if (0 == stbtt_InitFont(&fi, font_buffer, 0))
	{
		logger::err ("stbtt_InitFont error\n");
		return;
	}

	const f32 font_scale = stbtt_ScaleForPixelHeight(&fi, 24);

	// u32 height_to_next_row = 0;
	// {
	// 	int ascent, descent, lineGap;
	// 	stbtt_GetFontVMetrics(&fi, &ascent, &descent, &lineGap);

	// 	height_to_next_row = (u32)math::round(font_scale * (f32)(ascent - descent + lineGap));
	// }

	int glyph_index = stbtt_FindGlyphIndex (&fi, 'p');
	assert (0 != glyph_index);

	gos::BBox2 bbox;
	get_glyph_box (&fi, glyph_index, font_scale, &bbox);


	constexpr u16 BUFFER_W = 32;
	constexpr u16 BUFFER_H = 32;
	u8 buffer[BUFFER_W*BUFFER_H];
	memset (buffer, 0, sizeof(buffer));
	stbtt_MakeGlyphBitmap(&fi, buffer, BUFFER_W, BUFFER_H, BUFFER_W, font_scale, font_scale, glyph_index);


	image::BufferRGBA rgba;
	rgba.alloc (allocator, 512, 512);
	rgba.clear (0,0,0,0);
	for (u32 y=0; y<BUFFER_H; y++)
	{
		for (u32 x=0; x<BUFFER_W; x++)
		{
			const u8 a = buffer[x + BUFFER_W*y];
			rgba.putPixel (x,y, a,a,a,a);
		}
	}
	rgba.saveAsTGA ("@w/test.tga");
	rgba.free(allocator);


	{
		const f32 font_scale = stbtt_ScaleForPixelHeight(&fi, 16);

		int glyph_index = stbtt_FindGlyphIndex (&fi, 'p');
		assert (0 != glyph_index);

		gos::BBox2 bbox;
		get_glyph_box (&fi, glyph_index, font_scale, &bbox);


		constexpr u16 BUFFER_W = 32;
		constexpr u16 BUFFER_H = 32;
		u8 buffer[BUFFER_W*BUFFER_H];
		memset (buffer, 0, sizeof(buffer));
		stbtt_MakeGlyphBitmap(&fi, buffer, BUFFER_W, BUFFER_H, BUFFER_W, font_scale, font_scale, glyph_index);


		image::BufferRGBA rgba;
		rgba.alloc (allocator, 512, 512);
		rgba.clear (0,0,0,0);
		for (u32 y=0; y<BUFFER_H; y++)
		{
			for (u32 x=0; x<BUFFER_W; x++)
			{
				const u8 a = buffer[x + BUFFER_W*y];
				rgba.putPixel (x,y, a,a,a,a);
			}
		}
		rgba.saveAsTGA ("@w/test2.tga");
		rgba.free(allocator);
	}	



	GOSFREE(allocator, fi.data);
}


//******************************** 
void test2(gos::Engine *engine)
{
	gui::init(engine);

	gui::FontFamily *ff = gui::font_family_create("font", "@common/font/Ubuntu-Regular.ttf");
	gui::Font *font = ff->get_font(false, false);

	gui::debug__save_atlas_to_TGA("@w/aaa.tga");


	image::BufferRGBA dst;
	dst.alloc (gos::getScrapAllocator(), 1024, 1024);
	dst.clear(ColorU32(0,100,100,255));
	
	
	gui::debug_render (font, 34, dst, "Heljo World");
	dst.saveAsTGA("@w/dst.tga");
	dst.free(gos::getScrapAllocator());




}

//******************************** 
int main()
{
    gos::sGOSInit init;
    init.memory__set_default_for_games();
    

    init.set_log_mode (gos::sGOSInit::eLogMode::both_console_and_file, 1);
	if (!gos::init (init, "gosEngine"))
		return -1;

	fs::addAlias ("@common", "../../common_assets", eAliasPathMode::relativeToAppFolder);


    {
        gos::Engine engine;
        if (!engine.setup (1600, 700, "testGUI"))
            return -2;

        //if (!engine.asset_build())  return -3;
        //if (!engine.asset_rebuildAll())  return -3;

        if (engine.setup_renderPipe())
        {
			//test1();
			test2(&engine);


			App app;
			//app.enable_asset_monitor();
			app.run (&engine);

			gui::deinit();

        }
    }
    

    gos::deinit();
    return 0;
}

