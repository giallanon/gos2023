#include "gosGUIObject.h"
#include "gosGUI.h"

using namespace gos;
using namespace gos::gui;



//************************************
Container::Container(GUIHandle hOwnerIN, const Pos2D &posX, const Pos2D &posY, const Dim2D &dimX, const Dim2D &dimY, u32 preallocNumChild, const char *nomeIN) :
	Object (hOwnerIN, posX, posY, dimX, dimY, nomeIN)
{
	childList.setup (gui::get_allocator(), preallocNumChild);
	activeChildList.setup (gui::get_allocator(), preallocNumChild);
	toBeRenderedChild.setup (gui::get_allocator(), preallocNumChild);

	flag.set (FLAG__IS_CONTAINER);
}

//************************************
Container::~Container()
{
	flag.set (FLAG__IS_IN_DESTRUCTOR);

	const u32 n = childList.getNElem();
	for (u32 i=0; i<n; i++)
		gui::object_delete (childList[i]);
}

//************************************
bool Container::priv_add_object (Object *o)
{
	//verfico che nome sia univoco
	u32 n = childList.getNElem();
	for (u32 i=0; i<n; i++)
	{
		Object *o2 = gui::object_get_from_handle (childList(i));
		assert (o2);
		if (string::utf8::areEqual(o->getName(), o2->getName(), false))
		{
			DBGBREAK;
			return false;
		}
	}

	//assegno un handle al nuovo obj
	if (!gui::object_bind (o))
		return false;
	
	//lo aggiungo alla lista dei miei figli
	o->hOwner = this->handle;
	childList.append (o->handle);

	if (o->isVisible())
	{
		toBeRenderedChild.append (o->handle);
		if (o->isEnabled())
			activeChildList.insertAt (0, o->handle);
	}

	return true;
}

//*******************************************
void Container::move (const Pos2D &posX, const Pos2D &posY)
{
	Object::move (posX, posY);

	//se sono il desktop, devo avere coordinate assolute
	if (hOwner.isInvalid())
	{
		assert (pos[0].getMode() == Pos2D::eMode::absolute && pos[1].getMode() == Pos2D::eMode::absolute && dim[0].getMode() == Dim2D::eMode::absolute && dim[1].getMode() == Dim2D::eMode::absolute);
		resolvedRectLocalCoord.set (pos[0].resolve(0), pos[1].resolve(0), dim[0].resolve(0,0), dim[1].resolve(0,0));
	}
}

//*******************************************
void Container::moveX (const Pos2D &posIN)
{
	Object::moveX (posIN);

	//se sono il desktop, devo avere coordinate assolute
	if (hOwner.isInvalid())
	{
		assert (pos[0].getMode() == Pos2D::eMode::absolute && pos[1].getMode() == Pos2D::eMode::absolute && dim[0].getMode() == Dim2D::eMode::absolute && dim[1].getMode() == Dim2D::eMode::absolute);
		resolvedRectLocalCoord.set (pos[0].resolve(0), pos[1].resolve(0), dim[0].resolve(0,0), dim[1].resolve(0,0));
	}
}

//*******************************************
void Container::moveY (const Pos2D &posIN)
{
	Object::moveY (posIN);

	//se sono il desktop, devo avere coordinate assolute
	if (hOwner.isInvalid())
	{
		assert (pos[0].getMode() == Pos2D::eMode::absolute && pos[1].getMode() == Pos2D::eMode::absolute && dim[0].getMode() == Dim2D::eMode::absolute && dim[1].getMode() == Dim2D::eMode::absolute);
		resolvedRectLocalCoord.set (pos[0].resolve(0), pos[1].resolve(0), dim[0].resolve(0, 0), dim[1].resolve(0, 0));
	}
}

//*******************************************
void Container::resize (const Dim2D &dx, const Dim2D &dy)
{
	priv_schedule_resolve_child_rect();
	Object::resize (dx, dy);

	//se sono il desktop, devo avere coordinate assolute
	if (hOwner.isInvalid())
	{
		assert (pos[0].getMode() == Pos2D::eMode::absolute && pos[1].getMode() == Pos2D::eMode::absolute && dim[0].getMode() == Dim2D::eMode::absolute && dim[1].getMode() == Dim2D::eMode::absolute);
		resolvedRectLocalCoord.set (pos[0].resolve(0), pos[1].resolve(0), dim[0].resolve(0,0), dim[1].resolve(0,0));
	}
}

//*******************************************
void Container::resizeX (const Dim2D &d)
{
	priv_schedule_resolve_child_rect();
	Object::resizeX (d);

	//se sono il desktop, devo avere coordinate assolute
	if (hOwner.isInvalid())
	{
		assert (pos[0].getMode() == Pos2D::eMode::absolute && pos[1].getMode() == Pos2D::eMode::absolute && dim[0].getMode() == Dim2D::eMode::absolute && dim[1].getMode() == Dim2D::eMode::absolute);
		resolvedRectLocalCoord.set (pos[0].resolve(0), pos[1].resolve(0), dim[0].resolve(0,0), dim[1].resolve(0,0));
	}
}

//*******************************************
void Container::resizeY (const Dim2D &d)
{
	priv_schedule_resolve_child_rect();
	Object::resizeY (d);

	//se sono il desktop, devo avere coordinate assolute
	if (hOwner.isInvalid())
	{
		assert (pos[0].getMode() == Pos2D::eMode::absolute && pos[1].getMode() == Pos2D::eMode::absolute && dim[0].getMode() == Dim2D::eMode::absolute && dim[1].getMode() == Dim2D::eMode::absolute);
		resolvedRectLocalCoord.set (pos[0].resolve(0), pos[1].resolve(0), dim[0].resolve(0,0), dim[1].resolve(0,0));
	}
}


//************************************
Object* Container::prot_child_from_handle (const GUIHandle hChild, bool includeObjWithDisabledInput, u32 *out_index) const
{
	const u32 n=childList.getNElem();
	for (u32 i=0; i<n; i++)
	{
		if (childList(i) == hChild)
		{
			Object *o = gui::object_get_from_handle(hChild);
			if (o)
			{
				if (!includeObjWithDisabledInput && o->flag.isBitSet(FLAG__DISABLE_USER_INPUT))
					continue;

				if (out_index)
					*out_index = i;
			}
			else
			{
				if (out_index)
					*out_index = u32MAX;
			}
			return o;
		}
	}
	return NULL;
}

//************************************
Object* Container::prot_active_child_from_handle (const GUIHandle hChild, bool includeObjWithDisabledInput, u32 *out_index) const
{
	const u32 n=activeChildList.getNElem();
	for (u32 i=0; i<n; i++)
	{
		if (activeChildList(i) == hChild)
		{
			Object *o = gui::object_get_from_handle(hChild);
			if (o)
			{
				if (!includeObjWithDisabledInput && o->flag.isBitSet (FLAG__DISABLE_USER_INPUT))
					continue;

				if (out_index)
					*out_index = i;
			}
			else
			{
				if (out_index)
					*out_index = u32MAX;
			}
			return o;
		}
	}
	return NULL;
}

//************************************
Object* Container::prot_active_child_from_localXY (i16 xLC, i16 yLC, bool includeObjWithDisabledInput) const
{
	const u32 n=activeChildList.getNElem();
	for (u32 i=0; i<n; i++)
	{
		Object *o = object_get_from_handle(activeChildList(i));
		if (NULL == o)
			continue;
		
		if (o->resolvedRectLocalCoord.isPointInside (xLC, yLC))
		{
			if (!includeObjWithDisabledInput && o->isInputDisabled())
				continue;
			return o;
		}
	}
	return NULL;
}
//**************************************************
Object* Container::child_get_by_name (const char *name) const
{
	const u32 n = childList.getNElem();
	for (u32 i = 0; i < n; i++)
	{
		Object *o = gui::object_get_from_handle(childList(i));
		if (NULL != o)
		{
			if (string::utf8::areEqual(name, o->getName(), false))
				return o;
		}
	}

	return NULL;
}

//************************************
void Container::child_enable (const GUIHandle hChild, bool b)
{
	Object *o = prot_child_from_handle (hChild, true);
	if (NULL == o)
		return;

	if (b)
	{
		assert (!o->isEnabled());
		o->flag.set(FLAG__IS_ENABLED);

		//se e' anche visibile, lo devo addare alla lista dei child attivi
		if (o->isVisible())
		{
			if (u32MAX == activeChildList.simpleSearch (hChild))
				activeChildList.append (hChild);
		}
	}
	else
	{
		assert (o->isEnabled());

		//lo disabilito
		o->flag.clear(FLAG__IS_ENABLED);
		activeChildList.findAndRemove (hChild);
	}	
}

//************************************
void Container::child_show (const GUIHandle hChild, bool b)
{
	Object *o = prot_child_from_handle (hChild, true);
	if (NULL == o)
		return;

	//{ priv_schedule_resolve_child_rect(); } ();
	if (b)
	{
		assert (!o->isVisible());
		o->flag.set(FLAG__IS_VISIBLE);

		//se e' anche enabled, lo devo aggiungere alla lista dei child attivi
		if (o->isEnabled())
		{
			if (u32MAX == activeChildList.simpleSearch (hChild))
				activeChildList.append (hChild);
		}

		//in ogni caso lo devo aggiungere alla lista dei renderizzabili
		if (u32MAX == toBeRenderedChild.simpleSearch (hChild))
			toBeRenderedChild.insertAt(0, hChild);
	}
	else 
	{
		if (o->isVisible())
		{
			o->flag.clear(FLAG__IS_VISIBLE);
			activeChildList.findAndRemove (hChild);
			toBeRenderedChild.findAndRemove (hChild);
		}
	}
}

/**************************************************
 * io ho bisogno di un recalc dei rect dei miei figli per cui
 * segnalo a gui questo fatto
 */
void Container::priv_schedule_resolve_child_rect ()
{
	if (flag.isBitSet(FLAG__CHILDREN_NEED_RESOLVE))
	{
#ifdef _DEBUG
		assert(gui::debug__checkIsInToBeResolvedList(handle));
#endif
		return;
	}

	flag.set (FLAG__CHILDREN_NEED_RESOLVE);
	gui::internal_schedule_resolve(handle);
}

//************************************
void Container::internal_resolve_child_rect()
{
#ifdef _DEBUG
	printf ("[%s] resolve child\n", name);
#endif
	flag.clear(FLAG__CHILDREN_NEED_RESOLVE);

	//ciclo i figli visibili e considero solo quelli con pos assolute
	i16	minX = 0;
	i16	minY = 0;
	i16	maxX = 0;
	i16	maxY = 0;

	const u32 n = toBeRenderedChild.getNElem();
	for (u32 i=0; i<n; i++)
	{
		Object *o = gui::object_get_from_handle(toBeRenderedChild(i));
		if (NULL == o)
			continue;
			
		i16 x1 = 0;
		if (o->pos[0].getMode() == Pos2D::eMode::absolute)
		{
			x1 = o->pos[0].resolve (0);
			if (x1 < minX) minX = x1;
			if (x1 > maxX) maxX = x1;
		}
		
		if (o->dim[0].getMode() == Dim2D::eMode::absolute)
		{
			const i16 x2 = x1 + o->dim[0].resolve (0,0) -1;
			if (x2 < minX) minX = x2;
			if (x2 > maxX) maxX = x2;
		}

		i16 y1 = 0;
		if (o->pos[1].getMode() == Pos2D::eMode::absolute)
		{
			y1 = o->pos[1].resolve (0);
			if (y1 < minY) minY = y1;
			if (y1 > maxY) maxY = y1;
		}
		
		if (o->dim[1].getMode() == Dim2D::eMode::absolute)
		{
			const i16 y2 = y1 + o->dim[1].resolve (0,0) -1;
			if (y2 < minY) minY = y2;
			if (y2 > maxY) maxY = y2;
		}
	}

	i16 clientAreaDimX = maxX - minX +1;
	i16 clientAreaDimY = maxY - minY +1;

	//rifaccio il giro considerando tutto
	for (u32 i=0; i<n; i++)
	{
		Object *o = gui::object_get_from_handle(toBeRenderedChild(i));
		if (NULL == o)
			continue;

		const i16 x1 = o->pos[0].resolve (clientAreaDimX);
		if (x1 < minX) minX = x1;
		if (x1 > maxX) maxX = x1;

		const i16 x2 = x1 + o->dim[0].resolve (x1,clientAreaDimX) -1;
		if (x2 < minX) minX = x2;
		if (x2 > maxX) maxX = x2;

		const i16 y1 = o->pos[1].resolve (clientAreaDimY);
		if (y1 < minY) minY = y1;
		if (y1 > maxY) maxY = y1;

		const i16 y2 = y1 + o->dim[1].resolve (y1,clientAreaDimY) -1;
		if (y2 < minY) minY = y2;
		if (y2 > maxY) maxY = y2;

		gos::Rect2 newR(x1, y1, x2-x1+1, y2-y1+1);
		if (newR.dimx != o->resolvedRectLocalCoord.dimx || newR.dimy != o->resolvedRectLocalCoord.dimy)
		{
			o->resolvedRectLocalCoord = newR;
			if (o->isContainer())
				static_cast<Container*>(o)->priv_schedule_resolve_child_rect();
		}
		else
		{
			o->resolvedRectLocalCoord = newR;
		}

#ifdef _DEBUG
	printf ("  child [%s] resolved: %d %d %d %d\n", o->name, o->resolvedRectLocalCoord.x, o->resolvedRectLocalCoord.y, o->resolvedRectLocalCoord.dimx, o->resolvedRectLocalCoord.dimx);
#endif
	}
}

//************************************
void Container::internal_handle_input (i16 parentXWC, i16 parentYWC)
{
	/*const i16 xWC = this->resolvedRectLocalCoord.x + parentXWC;
	const i16 yWC = this->resolvedRectLocalCoord.y + parentYWC;
	
	i16 xChildLC = ctrl.getMouseX() - xWC;
	i16 yChildLC = ctrl.getMouseY() - yWC;
	while (1)
	{
		bool bDoConsumeEvent = true;
		const gui::eInputEvent ev = ctrl.getEvent();
		switch (ev)
		{
		case gui::eInputEvent::none:
			return;

		case gui::eInputEvent::LMB_CLICK:
			if (hChildColMouse.isValid())
			{
				//ho cliccato su un mio figlio
				Object *o = gui::getObjectFromHandle(hChildColMouse);
				if (NULL != o)
				{
					if (o->isContainer())
					{
						(dynamic_cast<Container*>(o))->handleInput (ctrl, xWC, yWC);
						bDoConsumeEvent = false;
					}
					else
						o->setFocus();
				}
			}
			else
			{
				//ho cliccato su me stesso
				setFocus();
			}
			break;

		case gui::eInputEvent::LMB_PRESSED:
			if (hChildColMouse.isValid())
			{
				Object *o = gui::getObjectFromHandle(hChildColMouse);
				if (NULL != o)
				{
					if (o->isContainer())
					{
						(dynamic_cast<Container*>(o))->handleInput (ctrl, xWC, yWC);
						bDoConsumeEvent = false;
					}
					else
					{
						prot_flagUnset (FLAG__IS_PRESSED, true);
						o->prot_flagSet (FLAG__IS_PRESSED, true);
						o->virt_onLMBPressed(ctrl.getMouseX(), ctrl.getMouseY());
					}
				}
			}
			else
			{
				prot_flagSet (FLAG__IS_PRESSED, true);
				virt_onLMBPressed(ctrl.getMouseX(), ctrl.getMouseY());
			}
			break;

		case gui::eInputEvent::LMB_RELEASED:
			if (hChildColMouse.isValid())
			{
				Object *o = gui::getObjectFromHandle(hChildColMouse);
				if (NULL != o)
				{
					if (o->isContainer())
					{
						(dynamic_cast<Container*>(o))->handleInput (ctrl, xWC, yWC);
						bDoConsumeEvent = false;
					}
					else
					{
						prot_flagUnset (FLAG__IS_PRESSED, true);
						o->prot_flagUnset (FLAG__IS_PRESSED, true);
						o->virt_onLMBReleased(ctrl.getMouseX(), ctrl.getMouseY());
					}
				}
			}
			else
			{
				prot_flagUnset (FLAG__IS_PRESSED, true);
				virt_onLMBReleased(ctrl.getMouseX(), ctrl.getMouseY());
			}
			break;

		case gui::eInputEvent::MOUSE_MOVE:
			{
				Object *oColMouse = prot_active_child_from_localXY (xChildLC, yChildLC, false);

				//vediamo se il child che aveva il mouse l'ha perso
				Object *o = object_get_from_handle(hChildColMouse);
				if (NULL != o)
				{
					if (oColMouse == o)
					{
						//il mouse e' ancora sul child che aveva il mouse al giro prima.
						//Se il child in questione e' un container, gli passo il controllo
						if (o->isContainer())
						{
							(dynamic_cast<Container*>(o))->handleInput (xWC, yWC);
							bDoConsumeEvent = false;
						}
					}
					else
					{
						//il child che aveva il mouse l'ha perso
						hChildColMouse.setInvalid();
						if (o->isContainer())
							(dynamic_cast<Container*>(o))->prot_handleMouseLeave (ctrl, xWC, yWC);
						else
						{
							o->flag.clear (FLAG__HAS_MOUSEOVER);
							o->flag.clear (FLAG__IS_PRESSED);
							o->virt_onMouseLeave();
						}
					}
				}

				//vediamo se qualche altro child ha guadagnato il mouse
				if (hChildColMouse.isInvalid())
				{
					if (NULL == oColMouse)
					{
						//il mouse si e' mosso su di me
					}
					else
					{
						hChildColMouse = oColMouse->handle;
						if (oColMouse->isContainer())
						{
							(dynamic_cast<Container*>(oColMouse))->prot_handleMouseEnter (ctrl, xWC, yWC);
							bDoConsumeEvent = false;
						}
						else
						{
							oColMouse->flag.set (FLAG__HAS_MOUSEOVER);
							oColMouse->virt_onMouseEnter();
						}
					}
				}
			}
			break;
		}

		if (bDoConsumeEvent)
			ctrl.consumeEvent();

	}
			*/
}

//************************************
void Container::internal_handle_render (u64 timenow_msec, i16 screenX, i16 screenY, gui::Renderer *renderer, gui::Glob *glob, u8 owner_alfa255)
{
	//disegno me stesso
	gos::Rect2 rScreenCoord = getRectLocalCoord();
	rScreenCoord.x += screenX;
	rScreenCoord.y += screenY;

	virt_onRender (timenow_msec, screenX, screenY, renderer, glob, owner_alfa255);

	//calcolo l'alfa channell
	const u8 my_alfa255 = ColorU32::multiplyAlpha (owner_alfa255, 255);

	//disegno i miei figli
	gos::Rect2 rContentAreaSC = resolvedRectLocalCoord;
	rContentAreaSC.x += screenX;
	rContentAreaSC.y += screenY;
	{
		const i16 childScreenX = rContentAreaSC.x;
		const i16 childScreenY = rContentAreaSC.y;

		const u32 n = toBeRenderedChild.getNElem();
		for (u32 i=0; i<n; i++)
		{
			Object *o = gui::object_get_from_handle (toBeRenderedChild(i));
			if (NULL == o)
				continue;

			//se e' completamente invisibile, non renderizzo
			gos::Rect2 childRectScreenCoord = o->getRectLocalCoord();
			childRectScreenCoord.x += childScreenX;
			childRectScreenCoord.y += childScreenY;
			
			gos::Rect2 clipped_rect = childRectScreenCoord;
			if (eClipResult::outside == clipped_rect.clipMeAgainstThis(rContentAreaSC))
				continue;

			if (o->isContainer())
				static_cast<Container*>(o)->internal_handle_render (timenow_msec, childScreenX, childScreenY, renderer, glob, my_alfa255);
			else
			{
				o->virt_onRender (timenow_msec, childScreenX, childScreenY, renderer, glob, my_alfa255);
			}				
		}
	}	
}