#ifndef _gosGUIDiv_h_
#define _gosGUIDiv_h_
#include "gosGUIObject.h"
#include "../../gos/gosString.h"

namespace gos
{
	namespace gui
	{
		/*******************************************************
		 * @brief 	gui::Div
		 *
		 *****************************************************/
		class Div : public Object
		{
		public:
							Div (GUIHandle hOwner, const Pos2D &posX, const Pos2D &posY, const Dim2D &dimX, const Dim2D &dimY, const char *nome);
			virtual			~Div()	{ }		

			void			set_text (const char *text);

		public:
			Font			*font;
			QuadStyle		style;
			ColorU32 		text_color;


		public:
			void			virt_onRender (u64 timenow_msec, i16 screenX, i16 screenY, gui::Renderer *renderer, gui::Glob *glob, u8 owner_alfa255);
			void			virt_onLMBPressed(Engine *eng, i16 xWC, i16 yWC);
			void			virt_handle_captured_mouse (Engine *eng);

		private:
			UTF8String		text;
			RCharList		rcList;
			i16				textRectLastX;
			i16				textRectLastY;
		};
		
	}; //namespace gui
}; // namespace gos
#endif //_gosGUIDiv_h_
