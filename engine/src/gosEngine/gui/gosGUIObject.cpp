#include "gosGUI.h"
#include "gosGUIObject.h"
#include "gosGUIGlob.h"

using namespace gos;
using namespace gos::gui;

#include "gosGUI.h"
#include "gosGUIObject.h"

using namespace gos;
using namespace gos::gui;

u32	Object::nextID = 0;

//*******************************************
Object::Object (GUIHandle hOwnerIN, const Pos2D &posX, const Pos2D &posY, const Dim2D &dimX, const Dim2D &dimY, const char *nomeIN)
{
	if (NULL == nomeIN || nomeIN[0]==0x00)
		sprintf_s (name, sizeof(name), "obj%d", nextID++);
	else
		strcpy_s (name, sizeof(name), nomeIN);

	flag.zero();

	hOwner = hOwnerIN;
	handle.set_invalid();

	pos[0] = posX;
	pos[1] = posY;
	dim[0] = dimX;
	dim[1] = dimY;
}

//*******************************************
Container* Object::prot_get_owner() const
{
	if (hOwner.is_invalid())
		return NULL;
	return static_cast<Container*> (gui::object_get_from_handle(hOwner));
}

//*******************************************
void Object::enable (bool b)
{
	Container *owner = prot_get_owner();
	if (NULL != owner)
	{
		if ((isEnabled() && !b) || (!isEnabled() && b))
		{
			owner->child_enable (handle, b);
			return;
		}
	}
	DBGBREAK;
}

//*******************************************
void Object::show (bool b)
{
	Container *owner = prot_get_owner();
	if (NULL != owner)
	{
		if ((isVisible() && !b) || (!isVisible() && b))
		{
			owner->child_show (handle, b);
			return;
		}
	}
	DBGBREAK;
}

//*******************************************
void Object::set_focus()
{ 
	if (!hasFocus())
	{
		Container *owner = prot_get_owner();
		if (owner)
			owner->child_set_focus (handle);
		flag.set(FLAG__HAS_FOCUS);
		this->virt_onAcquireFocus();
	}
}

//*******************************************
void Object::move (const Pos2D &posX, const Pos2D &posY)
{
	pos[0] = posX;
	pos[1] = posY;
	Container *owner = prot_get_owner();
	if (owner) 
		owner->child_moved(handle);
}

//*******************************************
void Object::moveX (const Pos2D &posIN)
{
	pos[0] = posIN;
	Container *owner = prot_get_owner();
	if (owner) 
		owner->child_moved(handle);
}

//*******************************************
void Object::moveY (const Pos2D &posIN)
{
	pos[1] = posIN;
	Container *owner = prot_get_owner();
	if (owner) 
		owner->child_moved(handle);
}

//*******************************************
void Object::resize (const Dim2D &dx, const Dim2D &dy)
{
	dim[0] = dx;
	dim[1] = dy;
	Container *owner = prot_get_owner();
	if (owner) 
		owner->child_resized(handle);
}

//*******************************************
void Object::resizeX (const Dim2D &d)
{
	dim[0] = d;
	Container *owner = prot_get_owner();
	if (owner) 
		owner->child_resized(handle);
}

//*******************************************
void Object::resizeY (const Dim2D &d)
{
	dim[1] = d;
	Container *owner = prot_get_owner();
	if (owner) 
		owner->child_resized(handle);
}

//*******************************************
void Object::prot_render_quad (const gos::Rect2 &rect, const QuadStyle &style, gui::Renderer *renderer, gui::Glob *glob, u8 owner_alfa255)
{
	renderer->set_default_texture();

	ColorU32 bg_color = style.bg_color;
	bg_color.multiplyAlpha(owner_alfa255);

	Rect2 tex_rect_bianca;
	glob->atlas_get_image_bianca(&tex_rect_bianca);


	const i16 x1 = rect.x;
	const i16 x2 = x1 + style.corner_radius;
	const i16 x4 = rect.x + rect.dimx -1;
	const i16 x3 = x4 - style.corner_radius +1;

	const i16 y1 = rect.y;
	const i16 y2 = y1 + style.corner_radius;
	const i16 y4 = rect.y + rect.dimy -1;
	const i16 y3 = y4 - style.corner_radius+1;
	if (style.any_rounded_corner() && style.corner_radius > 1)
	{
		//c'e' almeno un bordo arrotondato.
		//Passo alla modalita 3x3 quad
		Rect2 r;
		glob->atlas_get_image_quarto_di_cerchio_pieno (style.corner_radius, &r);
		const i16 tu0 = r.x;
		const i16 tv0 = r.y;
		const i16 tu1 = tu0 + r.dimx -1;
		const i16 tv1 = tv0 + r.dimy -1;
		
		//top left
		r.set(x1, y1, style.corner_radius, style.corner_radius);
		if (style.rounded_corner__is_top_left())
			renderer->add_quad(r, tu0, tv0, tu1, tv1, bg_color);
		else
			renderer->add_quad(r, tex_rect_bianca, bg_color);

		//top middle
		r.set(x2, y1, x3-x2, style.corner_radius);
		renderer->add_quad(r, tex_rect_bianca, bg_color);

		//top right
		r.set(x3, y1, style.corner_radius, style.corner_radius);
		if (style.rounded_corner__is_top_right())
			renderer->add_quad(r, tu1, tv0, tu0, tv1, bg_color);
		else
			renderer->add_quad(r, tex_rect_bianca, bg_color);

		//middle
		r.set(x1, y2, rect.dimx, y3 - y2);
		renderer->add_quad(r, tex_rect_bianca, bg_color);

		//bottom left
		r.set(x1, y3, style.corner_radius, style.corner_radius);
		if (style.rounded_corner__is_bottom_left())
			renderer->add_quad(r, tu0, tv1, tu1, tv0, bg_color);
		else
			renderer->add_quad(r, tex_rect_bianca, bg_color);

		//bottom middle
		r.set(x2, y3, x3-x2, style.corner_radius);
		renderer->add_quad(r, tex_rect_bianca, bg_color);

		//bottom right
		r.set(x3, y3, style.corner_radius, style.corner_radius);
		if (style.rounded_corner__is_bottom_right())
			renderer->add_quad(r, tu1, tv1, tu0, tv0, bg_color);
		else
			renderer->add_quad(r, tex_rect_bianca, bg_color);		
	}
	else
	{
		//e' un rect puro, niente bordi arrotondati.
		//Il BG e' in sostanza un rect
		renderer->add_quad(rect, tex_rect_bianca, bg_color);
	}

	if (0 == style.border_size)
		return;

	ColorU32 border_color = style.border_color;
	border_color.multiplyAlpha(owner_alfa255);		

	//coordinate per i bordi arrotondati
	Rect2 r;
	glob->atlas_get_image_quarto_di_circonferenza (style.corner_radius, style.border_size, &r);
	const i16 rounded_tu0 = r.x;
	const i16 rounded_tv0 = r.y;
	const i16 rounded_tu1 = rounded_tu0 + r.dimx -1;
	const i16 rounded_tv1 = rounded_tv0 + r.dimy -1;

	//coordinate per i bordi rettangolari
	glob->atlas_get_image_quarto_di_rect (style.corner_radius, style.border_size, &r);
	const i16 squared_tu0 = r.x;
	const i16 squared_tv0 = r.y;
	const i16 squared_tu1 = squared_tu0 + r.dimx -1;
	const i16 squared_tv1 = squared_tv0 + r.dimy -1;

	//top left
	r.set(x1, y1, style.corner_radius, style.corner_radius);
	if (style.rounded_corner__is_top_left())
		renderer->add_quad(r, rounded_tu0, rounded_tv0, rounded_tu1, rounded_tv1, border_color);
	else
		renderer->add_quad(r, squared_tu0, squared_tv0, squared_tu1, squared_tv1, border_color);

	//top middle
	r.set(x2, y1, x3-x2+1, style.border_size);
	renderer->add_quad(r, tex_rect_bianca, border_color);

	//top right
	r.set(x3, y1, style.corner_radius, style.corner_radius);
	if (style.rounded_corner__is_top_right())
		renderer->add_quad(r, rounded_tu1, rounded_tv0, rounded_tu0, rounded_tv1, border_color);
	else
		renderer->add_quad(r, squared_tu1, squared_tv0, squared_tu0, squared_tv1, border_color);

	//middle left
	r.set(x1, y2, style.border_size, y3 - y2);
	renderer->add_quad(r, tex_rect_bianca, border_color);

	//middle right
	r.set(x4-style.border_size+1, y2, style.border_size, y3 - y2 +1);
	renderer->add_quad(r, tex_rect_bianca, border_color);

	//bottom left
	r.set(x1, y3, style.corner_radius, style.corner_radius);
	if (style.rounded_corner__is_bottom_left())
		renderer->add_quad(r, rounded_tu0, rounded_tv1, rounded_tu1, rounded_tv0, border_color);
	else
		renderer->add_quad(r, squared_tu0, squared_tv1, squared_tu1, squared_tv0, border_color);

	//bottom middle
	r.set(x2, y4-style.border_size+1, x3-x2+1, style.border_size);
	renderer->add_quad(r, tex_rect_bianca, border_color);

	//bottom right
	r.set(x3, y3, style.corner_radius, style.corner_radius);
	if (style.rounded_corner__is_bottom_right())
		renderer->add_quad(r, rounded_tu1, rounded_tv1, rounded_tu0, rounded_tv0, border_color);
	else
		renderer->add_quad(r, squared_tu1, squared_tv1, squared_tu0, squared_tv0, border_color);
}



// void Object::virt_onAcquireFocus()						{ logger::log("GUI:: [%s].virt_onAcquireFocus\n", name); }
// void Object::virt_onLostFocus()							{ logger::log("GUI:: [%s].virt_onLostFocus\n", name); }
// void Object::virt_onMouseEnter()						{ logger::log("GUI:: [%s].virt_onMouseEnter\n", name); }
// void Object::virt_onMouseLeave()						{ logger::log("GUI:: [%s].virt_onMouseLeave\n", name); }
// void Object::virt_onLMBPressed(Engine *eng, i16 xWC, i16 yWC)		{ logger::log("GUI:: [%s].virt_onLMBPressed\n", name); }
// void Object::virt_onLMBReleased(Engine *eng, i16 xWC, i16 yWC)		{ logger::log("GUI:: [%s].virt_onLMBReleased\n", name); }
// void Object::virt_handle_captured_mouse (Engine *eng)	{ logger::log("GUI:: [%s].virt_handle_captured_mouse\n", name); }