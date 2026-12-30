#include "gosGUI.h"
#include "gosGUIGlob.h"
#include "gosGUIDiv.h"
#include "gosGUIRenderer.h"

using namespace gos;
using namespace gos::gui;

//*******************************************
Div::Div (GUIHandle hOwner, const Pos2D &posX, const Pos2D &posY, const Dim2D &dimX, const Dim2D &dimY, const char *nomeIN) :
	Object (hOwner, posX, posY, dimX, dimY, nomeIN)
{
	font = gui::font_get_default();
	textRectLastX = -1;
	textRectLastY = -1;
	text.set_allocator (gui::get_allocator());
	rcList.setup (gui::get_allocator(), 64);

	style.set_default();
	text_color.set(0xFFFFFFFF);
}

//*******************************************
void Div::set_text (const char *textIN)
{
	text.set_from (textIN);
	rcList.reset();
}

//*******************************************
void Div::virt_onRender (u64 timenow_msec, i16 screenX, i16 screenY, gui::Renderer *renderer, gui::Glob *glob, u8 owner_alfa255)
{
	renderer->set_default_texture();

	gos::Rect2 rSC = getRectLocalCoord();
	rSC.x += screenX;
	rSC.y += screenY;
	
	//render bg
	Object::prot_render_quad(rSC, style, renderer, glob, owner_alfa255);


	//text preparing
	if (text.lengthInByte())
	{
		if (rcList.get_num() == 0 || textRectLastX!=rSC.x || textRectLastY!=rSC.y)
		{
			textRectLastX = rSC.x;
			textRectLastY = rSC.y;
			// const bool bACapoAutomatico = true;
			// const bool bClip = true;

			gos::BBox2 bbox;
			rcList.reset();
			glob->text_render__single_line (font->get_regular(), font->font_size, text.getBuffer(), &rcList, &bbox);

			
			const u32 N = rcList.get_num();
			for (u32 i=0; i<N; i++)
			{
				rcList[i].x += rSC.x;
				rcList[i].y += rSC.y;
			}

		}

		//text rendering
		ColorU32 col = text_color;
		col.multiplyAlpha(owner_alfa255);
		const u32 n = rcList.get_num();
		for (u32 i = 0; i < n; i++)
		{
			renderer->add_char (rcList.getElem(i), col);
		}
	}
}

//*******************************************
void Div::virt_onLMBPressed(Engine *eng, i16 xWC, i16 yWC)
{
	if (gui::mouse_capture(handle))
	{
		set_focus();
		eng->mouse_set_mode(input::eMouseMode::relative);
	}
}

//*******************************************
void Div::virt_handle_captured_mouse (Engine *eng)
{
	Engine::InputEvent ev;
	while (eng->inputEvent_getNext(&ev))
	{
		switch (ev.actionID)
		{
		default:
			break;

		case COMPILE_TIME_STR_CRC32("mouse_move_x_REL"):
			//printf ("X-REL = %d\n", ev.value);
			moveX(resolvedRectLocalCoord.x + ev.value);
			break;

		case COMPILE_TIME_STR_CRC32("mouse_move_y_REL"):
			//printf ("Y-REL = %d\n", ev.value);
			moveY(resolvedRectLocalCoord.y + ev.value);
			break;

		case COMPILE_TIME_STR_CRC32("mouse_left_released"):
			gui::mouse_release_capture(handle);
			eng->mouse_set_mode(input::eMouseMode::absolute);
			return;
		}
	}
}
