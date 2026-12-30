#ifndef _gosInputEnumAndDefine_h_
#define _gosInputEnumAndDefine_h_
#include "GLFW/gosGLFWInclude.h"
#include "../gos/gosEnumAndDefine.h"
#include "../gos/dataTypes/gosColorHDR.h"
#include "../gos/gosHandle.h"


//A per "num max di handle", B per "num di chunk", C per "counter"
GOS_DECL_HANDLE(32,8, GOSWinHandle);		//32 => num totale di oggetti, divisi in chunk da 8


typedef void (*GOSWindowCallbackFN_onResize)(int newW, int newH, void *userpt);


#define GOS_BUTTON_MOUSE_LEFT       0
#define GOS_BUTTON_MOUSE_RIGHT      1
#define GOS_BUTTON_MOUSE_MIDDLE     2

#define GOS_BUTTON_WINDOW_CLOSE     0


namespace gos
{
    namespace input
    {
        enum class eOrigin : u8
        {
            keyboard = 0,
            mouse = 1,
            window = 2
            //max 8 elementi
        };

        enum class eType : u8
        {
            button = 0,
            axleABS = 1,
            axleREL = 2
            //max 8 elementi
        };        

        enum class eButtonStatus : u8
        {
            released = 0,
            pressed = 1,
            both = 2
        };

        enum class eButtonModifier : u8
        {
            NONE =  0x00,
            LCTRL =  0x01,
            RCTRL =  0x02,
            LSHIFT = 0x04,
            RSHIFT = 0x08,
            LALT =   0x10,
            RALT =   0x20
        };

        enum class eAxle : u8
        {
            x = 0,
            y = 1,
            z = 2
        };

        enum class eAxleDirection : u8
        {
            positive = 0,
            negative = 1,
            both = 2
        };        

        enum class eMouseMode : u8
        {
            absolute = 0,
            relative = 1
        };

        struct sButtonModifier
        {
        public:
                    sButtonModifier()                                                               { reset(); }
                    sButtonModifier(eButtonModifier m1)                                             { reset(); set(m1); }
                    sButtonModifier(eButtonModifier m1, eButtonModifier m2)                         { reset(); set(m1); set(m2); }
                    sButtonModifier(eButtonModifier m1, eButtonModifier m2, eButtonModifier m3)     { reset(); set(m1); set(m2); set(m3); }
                    
            bool    operator== (const sButtonModifier &b) const     { return (_status==b._status); }

        public:
            void    reset()                                         { _status = 0; }
            void    set (eButtonModifier b, bool pressed=true)      { if (pressed) _status |= static_cast<u8>(b); else clear(b); }
            void    clear (eButtonModifier b)                       { _status &= ~(static_cast<u8>(b)); }
            bool    isSet (eButtonModifier b) const                 { return (_status & static_cast<u8>(b)) != 0; }

            bool    isCTRL() const                                  { return isSet(eButtonModifier::LCTRL) || isSet(eButtonModifier::RCTRL); }
            bool    isALT() const                                   { return isSet(eButtonModifier::LALT) || isSet(eButtonModifier::RALT); }
            bool    isSHIFT() const                                 { return isSet(eButtonModifier::LSHIFT) || isSet(eButtonModifier::RSHIFT); }

            bool    isLCTRL() const                                 { return isSet(eButtonModifier::LCTRL); }
            bool    isRCTRL() const                                 { return isSet(eButtonModifier::RCTRL); }
            bool    isLALT() const                                  { return isSet(eButtonModifier::LALT); }
            bool    isRALT() const                                  { return isSet(eButtonModifier::RALT); }
            bool    isLSHIFT() const                                { return isSet(eButtonModifier::LSHIFT); }
            bool    isRSHIFT() const                                { return isSet(eButtonModifier::RSHIFT); }

        public:
            u8      _status;
        };

        struct EventID
        {
            struct sAsU32
            {
                u32 data;
            };

            struct sAsU16
            {
                u16 description;
                u16 value;
            };

            union eData
            {
                sAsU32  asU32;
                sAsU16  asU16;
            };

            eData   _data;
        };

        struct sBtnEvent
        {
            u16             id;         //id del btn premuto/rilasciato
            eButtonStatus   status;   
            sButtonModifier modifier;
        };

        struct sAxleAbsEvent
        {
            eAxle   axle;
            i16     pos;
        };

        struct sAxleRelEvent
        {
            eAxle           axle;
            eAxleDirection  direction;
            u16             strength;
        };

        struct sAction
        {
            u32	actionID;
            u32 offsetToActionName;
        };

        struct sMappedAction
        {
            EventID		eventID;
            u32			actionID;
        };				

        struct MouseStatus
        {
		public:
			static constexpr u8 NUM_BUTTONS = 8;

		public:
            i16 	x;
            i16 	y;

		public:
            void 	reset()								{ x=y=0; memset(btn_info,0,sizeof(btn_info)); single_clicked_bitmask=0; }
            bool 	is_pressed_LEFT() const 			{ return (btn_info[GOS_BUTTON_MOUSE_LEFT].time_pressed_msec != 0); }
            bool 	is_pressed_RIGHT() const 			{ return (btn_info[GOS_BUTTON_MOUSE_RIGHT].time_pressed_msec != 0); }
            bool 	is_pressed_MIDDLE() const 			{ return (btn_info[GOS_BUTTON_MOUSE_MIDDLE].time_pressed_msec != 0); }
            bool 	is_pressed (u8 btnNum) const 		{ assert(btnNum<NUM_BUTTONS); return (btn_info[btnNum].time_pressed_msec != 0); }

			bool	is_LEFT_CLICK() const				{ return 0 != (single_clicked_bitmask & (0x00000001 << GOS_BUTTON_MOUSE_LEFT)); }
			bool	is_RIGHT_CLICK() const				{ return 0 != (single_clicked_bitmask & (0x00000001 << GOS_BUTTON_MOUSE_RIGHT)); }
			bool	is_MIDDLE_CLICK() const				{ return 0 != (single_clicked_bitmask & (0x00000001 << GOS_BUTTON_MOUSE_MIDDLE)); }

			void	internal__on_pressed(u8 btnNum, u32 time_now_msec)			{ assert(btnNum<NUM_BUTTONS); btn_info[btnNum].time_pressed_msec = time_now_msec; btn_info[btnNum].x = x; btn_info[btnNum].y = y; }
			void	internal__on_released(u8 btnNum, u32 time_now_msec)
			{
				assert(btnNum<NUM_BUTTONS);
				if (priv_check_if_single_click(btnNum, time_now_msec))
					single_clicked_bitmask |= (0x00000001 << btnNum);
				else
					single_clicked_bitmask &= ~(0x00000001 << btnNum);
				btn_info[btnNum].time_pressed_msec = 0; 
			}

		private:
			struct BtnInfo
			{
				u32 time_pressed_msec;
				i16	x;
				i16	y;
			};

		private:
			bool 	priv_check_if_single_click(u8 btnNum, u32 time_now_msec) const
			{
				assert(btnNum<NUM_BUTTONS);
				const u32 time_elapsed_msec = time_now_msec - btn_info[btnNum].time_pressed_msec;
				if (time_elapsed_msec > 0 && time_elapsed_msec < 250)
				{
					if (abs(btn_info[btnNum].x -x) < 10 && abs(btn_info[btnNum].y -y) < 10)
						return true;
				}
				return false;
			}

		private:
            BtnInfo	btn_info[NUM_BUTTONS];
			u32		single_clicked_bitmask;
        };


    } //namespace input
} //namespace gos
#endif //_gosInputEnumAndDefine_h_