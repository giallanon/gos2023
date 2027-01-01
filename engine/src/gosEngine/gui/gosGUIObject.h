#ifndef _gosGUIObject_h_
#define _gosGUIObject_h_
#include "gosGUIEnumAndDefine.h"
#include "../../gos/gosBit.h"

namespace gos
{
	namespace gui
	{
		class Container;
		class Object;
		class Glob;

		/******************************************************
		 * @brief 	gui::Object
		 *
		 *****************************************************/
		class Object
		{
		public:
							Object (GUIHandle hOwner, const Pos2D &posX, const Pos2D &posY, const Dim2D &dimX, const Dim2D &dimY, const char *nome);
			virtual			~Object()	{ }

			void			enable (bool b=true);
			void			disable ()											{ enable(false); }
			virtual void	set_focus();
			virtual void	show (bool b = true);
			void			hide ()												{ show(false); }
			virtual void	move (const Pos2D &posX, const Pos2D &posY);
			virtual void	moveX (const Pos2D &pos);
			virtual void	moveY (const Pos2D &pos);
			virtual void	resize (const Dim2D &dx, const Dim2D &dy);
			virtual void	resizeX (const Dim2D &d);
			virtual void	resizeY (const Dim2D &d);

			//======================= query 
			const char*		getName () const									{ return name; }
			bool			isEnabled() const									{ return flag.isBitSet(FLAG__IS_ENABLED); }
			bool			isDisabled() const									{ return !isEnabled(); }
			bool			isVisible() const									{ return flag.isBitSet(FLAG__IS_VISIBLE); }
			bool			isContainer () const								{ return flag.isBitSet(FLAG__IS_CONTAINER); }
			bool			hasFocus() const									{ return flag.isBitSet(FLAG__HAS_FOCUS); }
			bool			hasMouseOver() const								{ return flag.isBitSet(FLAG__HAS_MOUSEOVER); }
			bool			isInputDisabled() const								{ return flag.isBitSet(FLAG__DISABLE_USER_INPUT); }
			bool			is_pressed () const									{ return flag.isBitSet(FLAG__IS_PRESSED); }

			const Rect2&	getRectLocalCoord () const							{ return resolvedRectLocalCoord; }

			
			//======================= eventi
			virtual	void	virt_onRender (u64 timenow_msec, i16 screenX, i16 screenY, gui::Renderer *renderer, gui::Glob *glob, u8 owner_alfa255)		{ }
			virtual	void	virt_onAcquireFocus()												{ }
			virtual	void	virt_onLostFocus()													{ }
			virtual	void	virt_onMouseEnter()													{ }
			virtual	void	virt_onMouseLeave()													{ }
			virtual	void	virt_onLMBPressed(Engine *eng, i16 xWC, i16 yWC)					{ }
			virtual	void	virt_onLMBReleased(Engine *eng, i16 xWC, i16 yWC)					{ }
			virtual	void	virt_handle_captured_mouse (Engine *eng)							{ }			

		public:
			GUIHandle		handle;

		protected:
			static constexpr u8	FLAG__IS_VISIBLE			= 0;
			static constexpr u8	FLAG__IS_ENABLED			= 1;
			static constexpr u8	FLAG__IS_CONTAINER			= 2;
			static constexpr u8	FLAG__IS_IN_DESTRUCTOR		= 3;
			static constexpr u8	FLAG__DISABLE_USER_INPUT	= 4;
			static constexpr u8	FLAG__CHILDREN_NEED_RESOLVE	= 5;	//valido solo per i container
			static constexpr u8	FLAG__HAS_MOUSEOVER			= 6;
			static constexpr u8	FLAG__IS_PRESSED			= 8;
			static constexpr u8	FLAG__HAS_FOCUS				= 9;

		protected:
			static 	void	prot_render_quad (const gos::Rect2 &rect, const QuadStyle &style, gui::Renderer *renderer, gui::Glob *glob, u8 owner_alfa255);

		protected:
			Container*		prot_get_owner() const;

		protected:
			gos::Pos2D		pos[2];
			gos::Dim2D		dim[2];
			Flag16			flag;
			gos::Rect2		resolvedRectLocalCoord;	//coordinate locali, relative al padre

		private:
			static u32		nextID;

		private:
			char			name[32];
			GUIHandle		hOwner;
			
			friend class Container;
		};


		/******************************************************
		 * @brief 	gui::Container
		 *
		 *****************************************************/
		class Container : public Object
		{
		public:
						Container (GUIHandle hOwner, const Pos2D &posX, const Pos2D &posY, const Dim2D &dimX, const Dim2D &dimY, u32 preallocNumChild, const char *nome);

			//=============== child spawn =============================
						template<class TObject>
			TObject*	add (const Pos2D &posX, const Pos2D posY, const Dim2D dimX, const Dim2D dimY, const char *nome=NULL, bool bVisible=true, bool bEnabled=true)
						{
							TObject *o = GOSNEW(gui::get_allocator(), TObject)(this->handle, posX, posY, dimX, dimY, nome);
							if (!priv_add_object(o))
							{
								GOSDELETE_AND_NULL(gui::get_allocator(), o);
								return NULL;
							}
							o->show(bVisible);
							o->enable(bEnabled);
							return o;
						}

						template<class TContainer>
			TContainer*	addC (const Pos2D &posX, const Pos2D posY, const Dim2D dimX, const Dim2D dimY, u32 preallocNumChild, const char *nome=NULL, bool bVisible=true, bool bEnabled=true)
						{
							//questa e' la stessa identica fn di "add", solo che e'specializzata per i container che nel costruttore vogliono un parametro in piu'
							//ovvero [preallocNumChild]
							TContainer *o = GOSNEW(gui::get_allocator(), TContainer)(this->handle, posX, posY, dimX, dimY, preallocNumChild, nome);
							if (!priv_add_object(o))
							{
								GOSDELETE_AND_NULL(gui::get_allocator(), o);
								return NULL;
							}
							o->show(bVisible);
							o->enable(bEnabled);
							return o;
						}


			void		move (const Pos2D &posX, const Pos2D &posY);
			void		moveX (const Pos2D &pos);
			void		moveY (const Pos2D &pos);
			void		resize (const Dim2D &dx, const Dim2D &dy);
			void		resizeX (const Dim2D &d);
			void		resizeY (const Dim2D &d);
			void		set_focus();

			//=============== child handlers =============================
			void		child_enable (const GUIHandle hChild, bool b);
			void		child_show (const GUIHandle hChild, bool b);
			void		child_moved  (const GUIHandle hChild)									{ priv_schedule_resolve_child_rect(); }
			void		child_resized  (const GUIHandle hChild)									{ priv_schedule_resolve_child_rect(); }
			void 		child_set_focus(const GUIHandle hChild);
			u32			child_get_num() const													{ return childList.get_num(); }
			Object*		child_get_by_name (const char *name) const;


			//=============== varie
			void 		internal_resolve_child_rect();
			void		internal_handle_input (Engine *eng, i16 parentXWC, i16 parentYWC);
			void		internal_handle_render (u64 timenow_msec, i16 screenX, i16 screenY, gui::Renderer *renderer, gui::Glob *glob, u8 owner_alfa255);

		protected:
			virtual		~Container();
			Object*		prot_child_from_handle (const GUIHandle hChild, bool includeObjWithDisabledInput, u32 *out_index=NULL) const;
			Object*		prot_active_child_from_handle (const GUIHandle hChild, bool includeObjWithDisabledInput, u32 *out_index=NULL) const;
			Object*		prot_active_child_from_localXY (i16 xLC, i16 yLC, bool includeObjWithDisabledInput) const;
			void		prot_handleMouseEnter (Engine *eng, i16 parentXWC, i16 parentYWC);
			void		prot_handleMouseLeave (Engine *eng, i16 parentXWC, i16 parentYWC);
			
		private:
			bool		priv_add_object (Object *o);
			void 		priv_schedule_resolve_child_rect ();
			void 		priv_handleOnLostFocus();

		private:
			FastArray<GUIHandle>	childList;
			FastArray<GUIHandle>	activeChildList;	//quelli visibili e enabled
			FastArray<GUIHandle>	toBeRenderedChild;
			GUIHandle				hChildConFocus;
			GUIHandle				hChildColMouse;			
		};
		

		/******************************************************
		 * Desktop
		 *
		 *****************************************************/
		class Desktop : public Container
		{
		public:
							Desktop (const char *nome, u32 preallocNumChild);

		protected:
			virtual			~Desktop()	{ }		
		};



	} //namespace gui
} //namespace gos




#endif //_gosGUIObject_h_
