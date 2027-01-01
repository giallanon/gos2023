#include "gosGPU.h"
#include "gosInput.h"
#include "VulkanExample1.h"
#include "VulkanExample2.h"
#include "VulkanExample3.h"
#include "VulkanExample4.h"
#include "VulkanExample5.h"
#include "VulkanExample6.h"


//******************************** 
template<class VKAPP>
void runExample (gos::GPU *gpu, const char *title)
{
    VKAPP app;
    if (app.init(gpu, title))
    {
        app.run();
        app.cleanup();
    }
}

template<class VKAPP_NOWIN>
void runExampleNoWin (gos::GPU *gpu)
{
    VKAPP_NOWIN app;
    if (app.init(gpu))
    {
        app.run();
        app.cleanup();
    }
}

//******************************** 
void testWithWindow()
{
    if (gos::input::init())
    {
        GOSWinHandle mainWin;
        if (gos::input::window_create (1024, 768, gos::get_app_name(), &mainWin))
        {
            gos::GPU gpu;
            if (gpu.init (mainWin, false))
            {
                //runExample<VulkanExample1>(&gpu, "VulkanExample1");
                //runExample<VulkanExample2>(&gpu, "VulkanExample2");
                //runExample<VulkanExample3>(&gpu, "VulkanExample3");
                runExample<VulkanExample4>(&gpu, "VulkanExample4");
                //runExample<VulkanExample5>(&gpu, "VulkanExample5");
                //runExample<VulkanExample6>(&gpu, "VulkanExample6");
                gpu.deinit();
            }
            gos::input::window_destroy (mainWin);
        }

        gos::input::deinit();
    }

}

//******************************** 
int main()
{
    gos::sGOSInit init;
    init.memory__set_default_for_games();
    
    init.set_log_mode (gos::sGOSInit::eLogMode::both_console_and_file);
    if (gos::init (init, "testVulkan"))
    {
        gos::fs::add_alias ("@common_assets", "../../common_assets", eAliasPathMode::relativeToAppFolder);

       testWithWindow();

        gos::deinit();
    }


    return 0;
}