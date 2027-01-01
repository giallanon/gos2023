#ifndef _gosHandle_h_
#define _gosHandle_h_
#include "memory/gosMemory.h"

namespace gos
{
	/*******************************************************************
	 * 	HandleT
	 * 
	 *	E' un 32 bit diviso in 4 sezioni (detti canali):
	 *		A index 					=> identifica il numero massimo di handle allocabili
	 *		B chunk						=> vedi HandleList
	 *		C counter					=> quando un handle viene riciclato, il suo counter viene incrementato di 1 per generare un handle differente dal precedente
	 *		D pad 						=> servono da PAD per raggiungere un totale di 32bit
	 *
	 *	Incrementando il singolo canale, eventualmente il valore ripartira' da 0
	 *
	 *	A => con (A>0 && A <= 16) 	=> 2^A e' il num max di handle allocabili 
	 *	B => con (B>0 && B <= 16)	=> 2^B e' li num di chunck, ovvero quandi handle vengono allocati per ogni chunk (vedi HandleList<>)
	 *	C => con (C>0 && C <= 16)	=> 2^C e' la dimensione del [counter]. 
	 *
	 *  A + B + C == 32
	*/
	template<int A, int B, int C>
	struct HandleT
	{
	private:
		static const constexpr u32	D = 32 - (A + B + C);
		static const constexpr u32	MASKSHIFT_0 = D + C + B;
		static const constexpr u32	MASKSHIFT_1 = D + C;
		static const constexpr u32	MASKSHIFT_2 = D;
		static const constexpr u32	MASKSHIFT_3 = 0;

		static_assert (D < 32);
		static_assert (A + B + C + D == 32);
		static_assert (A>0 && A<=16);
		static_assert (B>0 && B<=16);
		static_assert (C>0 && C<=16);
		
		static const constexpr u32	MASK_0 = static_cast<u32> (((u64)((0x0000000000000001 << A) - 1) << (u64)MASKSHIFT_0) & 0x00000000FFFFFFFF);
		static const constexpr u32	MASK_1 = static_cast<u32> (((u64)((0x0000000000000001 << B) - 1) << (u64)MASKSHIFT_1) & 0x00000000FFFFFFFF);
		static const constexpr u32	MASK_2 = static_cast<u32> (((u64)((0x0000000000000001 << C) - 1) << (u64)MASKSHIFT_2) & 0x00000000FFFFFFFF);
		static const constexpr u32	MASK_3 = static_cast<u32> (((u64)((0x0000000000000001 << D) - 1) << (u64)MASKSHIFT_3) & 0x00000000FFFFFFFF);

	public:
		typedef HandleT<A, B, C> ThisHandle;

	public:
		static ThisHandle			INVALID()								{ static ThisHandle hINVALID; hINVALID.set_invalid(); return hINVALID; }
		
		static constexpr u8			getNumBitsIndex()						{ return A; }
		static constexpr u8			getNumBitsChunk()						{ return B; }
		static constexpr u8			getNumBitsCounter()						{ return C; }
		static constexpr u8			getNumBitsExtra()						{ return D; }
		
		static constexpr u32		getNumMaxHandle()						{ return (u32)(0x0001 << A); }
		static constexpr u32		getNumMaxChunk()						{ return (u32)(0x0001 << B); }
		static constexpr u32		getNumMaxCounter()						{ return (u32)(0x0001 << C); }
		static constexpr u32		getNumMaxHandlePerChunk()				{ return (getNumMaxHandle() >> B); }

	public:
					HandleT()								{ set_invalid(); }

		bool		operator== (const ThisHandle b) const  	{ return (id == b.id); }
		bool		operator!= (const ThisHandle b) const  	{ return (id != b.id); }
		int			compare (const ThisHandle b) const 		{ if (id==b.id) return 0; if (id>b.id) return 1; return -1; }
					
		void		set_invalid()							{ id = u32MAX; }
		bool		is_invalid() const						{ return (id == u32MAX); }
		bool		is_valid() const							{ return (id != u32MAX); }

		void		setFromU32 (u32 u)						{ id = u; }
		u32			viewAsU32() const						{ return id; }

		u32			get_indexValue() const					{ return ((id & MASK_0) >> MASKSHIFT_0); }
		u32			get_chunkValue() const					{ return ((id & MASK_1) >> MASKSHIFT_1); }
		u32			get_counterValue() const				{ return ((id & MASK_2) >> MASKSHIFT_2); }
		u32			get_extraValue() const						
					{ 
						if constexpr (D==0)
							return 0; 
						else 
							return ((id & MASK_3) >> MASKSHIFT_3); 
					}

		void		set_indexValue(u32 value)				{ id &= ~(MASK_0);  id |= ((value << MASKSHIFT_0) & MASK_0); }
		void		set_chunkValue(u32 value)				{ id &= ~(MASK_1);  id |= ((value << MASKSHIFT_1) & MASK_1); }
		void		set_counterValue(u32 value)				{ id &= ~(MASK_2);  id |= ((value << MASKSHIFT_2) & MASK_2); }
		void		set_extraValue(u32 value)					
					{ 
						if constexpr (D==0)
							return; 
						else 
						{
							id &= ~(MASK_3);
							id |= ((value << MASKSHIFT_3) & MASK_3); 
						}
					}

		u32			inc_indexValue()						{ u32 v = get_indexValue();  v++; set_indexValue(v); return get_indexValue(); }
		u32			inc_chunkValue()							{ u32 v = get_chunkValue();  v++; set_chunkValue(v); return get_chunkValue(); }
		u32			inc_counterValue()						{ u32 v = get_counterValue();  v++; set_counterValue(v); return get_counterValue(); }
		u32			inc_extraValue()
					{ 
						if constexpr (D==0)
							return 0; 
						else 
						{
							u32 v = get_extraValue();  
							v++; 
							set_extraValue(v); 
							return get_extraValue(); 
						}
					}


		u32			debug_getValueByIndex(u8 which) const 
		{ 
			switch (which)
			{
			case 0: return get_indexValue();
			case 1: return get_chunkValue();
			case 2: return get_counterValue();
			case 3: return get_extraValue();
			default: DBGBREAK; return 0;
			}
		}
		u32			debug_incValueByIndex(u8 which)
		{
			switch (which)
			{
			case 0: return inc_indexValue();
			case 1: return inc_chunkValue();
			case 2: return inc_counterValue();
			case 3: return inc_extraValue();
			default: DBGBREAK; return 0;
			}
		}
		void		debug_setValueByIndex(u8 which, u32 value)
		{
			switch (which)
			{
			case 0: set_indexValue(value); return;
			case 1: set_chunkValue(value); return;
			case 2: set_counterValue(value); return;
			case 3: set_extraValue(value); return;
			default: DBGBREAK;
			}
		}

	private:
		u32			id;
	};


	//#define GOS_DECL_HANDLE(A,B,C, HANDLE_TYPENAME)
	#define GOS_DECL_HANDLE(NUM_MAX_HANDLE, NUM_HANDLE_PER_CHUNK, HANDLE_TYPENAME)\
	struct HANDLE_TYPENAME\
	{ \
		static_assert(GOS_IS_POWER_OF_TWO((u32)NUM_MAX_HANDLE));\
		static_assert(GOS_IS_POWER_OF_TWO((u32)NUM_HANDLE_PER_CHUNK));\
	\
	public:\
		static constexpr u32 A = GOS_NUM_BIT_FOR_POWER_OF_TWO((u32)NUM_MAX_HANDLE);\
		static constexpr u32 B = GOS_NUM_BIT_FOR_POWER_OF_TWO((u32)(NUM_MAX_HANDLE / NUM_HANDLE_PER_CHUNK));\
		static constexpr u32 C = GOS_CLAMP((u32)(32 - (A+B)), (u32)16);\
	\
		typedef gos::HandleT<A,B,C> MYHANDLE_TYPE;\
	\
	public:\
		static HANDLE_TYPENAME		INVALID()								{ static HANDLE_TYPENAME hINVALID; hINVALID.set_invalid(); return hINVALID; }\
	\
		static constexpr u8			getNumBitsIndex()						{ return MYHANDLE_TYPE::getNumBitsIndex(); }\
		static constexpr u8			getNumBitsChunk()						{ return MYHANDLE_TYPE::getNumBitsChunk(); }\
		static constexpr u8			getNumBitsCounter()						{ return MYHANDLE_TYPE::getNumBitsCounter(); }\
		static constexpr u8			getNumBitsUser()						{ return MYHANDLE_TYPE::getNumBitsExtra(); }\
	\
		static constexpr u32		getNumMaxHandle()						{ return MYHANDLE_TYPE::getNumMaxHandle(); }\
		static constexpr u32		getNumMaxChunk()						{ return MYHANDLE_TYPE::getNumMaxChunk(); }\
		static constexpr u32		getNumMaxCounter()						{ return MYHANDLE_TYPE::getNumMaxCounter(); }\
		static constexpr u32		getNumMaxHandlePerChunk()				{ return MYHANDLE_TYPE::getNumMaxHandlePerChunk(); }\
	\
	public:\
		void		set_invalid()											{ _handle.set_invalid(); }\
		bool		is_invalid() const										{ return _handle.is_invalid(); }\
		bool		is_valid() const											{ return _handle.is_valid(); }\
	\
		bool		operator== (const HANDLE_TYPENAME b) const  			{ return (_handle == b._handle); }\
		bool		operator!= (const HANDLE_TYPENAME b) const  			{ return (_handle != b._handle); }\
		int			compare (const HANDLE_TYPENAME b) const					{ return (_handle.compare(b._handle)); }\
	\
		void		setFromU32 (u32 u)										{ _handle.setFromU32(u); }\
		u32			viewAsU32() const										{ return _handle.viewAsU32(); }\
	\
	public:\
		MYHANDLE_TYPE _handle;\
	};\



	/*******************************************************************
	 * HandleList
	 *
	 *	Mantiene un array di DATASTRUCT, ciascuno associato ad un HANDLE.
	 *	Dato una istanza di HANDLE, e' possibile risalire al DATASTRUCT ad esso associato tramite la fromHandleToPointer()
	 *
	 *	La composizione dell'HANDLE e' importante:
	 *		A	determina il numero massimo di HANDLE riservabili (2^A)
	 *		B	determina il numero di "chunk" usati per memorizzare tutti e (2^A) i DATASTRUCT.
				Se A=8 e B=3, allora abbiamo un massimo di 256 handle allocabili, da divire in 8 chunk.
				Essendo 256 gli handle allocabili, e' necessario riservare spazio per 256 strutture di tipo DATASTRUCT ma,
				invece di allocarle tutte e 256 in un colpo solo, ne alloco 256/(2^B), quindi 256/8 quindi 32.
				Quando i primi 32 sono tutti occupati, creo un secondo chunk da 32 e via dicendo fino ad un totale di 8 chunk da 32
	 */
	template <typename HANDLE, typename DATASTRUCT>
	class HandleList
	{
		static_assert (HANDLE::getNumBitsIndex() <= 16);
		static_assert (HANDLE::getNumBitsCounter() <= 16);

	public:
					HandleList()
					{
						allocator = NULL;
						chunkList = NULL;
					}
		
		bool		isAlreadySetup() const																		{ return (allocator != NULL);  }

		void		setup (Allocator *allocatorIN)
					{
						allocator = allocatorIN;
			
						constexpr u32 nChunk = HANDLE::getNumMaxChunk();
						chunkList = (sRecord**)GOSALIGNEDALLOC(allocator, nChunk * sizeof(sRecord*), alignof(sRecord*));
						firstFree = (u32*)GOSALLOC (allocator,sizeof(u32) * nChunk);
						for (u32 i = 0; i < nChunk; i++)
						{
							chunkList[i] = NULL;
							firstFree[i] = 0;
						}

						priv_allocChunk(0);
					}

		void		unsetup()
		{
			if (NULL == chunkList)
				return;
			constexpr u32 nChunk = HANDLE::getNumMaxChunk();

#ifdef _DEBUG
			//verifico che tutti gli handle siano stati rilasciati
			for (u32 i = 0; i < nChunk; i++)
			{
				if (NULL == chunkList[i])
					continue;
				u32 ct = 0;
				u32 free = firstFree[i];
				while (free != u16MAX)
				{
					free = chunkList[i][free].nextFree;
					ct++;
				}
				assert (ct == HANDLE::getNumMaxHandlePerChunk());
			}
#endif

			for (u32 i = 0; i < nChunk; i++)
				GOSFREE(allocator, chunkList[i]);
			GOSFREE(allocator, chunkList);
			GOSFREE(allocator, firstFree);
			chunkList = NULL;
		}

		DATASTRUCT*	reserve (HANDLE *out_handle)
		{
			constexpr u32 nChunk = HANDLE::getNumMaxChunk();
			for (u32 i = 0; i < nChunk; i++)
			{
				if (firstFree[i] != 0xFFFF)
				{
					if (NULL == chunkList[i])
						priv_allocChunk(i);

					const u32 indexReturned = firstFree[i];
					sRecord *ret = &chunkList[i][indexReturned];
					firstFree[i] = ret->nextFree;

					out_handle->_handle.setFromU32(0);
					out_handle->_handle.set_chunkValue(i);
					out_handle->_handle.set_indexValue(indexReturned);
					out_handle->_handle.set_counterValue(ret->curCounter);
					return &ret->userData;
				}
			}

			out_handle->set_invalid();
			return NULL;
		}

		void		release (HANDLE &handle)
		{
			sRecord *r = priv_getRecordFromHandle(handle);
			if (NULL == r)
			{
				DBGBREAK;
				handle.set_invalid();
				return;
			}

			const u32 chunk = handle._handle.get_chunkValue();
			const u32 index = handle._handle.get_indexValue();
			r->curCounter = (u16)handle._handle.inc_counterValue();
			r->nextFree = (u16)firstFree[chunk];
			handle.set_invalid();

			firstFree[chunk] = index;
		}

		bool		fromHandleToPointer (const HANDLE &h, DATASTRUCT* *out) const
					{
						sRecord *ret = priv_getRecordFromHandle(h);
						if (ret)
						{
							*out = &ret->userData;
							return true;
						}

						*out = NULL;
						return false;
					}


	private:
		struct sRecord
		{
			u16			curCounter;
			u16			nextFree;
			DATASTRUCT	userData;
		};

	private:
		void		priv_allocChunk(u32 which)
					{
						#ifdef _DEBUG
							constexpr u32 nChunk = HANDLE::getNumMaxChunk();
							assert(which < nChunk);
						#endif
						constexpr u32 nMaxHandlePerChunk = HANDLE::getNumMaxHandlePerChunk();
						assert(NULL==chunkList[which]);

						firstFree[which] = 0;
						chunkList[which] = (sRecord*)GOSALIGNEDALLOC(allocator, nMaxHandlePerChunk * sizeof(sRecord), alignof(sRecord));
						for (u32 i = 0; i < nMaxHandlePerChunk; i++)
						{
							chunkList[which][i].curCounter = 1;
							chunkList[which][i].nextFree = (u16)(i+1);
						}
						chunkList[which][nMaxHandlePerChunk-1].nextFree = 0xFFFF;
						
					}

		sRecord*	priv_getRecordFromHandle (const HANDLE &h) const
					{
						if (h.is_invalid())
							return NULL;
						const u32	chunk = h._handle.get_chunkValue();
						const u32	index = h._handle.get_indexValue();
						const u32	counter = h._handle.get_counterValue();

			#ifdef _DEBUG
						assert(chunk < HANDLE::getNumMaxChunk());
						assert(index < HANDLE::getNumMaxHandlePerChunk());
						assert(NULL != chunkList[chunk]);
			#endif
						if (counter != chunkList[chunk][index].curCounter)
							return NULL;
						return &chunkList[chunk][index];
					}

	private:
		Allocator	*allocator;
		sRecord		**chunkList;
		u32			*firstFree;
	};
} // namespace gos
#endif //_gosHandle_h_