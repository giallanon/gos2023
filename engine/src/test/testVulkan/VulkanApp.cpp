#include "VulkanApp.h"

using namespace gos;

//************************************
VulkanApp::VulkanApp()
{ 
    gpu = NULL; 
    inputCtx.set_name ("global");

    
    ///////////////////////
    inputCtx.action_add ("app_terminate")
        .action_add ("toggle_fullscreen")
        .action_add ("toggle_vsync")
        .action_add ("show_all_actions")

        .action_add ("toggle_mouse_mode")
        .action_add ("move_forward")
        .action_add ("move_backward")
        .action_add ("strafe_left")
        .action_add ("strafe_right")
        .action_add ("strafe_up")
        .action_add ("strafe_down")
        .action_add ("rotateX")
        .action_add ("rotateY");


    inputCtx.action_bind_to_btn ("app_terminate", input::eOrigin::keyboard, GLFW_KEY_Q, input::eButtonStatus::pressed, input::sButtonModifier(input::eButtonModifier::LCTRL));
    inputCtx.action_bind_to_btn ("app_terminate", input::eOrigin::window, GOS_BUTTON_WINDOW_CLOSE, input::eButtonStatus::pressed);
    inputCtx.action_bind_to_btn ("toggle_fullscreen", input::eOrigin::keyboard, GLFW_KEY_ENTER, input::eButtonStatus::pressed, input::sButtonModifier(input::eButtonModifier::LALT));
    inputCtx.action_bind_to_btn ("toggle_vsync", input::eOrigin::keyboard, GLFW_KEY_BACKSPACE, input::eButtonStatus::pressed, input::sButtonModifier(input::eButtonModifier::LALT));
    inputCtx.action_bind_to_btn ("show_all_actions", input::eOrigin::keyboard, GLFW_KEY_F1, input::eButtonStatus::pressed, input::sButtonModifier(input::eButtonModifier::LCTRL, input::eButtonModifier::LSHIFT));
    
    inputCtx.action_bind_to_btn ("toggle_mouse_mode", input::eOrigin::keyboard, GLFW_KEY_TAB, input::eButtonStatus::pressed);
    inputCtx.action_bind_to_btn ("move_forward", input::eOrigin::keyboard, GLFW_KEY_W, input::eButtonStatus::both);
    inputCtx.action_bind_to_btn ("move_backward", input::eOrigin::keyboard, GLFW_KEY_S, input::eButtonStatus::both);
    inputCtx.action_bind_to_btn ("strafe_left", input::eOrigin::keyboard, GLFW_KEY_A, input::eButtonStatus::both);
    inputCtx.action_bind_to_btn ("strafe_right", input::eOrigin::keyboard, GLFW_KEY_D, input::eButtonStatus::both);
    inputCtx.action_bind_to_btn ("strafe_up", input::eOrigin::keyboard, GLFW_KEY_Q, input::eButtonStatus::both);
    inputCtx.action_bind_to_btn ("strafe_down", input::eOrigin::keyboard, GLFW_KEY_Z, input::eButtonStatus::both);

    inputCtx.action_bind_to_axleREL ("rotateX",  input::eOrigin::mouse, input::eAxle::y, input::eAxleDirection::both);
    inputCtx.action_bind_to_axleREL ("rotateY",  input::eOrigin::mouse, input::eAxle::x, input::eAxleDirection::both);


	input_ctx_stack.set_global_context(&inputCtx);
}

//************************************
bool VulkanApp::init (gos::GPU *gpuIN, const char *title)
{
    gpu = gpuIN;

    gos::input::window_setTitle (gpu->getWindow(), title);
    gos::input::window_setUserPointer (gpu->getWindow(), this);
    
    if (!virtual_onInit())
        return false;


    gos::logger::log (eTextColor::white, "\n\n=======================================================\n");
    gos::logger::log (eTextColor::green, "%s\n", title);
    gos::logger::inc_indent();
        virtual_explain();

        gos::logger::log ("\n");
        gos::logger::log (eTextColor::white, "ALT + ENTER = toggle fullscreen\n");
        gos::logger::log (eTextColor::white, "ALT + BACKSPACE = toggle vsync\n");
        gos::logger::log (eTextColor::white, "CTRL + SHIFT + F1 = show all key binding\n");
        gos::logger::log ("\n\n");
    gos::logger::dec_indent();
    return true;
}    

//************************************
void VulkanApp::toggleVSync()
{ 
    if (gpu->vsync_isEnabled())
    {
        gpu->vsync_enable (false);
        gos::logger::log (eTextColor::yellow, "VSYNC: off\n");
    }
    else
    {
        gpu->vsync_enable (true);
        gos::logger::log (eTextColor::yellow, "VSYNC: on\n");
    }
}

//************************************
void VulkanApp::handleInput()
{
    gos::input::poll_events();


    input::ResolvedEvtList evtList;
    input::resolve_events (gpu->getWindow(), &input_ctx_stack, &evtList);

    i16 value;
    while (1)
    {
        const u32 actionID = evtList.nextActionID(&value);
        if (0 == actionID)
            break;
        switch (actionID)
        {
        default:
            virtual_onInputEvent (actionID, value, evtList.getMouseStatus(), evtList.getBtnModifier());
            break;

        case COMPILE_TIME_STR_CRC32("show_all_actions"):
            input_ctx_stack.log_all_mapped_input();
            break;

        case COMPILE_TIME_STR_CRC32("app_terminate"):
            bQuitApp = true;
            break;

        case COMPILE_TIME_STR_CRC32("toggle_fullscreen"):
            this->toggleFullscreen();
            break;

        case COMPILE_TIME_STR_CRC32("toggle_vsync"):
            this->toggleVSync();
            break;

        case COMPILE_TIME_STR_CRC32("toggle_mouse_mode"):
            input::window_toggleMouseMode(gpu->getWindow());
            break;
        }
    }
  
}    
