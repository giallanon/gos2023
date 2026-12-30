#ifndef _gosInputContext_h_
#define _gosInputContext_h_
#include "gosInputEnumAndDefine.h"
#include "gosInputEvtList.h"
#include "../gos/string/gosStringList.h"
#include "../gos/gosFastArray.h"
#include "../gos/string/gosCompileTimeHashedString.h"
#include "../gos/string/gosUniqueStringList.h"

namespace gos
{
	namespace input
	{
		class Module; //fwd decl


		/*********************************
		 * @brief	input::Context
		 * 			Colleziona una serie di <action_id> alla quali vengono
		 * 			associate dei "bindings" specificando combinazioni di tasti e assi
		 */
		class Context
		{
		public:
								Context ()										{ priv_init("noname"); }
								Context (const char *context_nameIN)			{ priv_init(context_nameIN); }
								~Context();

			void 				set_name (const char *context_nameIN);
			const char*			get_name() const 								{ return name;}

								/**
								 * @brief 	action_add() 
								 * 			Aggiunge [actionName] all'elenco di [actionName] esistenti in questo Context.
								 * 
								 * @return 	false se [actionName] esiste gia' */
			Context&			action_add (const char *actionName);

								/**
								 * @brief 	action_bind...
								 * 			data una [actionName] preventivamente inserita tramite action_add(), la
								 * 			binda ad uno specifico evento di input.
								 * 
								 * @return 	false solo nel caso in cui [actionName] non esiste, ovvero se non e' stata registrata
								 * 			tramite action_add() */
			bool 				action_bind_to_btn (const char *actionName, input::eOrigin origin, u16 btnId, eButtonStatus status, const sButtonModifier &modifier = sButtonModifier());
			bool				action_bind_to_axleABS (const char *actionName, input::eOrigin origin, input::eAxle axle);
			bool 				action_bind_to_axleREL (const char *actionName, input::eOrigin origin, input::eAxle axle, input::eAxleDirection dir);

			u32					action_get_num() const							{ return actionList.get_num(); }
			const sAction*		action_get_by_index (u32 i)						{ return &actionList(i); }

								/**
								 * @brief 	resolve_event
								 * 
								 * @return 	0 oppure la ActionID associata all'evento [eventID] */
			u32					resolve_event (const input::EventID &eventID, i16 *out_value) const;


			void 				log_all_mapped_input() const;

		private:
			void 				priv_init (const char *name);
			u32 				priv_makeActionID (const char *actionName) const;
			bool 				priv_addBind (FastArray<sMappedAction> &dst, const EventID &eventID, u32 actionID);
			const sAction*		priv_action_existsByID (u32 actionID) const;
			bool				priv_action_bindToBtn (u32 actionID, input::eOrigin origin, u16 btnId, eButtonStatus status, const sButtonModifier &modifier = sButtonModifier());
			bool 				priv_action_bindToAxleABS (u32 actionID, input::eOrigin origin, input::eAxle axle);
			bool 				priv_action_bindToAxleREL (u32 actionID, input::eOrigin origin, input::eAxle axle, input::eAxleDirection dir);
			bool 				priv_getAllMappedInputEvent (u32 actionID, FastArray<EventID> &out) const ;
 			bool 				priv_isBound (const FastArray<sMappedAction> &list, u32 actionID, FastArray<EventID> &out) const ;

		private:
			char 						name[32];
			UniqueStringList			actionNameList;
			FastArray<sAction>			actionList;
			FastArray<sMappedAction>	btnEventList;
			FastArray<sMappedAction>	axleEventList;


		friend class Module;
		}; //Context

	} //namespace input
} //namespace gos
#endif //_gosInputContext_h_