#ifndef _gosPosDim2D_h_
#define _gosPosDim2D_h_
#include "../gosEnumAndDefine.h"

namespace gos
{
	/**************************************************************************************************
	* @brief 	Pos2D<W>
	*			Rappresenta una posizione relativa ad una dimensione W.
	*			Le modalita' possibili sono:
	*
	*	pos: 	number  	-> n			//mode=0, n e' un valore assoluto (es : pos = 5)
	*			number- 	-> W - n		//mode=1, n pixel da W (es: pos = "5-")
	*			!number  	-> W/2 + n		//mode=2, n pixel dopo il centro (es: pos = "!5")
	*			!number- 	-> W/2 - n		//mode=3, n pixel prima del centro	(es: pos = "!5-") */
	class Pos2D
	{
	public:
		enum class eMode : u8
		{
			absolute = 0,
			somePixelFromRight = 1,
			somePixelAfterCenter = 2,
			somePixelBeforeCenter = 3,
			perc = 4
		};

	public:
					Pos2D()										{ mode=eMode::absolute; value=0; }
					Pos2D(const char *s)						{ set_from_string(s); }
					Pos2D(int i)								{ set_from_number(i); }

		bool		operator== (const Pos2D &b) const			{ return (mode==b.mode && value==b.value); }
		bool		operator!= (const Pos2D &b) const			{ return (mode!=b.mode || value!=b.value); }

		//Pos2D&		operator= (const Pos2D &b)					{ mode=b.mode; value=b.value; return *this; }
		Pos2D&		operator= (int i)							{ set_from_number(i); return *this; }
		Pos2D&		operator= (const char *s)					{ set_from_string(s); return *this; }

		void		set_from_string (const char *s);
		void		set_from_number (int i)						{ mode=eMode::absolute; value=(i16)i; }
			
		i16			resolve (i16 w) const;
		bool		is_absolute() const 						{ return (mode == eMode::absolute); }
		bool 		is_relative() const 						{ return (mode != eMode::absolute); }

	private:
		i16			value;
		eMode		mode;
	};

	/******************************************************************************************************************
	* @brief	Dim2D<from, W>
	*			Rappresenta una dimensione, fa coppia con Pos<W>
	*
	*	dim: 	number  	-> n				MODE__ABSOLUTE, 						n e' un valore assoluto (es : dim = 5)
	*			number- 	-> W - n			MODE__UP_TO_SOME_PIXEL_FROM_RIGHT, 		fino a W-n (es: dim = "5-")
	*			!number  	-> W/2 + n			MODE__UP_TO_SOME_PIXEL_AFTER_CENTER, 	fino a (W/2) + n (es: dim = "!5")
	*			!number- 	-> W/2 - n			MODE__SOME_PIXEL_BEFORE_CENTER, 		fino a (W/2) - n (es: dim = "!5-")
	*			number%		-> (W * num)/100	MODE__PERC,								n e' una percentuale di W ("dim ="30%")
	*			auto		->					MODE__AUTO								considerato come assoluto, ma qualcuno prima o poi deve settare value */
	class Dim2D
	{
	public:
					Dim2D()										{ mode=MODE__ABSOLUTE; value=0; }
					Dim2D(const char *s)						{ set_from_string(s); }
					Dim2D(int i)								{ set_from_number(i); }

		bool		operator== (const Dim2D &b) const			{ return (mode==b.mode && value==b.value); }
		bool		operator!= (const Dim2D &b) const			{ return (mode!=b.mode || value!=b.value); }

		//Dim2D&		operator= (const Dim2D &b)					{ mode=b.mode; value=b.value; return *this; }
		Dim2D&		operator= (int i)							{ set_from_number(i); return *this; }
		Dim2D&		operator= (const char *s)					{ set_from_string(s); return *this; }

		void		set_from_string (const char *s);
		void		set_from_number (int i)						{ if (MODE__AUTO!=mode) mode=MODE__ABSOLUTE; value=(i16)i; }
			
		i16			resolve (i16 from, i16 w) const;

		bool		is_absolute() const 						{ return (mode & MODE__ABSOLUTE) != 0; }
		bool 		is_relative() const 						{ return (mode & MODE__ABSOLUTE) == 0; }
		bool 		is_auto() const 							{ return (mode & MODE__AUTO) == MODE__AUTO; }

	private:
		static constexpr u8		MODE__ABSOLUTE 						= 0x01;
		static constexpr u8		MODE__UP_TO_SOME_PIXEL_FROM_RIGHT 	= 0x02;
		static constexpr u8		MODE__UP_TO_SOME_PIXEL_AFTER_CENTER = 0x04;
		static constexpr u8		MODE__SOME_PIXEL_BEFORE_CENTER 		= 0x08;
		static constexpr u8		MODE__PERC 							= 0x10;
		static constexpr u8		MODE__AUTO 							= 0x81;	//non e' un errore, setta sia il bit 7 che il bit 0 in modo che is_absolute() ritorni true

	private:
		i16			value;
		u8 			mode;
	};
    
} // namespace gos

#endif //_gosPosDim2D_h_
