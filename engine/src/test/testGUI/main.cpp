#include "gosEngine.h"
#include "App.h"

using namespace gos;

//******************************** 
int main()
{
    gos::sGOSInit init;
    init.memory__set_default_for_games();
    

    init.set_log_mode (gos::sGOSInit::eLogMode::both_console_and_file, 1);
	if (!gos::init (init, "testGUI"))
		return -1;

    {
		gos::Engine::InitParam init(1600, 700);
        gos::Engine engine;
        if (!engine.setup (init))		
            return -2;		

        //if (!engine.asset_build())  return -3;
        //if (!engine.asset_rebuildAll())  return -3;

        {
			gui::Desktop *desktop = gui::get_desktop();
			gui::Div *div;

			div = desktop->add<gui::Div>(0, 0, 400, 30);
			div->style.bg_color.set(0x80000000);
			div->set_text("develop");
			div->font = gui::font_create("aaa", "default-font-family", 18, false);


			div = desktop->add<gui::Div>(400, 15, "auto", "auto");
			div->set_text("Heljo World. \"L'aria in città, è molto sporca\"");


			div = desktop->add<gui::Div>(100, 100, 100, 100);
			div->style.bg_color.set (0xFFFF0000);

			div = desktop->add<gui::Div>(100, 201, 100, 100);
			div->style.bg_color.set (0xA0000000);
			div->style.corner_radius = 15;
			div->style.rounded_corner__set_top_left();
			div->style.rounded_corner__set_bottom_right();

			div->style.border_color.set (0xFFFFFFFF);
			div->style.border_size=3;

			div = desktop->add<gui::Div>(201, 201, 100, 100);
			div->style.bg_color.set (0xA0000000);
			div->style.corner_radius = 15;
			div->style.rounded_corner__set_top_left();
			div->style.rounded_corner__set_bottom_right();

			App app;
			//app.enable_asset_monitor();
			app.run (&engine, true);
        }
    }
    

    gos::deinit();
    return 0;
}

