#ifndef _gosInputResolvedEvtList_h_
#define _gosInputResolvedEvtList_h_
#include "gosInputEnumAndDefine.h"
#include "gosInputEvtList.h"

namespace gos
{
	namespace input
	{
		struct Window; //fwd
		class ContextStack; //fwd

		/**
		 * @brief ResolvedEvtList
		 */
		class ResolvedEvtList
		{
		public:
										ResolvedEvtList();
			
			u32							nextActionID (i16 *out_value);
			void						go_back_one_action();

			const MouseStatus&			getMouseStatus() const;
			const sButtonModifier&		getBtnModifier() const;
			input::eButtonStatus		getBtnStatus() const;

		private:
			void 						setup (Window *win);

		private:
			Window 						*win;


		friend void resolve_events (const GOSWinHandle &handle, const ContextStack *ctx_stack, ResolvedEvtList *out);
		};
		
	} //namespace input
} //namespace gos
#endif //_gosInputResolvedEvtList_h_