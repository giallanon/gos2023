#ifndef _gosBitfield_h_
#define _gosBitfield_h_
#include "gosBit.h"

namespace gos
{
	class Allocator;	//fwd

	/**
	 * @brief alloca un buffer di almeno [numBit*8] byte e lo tratta
	 * come un bitfield
	 */
	class Bitfield
	{
	public:
				Bitfield()								{ p = NULL; numU64Allocati = 0; }

		void 	setup (gos::Allocator *allocator, u32 numBit);
		void 	unsetup (gos::Allocator *allocator);

		void 	zero();
		void 	set (u32 pos);
		void 	clear (u32 pos);
		bool 	isBitSet (u32 pos) const;

				/**
				 * @brief ritorna true se trova 1 bit libero, nel qual caso lo setta a 1 e mette in [out_pos] la posizione
				 * utilizzata
				 * Ritorna false se il bitfield e' pieno
				 */
		bool 	findAndSetFirstFreeBit (u32 *out_pos) const;

				/**
				 * @brief scanna il bitfield a partire da [startBit] incluso e ritorna true se trova
				 * un bit libero (nel qual caso mette in [out_pos] l'indice del bit libero.
				 * Ritorna false altrimenti
				 */
		bool 	findFirstFreeBit (u32 startBit, u32 *out_pos) const;

				/**
				 * @brief scanna il bitfield a partire da [startBit] incluso e ritorna true se trova
				 * un bit "set" (nel qual caso mette in [out_pos] l'indice del bit.
				 * Ritorna false altrimenti
				 */
		bool 	findFirstSetBit (u32 startBit, u32 *out_pos) const;

		u32 	getNumMaxBit() const					{ return numBit; }
		const u64*	get_buffer() const 					{ return p; }
	private:
		u64 	*p;
		u32		numBit;
		u32 	numU64Allocati;
	};

       
} //namespace gos

#endif //_gosBitfield_h_