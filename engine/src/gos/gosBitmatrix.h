#ifndef _gosBitmatrix_h_
#define _gosBitmatrix_h_
#include "gosBit.h"

namespace gos
{
	class Allocator;	//fwd

	/****************************
	 * @brief Bitmatrix
	 */
	class Bitmatrix
	{
	public:
				Bitmatrix()								{ allocator = NULL; }
				~Bitmatrix()							{ unsetup(); }

		void 	setup (gos::Allocator *allocator, u32 dimx, u32 dimy);
		void 	unsetup ();

		void 	zero();
		void 	set (u32 x, u32 y);
		void 	clear (u32 x, u32 y);
		bool 	is_set (u32 x, u32 y) const;

		void 	set_rect (u32 x, u32 y, u32 dimx, u32 dimy);
		void 	clear_rect (u32 x, u32 y, u32 dimx, u32 dimy);

		//cerca uno spazio rettangolare di <0> all'interno della matrice
		bool 	find_zero_rect (u32 dimx, u32 dimy, u32 *out_x, u32 *out_y) const;


	private:
		gos::Allocator *allocator;
		u8 		*p;
		u32		dimx;	//quanti bit x
		u32		dimy;	//quanti bit y
		u32		stride_in_byte;
		u32 	size_in_byte;
	};
       
} //namespace gos

#endif //_gosBitmatrix_h_