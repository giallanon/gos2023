#include "gosGUI.h"
#include "gosGUIObject.h"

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
	handle.setInvalid();

	pos[0] = posX;
	pos[1] = posY;
	dim[0] = dimX;
	dim[1] = dimY;
}

//*******************************************
Container* Object::prot_get_owner() const
{
	if (hOwner.isInvalid())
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





