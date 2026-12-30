#ifndef _gosInputContextStack_h_
#define _gosInputContextStack_h_
#include "gosInputContext.h"


namespace gos
{
	namespace input
	{
		/*********************************
		 * @brief	input::ContextStack
		 * 			E' un contenitore di input::Context
		 */		
		class ContextStack
		{
		public:
						ContextStack();
						~ContextStack();

			void 		set_global_context(Context *ctx);
			void 		push (Context *ctx);
			void 		remove (Context *ctx);

			u32 		resolve_event (const input::EventID &eventID, i16 *out_value) const;

			void 		log_all_mapped_input() const;

		private:
			Context 			*global_ctx;
			FastArray<Context*>	ctx_list;
		};
	} //namespace input
} //namespace gos	


#endif //_gosInputContextStack_h_