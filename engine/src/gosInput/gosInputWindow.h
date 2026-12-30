#ifndef _gosInputWindow_h_
#define _gosInputWindow_h_
#include "gosInputEnumAndDefine.h"
#include "gosInputEvtList.h"

namespace gos
{
	namespace input
	{
		class ContextStack; //fwd

		/**************************************************
		 * Window
		 */
		struct Window
		{
		public:
							Window (GLFWwindow *glfwHandle);
							~Window();

			void 			resolveEvents_begin (const ContextStack *ctx_stack);
			
			/* @brief	resolveEvents_nextActionID
			 *			Ritorna 0 oppure un "action id" relativo al <ctx> passato a resolveEvents_begin()
			 *			Se ritorna != 0, allora <out_value> corrisponde al valore dell' "action id" ritornato (per es, 0 o 1 in caso di bottoni)
			 *			Dopo aver chiamato resolveEvents_nextActionID(), sono valide anche resolveEvents_getMouse(), resolveEvents_getBtnModifier()
			 *			e resolveEvents_getBtnStatus().
			 *			Se ritorna > 0, allora una certa "action ID" e' stata detectata. In questo caso resolveEvents_getBtnStatus() ci dice se il bottone
			 *			associato all'actionID e' stato premuto o rilasciato (ammesso che l'action abbia a che fare con un bottone).
			 *			resolveEvents_getBtnModifier() invece riporta lo stato attuale dei bottoni speciali (ALT, CTRL) indipendentemente dal fatto
			 *			che actionID si riferisca ad un bottone o ad un asse
			 */
			u32 					resolveEvents_nextActionID (i16 *out_value);
			void					resolveEvents_go_back_one();
			const MouseStatus&		resolveEvents_getMouse() const																{ return resolving.mouseStatus; }
			const sButtonModifier&	resolveEvents_getBtnModifier() const														{ return resolving.btnModifier; }
			eButtonStatus			resolveEvents_getBtnStatus() const															{ return resolving.btnStatus; }

			void			addButtonEvt (input::eOrigin origin, int buttonId, eButtonStatus status)							{ curEvtList->addButtonEvt (origin, buttonId, status, curBtnModifier); }
			void			addAxleAbsEvt (input::eOrigin origin, input::eAxle axle, i16 pos)									{ curEvtList->addAxleAbsEvt (origin, axle, pos); }
			void			addAxleRelEvt (input::eOrigin origin, input::eAxle axle, input::eAxleDirection dir, u16 strength)	{ curEvtList->addAxleRelEvt (origin, axle, dir, strength); }

			void			mouse_set_mode (eMouseMode mode);
			void			mouse_toggle_mode()														{ if (mouseMode == eMouseMode::absolute) mouse_set_mode(eMouseMode::relative); else mouse_set_mode(eMouseMode::absolute); }
			eMouseMode		mouse_get_mode() const	 												{ return mouseMode; }

			GLFWwindow*		getGLFWHandle() const 													{ return glfwHandle; }
			
            void            storeCurrentPosAndSize()
                            {
								glfwGetWindowPos (glfwHandle, &storedX, &storedY);
								glfwGetWindowSize (glfwHandle, &storedW, &storedH);
                            }

			void 			trap_onResize (GOSWindowCallbackFN_onResize fn, void *userpt)			{ callback_onResize_fn = fn; callback_onResize_userPt=userpt; }

		public:
			void			_onEvent_resize (int w, int h);

		public:
            void        	*userpt;
			i32				lastMouseX;
			i32				lastMouseY;
			sButtonModifier	curBtnModifier;
            int 			storedX;
            int 			storedY;
            int 			storedW;
            int 			storedH;


		private:
			struct sResolving
			{
				const EvtList 		*list;
				EvtList::Iter 		iter;
				const ContextStack 	*ctx_stack;
				MouseStatus			mouseStatus;
				sButtonModifier		btnModifier;
				eButtonStatus		btnStatus;
			};

		private:
			const EvtList*	priv_swapEvtList();

		private:
            GLFWwindow  	*glfwHandle;
			EvtList			*curEvtList;
			eMouseMode		mouseMode;
			EvtList			evtList1;
			EvtList			evtList2;
			sResolving		resolving;
			GOSWindowCallbackFN_onResize	callback_onResize_fn;
			void 			*callback_onResize_userPt;
		};
		
	} //namespace input
} //namespace gos
#endif //_gosInputWindow_h_