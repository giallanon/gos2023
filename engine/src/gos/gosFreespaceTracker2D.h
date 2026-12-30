#ifndef _gosFreespaceTracker2D_h_
#define _gosFreespaceTracker2D_h_
#include "gosFastArray.h"


namespace gos
{
    /*******************************
     * @brief   FreespaceTracker2D
	 *
	 *	Alloca una matrice di bit e fornisce i metodi per:
			allocare un blocco libero delle dimensioni indicate.
			deallocare un precedente blocco allocato (non fa controlli, si fida)
	 *	
	 *	Internamente gestisce una matrice di bit di [dimy] righe. Ogni riga ha [dimx] bit
	 *	E' possibile indicare una granularità, ovvero la dimensione del minimo blocco allocabile. Nel caso di granularità > 1
	 *	la matrice di bit è di dimensioni ancora più ridotte, ovvero [dimy / granularità] righe per  [dimx / granularità] bit
	 *
	 *	La gestione interna in bit e granularità è del tutto trasparente all'esterno per cui allocBlock() accetta dimensioni comprese tra 1
	 *	e la [dimx/dimy] passate nel setup
	 *=============================================================*/
	class FreespaceTracker2D
	{
	public:
						FreespaceTracker2D ()																{ allocator=NULL; buffer=NULL; granularity=0; original_dimx = original_dimy = allocated_dimx_in_byte = allocated_dimy_in_byte = 0; allocateBufferSizeInByte = 0; }
						~FreespaceTracker2D()																{ unsetup(); }

		void			setup (Allocator *allocator, u32 dimx, u32 dimy, u8 granularity);
		void			unsetup();

		void			reset()																				{ assert (buffer); memset (buffer, 0, allocateBufferSizeInByte); }
		bool			alloc (u32 dimx, u32 dimy, u32 *outX, u32 *outY);
						/* ritorna true se trova un rect dimx x dimy vuoto e, in quel caso
							mette in outX/Y le coordinate dell'angolo in alto a sx
						*/
		void			free (u32 x, u32 y, u32 dimx, u32 dimy);

		u16				getDimX()	const																	{ return original_dimx; }
		u16				getDimY()	const																	{ return original_dimy; }
		Allocator*		get_allocator() const																{ return allocator; }

	private:
		bool			priv_doesFitHereWithGranularity (i32 bitStart, u32 yStart, u32 dimx, u32 dimy) const;
		u32				priv_fromRealDimToGranulatedDim (u32 c) const;

	private:
		Allocator 		*allocator;
		u8*				buffer;
		u16				original_dimx, original_dimy;
		u16				allocated_dimx_in_byte, allocated_dimy_in_byte;
		u32				allocateBufferSizeInByte;
		u16				quanti_bit_per_x;
		u8				granularity;
	};
};// namespace gos


#endif //_gosFreespaceTracker2D_h_