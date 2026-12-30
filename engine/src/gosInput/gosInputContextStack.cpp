#include "gos.h"
#include "gosInput.h"
#include "gosInputContextStack.h"

using namespace gos;
using namespace gos::input;


//*************************************
ContextStack::ContextStack()
{
	global_ctx = NULL;
	ctx_list.setup (input::get_allocator(), 8);
}

//*************************************
ContextStack::~ContextStack()
{
	ctx_list.unsetup();
}

//*************************************
void ContextStack::set_global_context(Context *ctx)
{
	global_ctx = ctx;
}

//*************************************
void ContextStack::push (Context *ctx)
{
	ctx_list.insertAt(0, ctx);
	logger::log_3 ("input::ContextStack => ctx pushed %s\n", ctx->get_name());
}

//*************************************
void ContextStack::remove (Context *ctx)
{
	const u32 N = ctx_list.get_num();
	for (u32 i=0; i<N; i++)
	{
		if (ctx_list(i) == ctx)
		{
			logger::log_3 ("input::ContextStack => ctx removed %s\n", ctx->get_name());
			ctx_list.removeAndSwapWithLast(i);
			return;
		}
	}
}

//*************************************
void ContextStack::log_all_mapped_input() const
{
    gos::logger::log ("====== INPUT:: log all mapped input =======\n");
    gos::logger::inc_indent();

	if (NULL != global_ctx)
		global_ctx->log_all_mapped_input();

	const u32 N = ctx_list.get_num();
	for (u32 i=0; i<N; i++)
		ctx_list(i)->log_all_mapped_input();

	gos::logger::dec_indent();
}

//*************************************
u32 ContextStack::resolve_event (const input::EventID &eventID, i16 *out_value) const
{
	u32 action_id = 0;
	if (NULL != global_ctx)
	{
		action_id = global_ctx->resolve_event(eventID, out_value);
		if (0 != action_id)
			return action_id;
	}

	//se il global_ctx non ha ritornato un'azione, procedo con i ctx normali, in ordine di push/pop
	const u32 N = ctx_list.get_num();
	for (u32 i=0; i<N; i++)
	{
		action_id = ctx_list(i)->resolve_event(eventID, out_value);
		if (0 != action_id)
			return action_id;
	}

	return 0;
}
