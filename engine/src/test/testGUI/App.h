#ifndef _App_h_
#define _App_h_
#include "defaultApp/gosDefaultApp.h"
#include "../gosGUI/gosGUI.h"


/******************************************
* App
*
*/
class App : public gos::engine::DefaultApp
{
public:
			App();

protected:
	void	on__setup () final;
	void	on__handle_input (const gos::Engine::InputEvent &ev) final;
	void	on__navigation_mode_changed (u8 mode_uid) final;
	void	on__update (u64 timenow_msec) final;
	void	on__render() final;
	void 	on__unsetup() final;
};

#endif //_App_h_
