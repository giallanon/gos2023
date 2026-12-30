#include "gosGUIGlob.h"
#include "gosGUIRenderer.h"
#include "gosGUIObject.h"

using namespace gos;
using namespace gos::gui;

//***********************************************************
bool Glob::setup (Allocator *allocatorIN, u16 atlas_dim, gos::Engine *engine)
{
	allocator = allocatorIN;
	eng = engine;
	atlas.setup(allocator, atlas_dim);
	atlas_last_time_updated = u32MAX;
	
	font_family.setup (allocator, 8);
	font_list.setup (allocator, 8);
	
	//texture 8bit solo channel R in cui ci metto solo l'alpha channel
	TexChannelSwizzle swizzle;
	swizzle.r = swizzle.g = swizzle.b = eTexChannelSwizzle::ONE;
	swizzle.a = eTexChannelSwizzle::RED;
	eng->texture2D_create (atlas_dim, atlas_dim, 1, eImageFormat::U8_R, eMemAccessMode::onGPU, NULL, &handle_texture_atlas, swizzle);

	handleList.setup(allocator);
	childThatNeedAResolve.setup (allocator, 128);
	childThatNeedAResolve2.setup (allocator, 128);

	quarti_di_cerchio_pieno.setup(allocator, 64);
	quarti_di_circonferenza.setup(allocator, 64);
	quarti_di_rect.setup(allocator, 64);
	line_ori.setup(allocator, 64);


	//aggiungo alcune immagini all'atlas
	Rect2 r;
	key_image_bianca = priv_add_white_image_to_atlas();

	//input
	is_input_enabled = false;
	priv_setup_input();


	//creo il desktop
	desktop = GOSNEW(allocator, gui::Desktop)("desktop", 64);
	object_bind (desktop);
	//gui::Div *div = guiGlobal->desktop->add<gui::Div> (0, 0, 300, "10-", "debug", true, false);	

	return true;
}

//***********************************************************
void Glob::unsetup()
{
	if (NULL == allocator)
		return;

	object_delete (desktop->handle);
	GOSDELETE_AND_NULL(allocator, input_ctx);
	
	eng->release(handle_texture_atlas);

	atlas.unsetup();

	const u32 N = font_family.get_num();
	for (u32 i=0; i<N; i++)	
	{
		GOSDELETE_AND_NULL(allocator, font_family[i]);
	}
	font_family.unsetup();
	font_list.unsetup();

	handleList.unsetup();
	childThatNeedAResolve.unsetup();
	childThatNeedAResolve2.unsetup();
	hObjThatCapturedTheMouse.setInvalid();
	quarti_di_cerchio_pieno.unsetup();
	quarti_di_circonferenza.unsetup();
	quarti_di_rect.unsetup();
	line_ori.unsetup();
	
	allocator = NULL;
}

//***********************************************************
void Glob::priv_setup_input()
{
	input_ctx = GOSNEW(allocator, input::Context)("gui");
	(*input_ctx)
		.action_add ("mouse_move_x_ABS")
		.action_add ("mouse_move_y_ABS")
		.action_add ("mouse_move_x_REL")
		.action_add ("mouse_move_y_REL")
		.action_add ("mouse_wheel")
		.action_add ("mouse_left_pressed")
		.action_add ("mouse_left_released")
		.action_add ("mouse_right_pressed")
		.action_add ("mouse_right_released")
		.action_add ("mouse_middle_pressed")
		.action_add ("mouse_middle_released");

	input_ctx->action_bind_to_axleABS ("mouse_move_x_ABS", 	input::eOrigin::mouse, input::eAxle::x);
	input_ctx->action_bind_to_axleABS ("mouse_move_y_ABS", 	input::eOrigin::mouse, input::eAxle::y);
	input_ctx->action_bind_to_axleREL ("mouse_move_x_REL", 	input::eOrigin::mouse, input::eAxle::x, input::eAxleDirection::both);
	input_ctx->action_bind_to_axleREL ("mouse_move_y_REL", 	input::eOrigin::mouse, input::eAxle::y, input::eAxleDirection::both);    
	input_ctx->action_bind_to_axleREL ("mouse_wheel", 		input::eOrigin::mouse, input::eAxle::z, input::eAxleDirection::both);

	input_ctx->action_bind_to_btn ("mouse_left_pressed", 	input::eOrigin::mouse, GOS_BUTTON_MOUSE_LEFT, input::eButtonStatus::pressed);
	input_ctx->action_bind_to_btn ("mouse_left_released", 	input::eOrigin::mouse, GOS_BUTTON_MOUSE_LEFT, input::eButtonStatus::released);
	input_ctx->action_bind_to_btn ("mouse_right_pressed", 	input::eOrigin::mouse, GOS_BUTTON_MOUSE_RIGHT, input::eButtonStatus::pressed);
	input_ctx->action_bind_to_btn ("mouse_right_released", 	input::eOrigin::mouse, GOS_BUTTON_MOUSE_RIGHT, input::eButtonStatus::released);
	input_ctx->action_bind_to_btn ("mouse_middle_pressed", 	input::eOrigin::mouse, GOS_BUTTON_MOUSE_MIDDLE, input::eButtonStatus::pressed);
	input_ctx->action_bind_to_btn ("mouse_middle_released", input::eOrigin::mouse, GOS_BUTTON_MOUSE_MIDDLE, input::eButtonStatus::released);
}

//***********************************************************
void Glob::input_enable(bool b)
{
	if (b)
	{
		if (!is_input_enabled)
		{
			is_input_enabled = true;
			eng->mouse_set_mode(input::eMouseMode::absolute);
			eng->input_ctx_stack->push(input_ctx);
		}
	}
	else
	{
		if (is_input_enabled)
		{
			is_input_enabled = false;
			eng->mouse_set_mode(input::eMouseMode::relative);
			eng->input_ctx_stack->remove(input_ctx);
		}
	}
}

//***********************************************************
void Glob::input_toggle()
{
	if (input_is_enabled())
		input_enable(false);
	else
		input_enable(true);
}

//***********************************************************
u32  Glob::priv_add_white_image_to_atlas()
{
	image::BufferA alpha_buffer;
	alpha_buffer.alloc (gos::getScrapAllocator(), 32, 32);
	alpha_buffer.clear(0xFF);
	const u32 key = atlas.image_add(alpha_buffer);
	alpha_buffer.free(gos::getScrapAllocator());
	return key;
}

//********************************************
bool Glob::atlas_get_image_quarto_di_cerchio_pieno (u8 radius, gos::Rect2 *out)
{
	const u32 N = quarti_di_cerchio_pieno.get_num();
	for (u32 i=0; i<N;i++)
	{
		if (quarti_di_cerchio_pieno(i).user_data == radius)
			return atlas.image_get(quarti_di_cerchio_pieno(i).atlas_key, out);
	}

	gos::Allocator *allocator = gos::getScrapAllocator();
	image::BufferA alpha_buffer;
	alpha_buffer.alloc(allocator, radius, radius);
	alpha_buffer.clear (0);
	alpha_buffer.circleSoloQuadranteTopLeft (0, 0, radius, 255);
	const u32 key = atlas.image_add (alpha_buffer);
	alpha_buffer.free(allocator);
	
	quarti_di_cerchio_pieno[N].atlas_key = key;
	quarti_di_cerchio_pieno[N].user_data = radius;
	return key;
}

//********************************************
bool Glob::atlas_get_image_quarto_di_circonferenza (u8 radius, u8 spessore_bordo, gos::Rect2 *out)
{
	const u32 user_data = radius | ((u32)spessore_bordo << 8);
	const u32 N = quarti_di_circonferenza.get_num();
	for (u32 i=0; i<N;i++)
	{
		if (quarti_di_circonferenza(i).user_data == user_data)
			return atlas.image_get(quarti_di_circonferenza(i).atlas_key, out);
	}

	Allocator *allocator = gos::getScrapAllocator();
	image::BufferA alpha_buffer;

	alpha_buffer.alloc(allocator, radius, radius);
	alpha_buffer.clear (0);
	alpha_buffer.circonferenzaSoloQuadranteTopLeft (0, 0, radius, spessore_bordo, 255);
	const u32 key = atlas.image_add(alpha_buffer);
	alpha_buffer.free(allocator);
	
	quarti_di_circonferenza[N].atlas_key = key;
	quarti_di_circonferenza[N].user_data = user_data;
	return key;
}

//********************************************
bool Glob::atlas_get_image_quarto_di_rect (u8 lato, u8 spessore_bordo, gos::Rect2*out)
{
	const u32 N = quarti_di_rect.get_num();
	for (u32 i=0; i<N;i++)
	{
		if (quarti_di_rect(i).user_data == lato)
			return atlas.image_get(quarti_di_rect(i).atlas_key, out);
	}

	Allocator *allocator = gos::getScrapAllocator();
	image::BufferA alpha_buffer;

	alpha_buffer.alloc(allocator, lato, lato);
	alpha_buffer.clear (0);
	alpha_buffer.rectSoloQuadranteTopLeft (0, 0, lato, spessore_bordo, 255);
	const u32 key = atlas.image_add(alpha_buffer);
	alpha_buffer.free(allocator);
	
	quarti_di_rect[N].atlas_key = key;
	quarti_di_rect[N].user_data = lato;
	return key;
}

//********************************************
bool Glob::atlas_get_image_line_ori (u8 spessore_bordo, gos::Rect2*out)
{
	const u32 N = line_ori.get_num();
	for (u32 i=0; i<N;i++)
	{
		if (line_ori(i).user_data == spessore_bordo)
			return atlas.image_get(line_ori(i).atlas_key, out);
	}

	Allocator *allocator = gos::getScrapAllocator();
	image::BufferA alpha_buffer;

	alpha_buffer.alloc(allocator, 126, spessore_bordo);
	alpha_buffer.clear (255);
	const u32 key = atlas.image_add(alpha_buffer);
	alpha_buffer.free(allocator);
	
	line_ori[N].atlas_key = key;
	line_ori[N].user_data = spessore_bordo;
	return key;
}


//***********************************************************
FontFamily* Glob::font_family_get_by_name (const char *family_name)
{
	const u32 N = font_family.get_num();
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
	return ff;
}

//***********************************************************
gui::Font* Glob::font_get_by_name (const char *font_name)
{
	const u32 N = font_list.get_num();
	for (u32 i=0; i<N; i++)
	{
		if (string::utf8::areEqual(font_name, font_list(i).name, true))
			return &font_list[i];
	}

	return NULL;
}

//***********************************************************
gui::Font* Glob::font_create (const char *font_name, const char *family_name, u8 font_size, bool bAdd_default_ASCII)
{
	gui::Font *font = font_get_by_name(font_name);
	if (NULL != font)
		return font;

	FontFamily *ff = font_family_get_by_name(family_name);
	if (NULL == ff)
	{
		logger::err ("gui::font_create() => font family %s does not exists\n", family_name);
		return NULL;
	}

	const u32 N = font_list.get_num();
	font = &font_list[N];

	font->family = ff;
	sprintf_s (font->name, sizeof(font->name), "%s", font_name);
	font->font_size = font_size;
	font->fonts[Font::REGULAR] = ff->get_font(false, false);
	font->fonts[Font::BOLD] = ff->get_font(true, false);
	font->fonts[Font::ITALIC] = ff->get_font(false, true);
	font->fonts[Font::BOLD_ITALIC] = ff->get_font(true, true);

	if (bAdd_default_ASCII)
	{
		for (u8 i=33; i<127; i++)
		{
			gui::CharInfo ci;
			UTF8Char c(i);
			character_get (c, font->fonts[Font::REGULAR], font_size, &ci);
		}
		
		for (u8 iFont=1; iFont<4; iFont++)
		{
			if (font->fonts[iFont] == font->fonts[0])
				continue;

			for (u8 i=33; i<127; i++)
			{
				gui::CharInfo ci;
				UTF8Char c(i);
				character_get (c, font->fonts[iFont], font_size, &ci);
			}				
		}
	}

	return font;
}

//***********************************************************
void Glob::character_get (UTF8Char c, FontData *font, u32 font_size, gui::CharInfo *out)
{
	assert (NULL != out);
	atlas.character_get_or_alloc (c, font, font_size, out);
}

//***********************************************************
#ifdef _DEBUG
void Glob::debug__save_atlas_to_TGA(const char *filename)
{
	atlas.save_to_TGA(filename);
}
#endif

//***********************************************************
void Glob::text_render__single_line (FontData *fd, u8 font_size, const char *strIN, RCharList *out, gos::BBox2 *out_bbox)
{
	assert (NULL != out_bbox);
	out_bbox->set(0,0,0,0);

	
	const u8 SIZE_OF_A_SPACE = fd->get_size_of_a_space(font_size);
	i16 pen_x = 0;
	i16 pen_y = 0;	//baseline
	

	UTF8Char cur_char;
	string::utf8::Iter iter;
	iter.setup(strIN);

	u32 prev_glyph_index = u32MAX;
	while (!(cur_char = iter.getCurChar()).isEOF())
	{
		iter.advanceOneChar();
		if (cur_char == ' ')
		{
			pen_x += SIZE_OF_A_SPACE;
			continue;
		}

		CharInfo ci;
		character_get (cur_char, fd, font_size, &ci);

		if (u32MAX == prev_glyph_index)
		{
			//stiamo per renderizzare il primo carattere.
			//Con la seguente linea, mi accerto che rc.x,y del primo char sia == 0
			pen_x = -ci.char_x0;
			pen_y = ci.char_y1;
		}
		else
		{
			pen_x += fd->get_kern_advance(font_size, prev_glyph_index, ci.glyph_index);
		}
		prev_glyph_index = ci.glyph_index;


		RChar rc;
		rc.x = pen_x + ci.char_x0;
		rc.y = pen_y - ci.char_y1;
		rc.tu = ci.atlas_x;
		rc.tv = ci.atlas_y;
		rc.dimx = (u8)ci.atlas_width;
		rc.dimy = (u8)ci.atlas_height;
		out->append(rc);

		pen_x += ci.advance_width;
		if (rc.y < out_bbox->y1) out_bbox->y1 = rc.y;

		const i16 y2 = rc.y + rc.dimy;
		if (y2 > out_bbox->y2)	out_bbox->y2 = y2;
	}
	out_bbox->x2 = pen_x;


	//aggiusto la coordinata y in modo che a y=0 ci sia il pixel piu' alto della riga di testo
	const u32 N = out->get_num();
	for (u32 i=0; i<N; i++)
	{
		out->getElem(i).y -= out_bbox->y1;
	}

	out_bbox->y2 -= out_bbox->y1;
	out_bbox->y1 = 0;
}


//********************************************
void Glob::object_delete (const GUIHandle h)
{
	if (h == hObjThatCapturedTheMouse)
		hObjThatCapturedTheMouse.setInvalid();

	gui::Object *o = object_get_from_handle(h);
	if (o)
	{
		GOSDELETE_AND_NULL(allocator, o);
		
		GUIHandle h1 = h;
		handleList.release(h1);
	}
}

//********************************************
gui::Object* Glob::object_get_from_handle(const GUIHandle h)
{
	if (h.isInvalid()) 
		return NULL; 
	gui::Object **ret;
	if (handleList.fromHandleToPointer (h, &ret))
		return *ret;
	return NULL; 
}

//********************************************
bool Glob::object_bind (gui::Object *o)
{
	assert (o); 
	assert (o->handle.isInvalid());

	gui::Object **pObject = NULL;
	pObject = handleList.reserve(&o->handle);
	if (NULL == pObject)
	{
		DBGBREAK;
		return false;
	}

	(*pObject) = o;
	return true;
}

//**********************************************************************
gui::Object* Glob::object_unbind (const GUIHandle h) 
{
	gui::Object **pObject = NULL;
	if (handleList.fromHandleToPointer (h, &pObject))
	{
		Object *ret = *pObject;
		assert (ret);

		GUIHandle h1 = h;
		handleList.release (h1);
		return ret;
	}
	return NULL;
}

//********************************************
bool Glob::mouse_capture (GUIHandle h)
{
	if (hObjThatCapturedTheMouse.isInvalid())
	{
		hObjThatCapturedTheMouse = h;
		return true;
	}

	DBGBREAK;
	return false;
}

//********************************************
void Glob::mouse_release_capture (GUIHandle h)
{
	if (h == hObjThatCapturedTheMouse)
	{
		hObjThatCapturedTheMouse.setInvalid();
		return;
	}
	DBGBREAK;
}

//********************************************
void Glob::schedule_resolve (GUIHandle h)
{
#ifdef _DEBUG
	Object *debugO = object_get_from_handle(h);
	assert (debugO);
	assert (debugO->isContainer());
	assert (!debug__checkIsInToBeResolvedList(h));
#endif
	childThatNeedAResolve.append (h);
}

//********************************************
#ifdef _DEBUG
bool Glob::debug__checkIsInToBeResolvedList (GUIHandle h)
{
	u32 n = childThatNeedAResolve.get_num();
	for (u32 i=0; i<n; i++)
	{
		if (childThatNeedAResolve(i) == h)
			return true;
	}
	return false;
}
#endif

//****************************************************
void Glob::priv_handle_resolve ()
{
	//se necessario faccio resize del desktop
	const i16 dx = (i16)eng->gpu->swapChain_getWidth();
	const i16 dy = (i16)eng->gpu->swapChain_getHeight();
	gos::Rect2 r = desktop->getRectLocalCoord();
	if (dx != r.dimx || dy != r.dimy)
	{
		desktop->resize (dx, dy);
	}

	const u32 n = childThatNeedAResolve.get_num();
	if (n == 0)
		return;

	childThatNeedAResolve2.copyFrom (childThatNeedAResolve);
	childThatNeedAResolve.reset();

	for (u32 i=0; i<n; i++)
	{
		gui::Object *o = object_get_from_handle (childThatNeedAResolve2(i));
		if (o)
		{
			assert(o->isContainer());
			dynamic_cast<gui::Container*>(o)->internal_resolve_child_rect();
		}
	}
}

//***************************************************
void Glob::handle_input ()
{
	//resolve delle coordinate dei container che necessitano
	priv_handle_resolve();

	//processo input
	if (input_is_enabled())
	{
		if (hObjThatCapturedTheMouse.isValid())
		{
			Object *o = object_get_from_handle(hObjThatCapturedTheMouse);
			if (o)
				o->virt_handle_captured_mouse(eng);
		}
		else
			desktop->internal_handle_input (eng, 0, 0);
	}
}

//***********************************************************
void Glob::on__render(gui::Renderer *renderer)
{
	if (atlas_last_time_updated != atlas.get_last_time_updated())
	{
		if (eng->texture2D_update_mipmap (handle_texture_atlas, atlas.get_alpha_buffer()->_bufferA, 0))
			atlas_last_time_updated = atlas.get_last_time_updated();

#ifdef _DEBUG
		debug__save_atlas_to_TGA("@w/gui_atlas.tga");
#endif
	}


	renderer->begin(handle_texture_atlas);
	desktop->internal_handle_render (gos::getTimeSinceStart_msec(), 0, 0, renderer, this, 255);
	//renderer->add_quad(50, 50, 11, 13, 0, 0, 11, 13, ColorU32(0xFF00FF00));
	//renderer->add_quad(0, 0, 1024, 1024, 0, 0, 11, 13, ColorU32(0xFF00FF00));

	renderer->end();
}

