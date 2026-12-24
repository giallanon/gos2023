#include "App.h"
using namespace gos;



//***************************************
App::App()
{
}

//***************************************
void App::on__unsetup()
{
}

//***************************************
void App::on__setup ()
{
}

//***************************************
void App::on__render()
{
	gui::on__render();
}

//***************************************
void App::on__handle_input (const Engine::InputEvent &ev)
{
}

//***************************************
void App::on__navigation_mode_changed (u8 mode_uid)
{}

//***************************************
void App::on__update (u64 timenow_msec)
{
}
