#include "gosGUI.h"
#include "gosGUIObject.h"

using namespace gos;
using namespace gos::gui;

//***************************************************************
Desktop::Desktop (const char *nome, u32 preallocNumChild) :
	Container (GUIHandle::INVALID(), 0, 0, 100, 100, preallocNumChild, nome)
{
	flag.set (FLAG__IS_VISIBLE);
	flag.set (FLAG__IS_ENABLED);
}

