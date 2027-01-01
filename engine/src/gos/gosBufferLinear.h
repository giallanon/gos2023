#ifndef _gosBufferLinear_h_
#define _gosBufferLinear_h_
#include "memory/gosMemory.h"

namespace gos
{
	/*********************************************************************
 	* @brief 	BufferLinear
	* 			Gestisce un blocco di memoria, che viene mantenuto contiguo anche a seguito di eventuale crescita del buffer.
	* 			Nel momento in cui si volesse far crescere il buffer, BufferLinear si appoggia ad un Allocator per riservare nuova
	* 			memoria. Il buffer precedente viene memcpy nel buffer nuovo.
	* 			In questo modo il blocco di memoria e' sempre contiguo, anche a seguito di espansione */
	class BufferLinear
	{
	public:
					BufferLinear() : allocator(NULL), mem(NULL), allocatedSize(0), bFreeMemBlock(0) 					{ }
					~BufferLinear()																						{ unsetup (); }

		/**
		 * @brief	setup_with_base
		 * 			utilizza startingBlock come blocco di memoria iniziale. Non ne fa il free.
		 * 			Se il buffer dovesse espandersi, allora nuova memoria viene allocata tramite il backingallocator
		 * 			e il contenuto di startingBlock viene memcpiato nel nuovo buffer.
		 * 			In ogni caso, startingBlock non viene mai freed, anche perche' non e' possibile sapere da chi e' stato allocato */
		void		setup_with_base (void *startingBlock, u32 sizeOfStartingBlock, Allocator *backingallocator);

		/**
		 * @brief	setup
		 * 			alloca un blocco iniziale di dimensione=preallocNumBytes usando il backingallocator.
		 * 			Se il buffer dovessere crescere, nuova memoria viene allocata tramite il backingAllocator e il contenuto
		 * 			del precedente buffer viene memcpiato nel nuovo.
		 * 			Il buffer precedente viene poi freed() */
		void		setup (Allocator *backingallocator, u32 preallocNumBytes=0);

		void		unsetup ();


		void		zero() 																								{ memset(mem, 0, allocatedSize); }
		bool		read  (void *dest, u32 offset, u32 nBytesToread) const;
		bool		write (const void *src, u32 offset, u32 nBytesTowrite, bool bCangrow=true);
		bool		grow_incremental (u32 howManyBytesToAdd);
		bool		grow_up_to (u32 finalSize);

		/**
		 * @brief	append...
		 *  		funzionano come write solo che aggiornano [in_out_offset] */
		bool 		append (const void *src, u32 *in_out_offset, u32 nBytesTowrite, bool bCangrow=true);
		bool 		append_str (const char *s, u32 *in_out_offset, bool bCangrow=true);
						
						
		u32			get_total_size_allocated() const																	{ return allocatedSize; }
		Allocator*	get_allocator() const																				{ return allocator; }


		/**
		 * @brief	copy_from
		 * 			copia [nBytesToCopy] bytes di [src] a partire da [srcOffset] e li mette in this a partire da [dstOffset].
		 * 			Valgono le stesse considerazioni di read/write relativamente al fallimento della funzione */
		bool		copy_from (const BufferLinear &src, u32 srcOffset, u32 nBytesToCopy, u32 dstOffset, bool bCangrow=true);

		/**
		 * @brief	shrink
		 * 			riduce la dimensione del buffer allocato portandola a newSize e memcpyando tutti i dati fino a newSize.
		 * 			se viene indicato un newAllocator, allora si usa quello, altrimenti si usa il solito allocator*/
		void		shrink (u32 newSize, Allocator *newAllocator = NULL);

		u8*			_get_pointer (u32 pos) const																			{ assert(pos<allocatedSize); return &mem[pos]; }

		
			
	private:
		void		priv_free_cur_buffer ();

	private:
		Allocator	*allocator;
		u8			*mem;
		u32			allocatedSize;
		u8			bFreeMemBlock;
	};
} //namespace gos
#endif //_gosBufferLinear_h_