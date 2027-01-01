#ifndef _gosArray_h_
#define _gosArray_h_
#include "gosBufferLinear.h"

namespace gos
{
	/*===============================================================================
	 * Array
	 */
	template <typename T> 
	class Array
	{
	public:
		typedef bool (*BubblesortFn) (const T &a, const T &b);
					//ritorna true se devo swappare a con b

	public:
						Array  ()																						{ nElem = nallocati = 0; }
						~Array()																						{ unsetup(); }

						//======================================= memory
		void			setup_with_base (void *startingBlock, u32 sizeOfStartingBlock, Allocator *backingallocator)		{ memBlock.setup_with_base (startingBlock, sizeOfStartingBlock, backingallocator); nallocati=sizeOfStartingBlock/sizeof(T); }
		void			setup (Allocator *backingallocator, u32 prealloc=0)												{ memBlock.setup (backingallocator, prealloc*sizeof(T)); nallocati=prealloc; }
		void			unsetup ()																						{ priv_Destruct (0, nElem); memBlock.unsetup(); nElem = nallocati = 0; }
		void			prealloc (u32 n)																				{ priv_grow (n); }


						//======================================= get / set
		T&				append (const T& t)																				{ T *ret = priv_insert(nElem);  (*ret)=t; return *ret; }
        T&				operator[] (u32 i)																				{ assert(i>=0); return *priv_insert(i); }
		T&				getElem (u32 i)																					{ assert(i<nElem && i>=0);	return * reinterpret_cast<T*>(memBlock._get_pointer(i *sizeof(T))); }
        const T&		operator() (u32 i)	const																		{ assert(i<nElem && i>=0);	return * reinterpret_cast<T*>(memBlock._get_pointer(i *sizeof(T))); }
        const T&		queryElem (u32 i)	const																		{ assert(i<nElem && i>=0);	return * reinterpret_cast<T*>(memBlock._get_pointer(i *sizeof(T))); }


						//======================================= copy
		void			copy_from (const Array<T> &source)
						{
							reset();
							prealloc (source.nElem);
							for (u32 i=0; i<source.nElem; i++)
								(*this)[i] = source(i);
						}


						//======================================= fn
		void			reset()																							{ trunc(0); }
		void			trunc (u32 quantiElementiLascio)																{ assert (quantiElementiLascio<=nElem); priv_Destruct (quantiElementiLascio, nElem-quantiElementiLascio); nElem = quantiElementiLascio; }
		void			insertAt (u32 i, const T& t)
						{
							if (i == nElem)
								append(t);
							else if (i < nElem)
							{
								shiftaAvanti (i, 1);
								T *ret = priv_insert(i);
								(*ret) = t;
							}
				#ifdef _DEBUG
							else
							{
                                assert(false); //equivalente a DBGBREAK
							}
				#endif
						}

		void			remove (u32 i)																					{ removeFromTo(i,1); }
		void			removeFromTo (u32 iFrom, u32 iHowMany)															{ assert (nElem>0 && iHowMany>0 && iFrom+iHowMany<=nElem); shiftaIndietro(iFrom, iHowMany); }

		void			swap (u32 i1, u32 i2)
						{
							assert (i1<nElem && i2<nElem);
							if (i1==i2)
								return;

							T temp;
							temp = getElem(i1);
							getElem(i1) = getElem(i2);
							getElem(i2) = temp;
						}

						//prende l'elemento i-esimo e lo "rimuove" semplicemente copiandoci
						//al suo posto l'ultimo elemento
		void			removeAndSwapWithLast (u32 i)
						{
							assert (nElem>0 && i<nElem);
							if (i < nElem-1)
								getElem(i) = getElem(nElem-1);
							priv_Destruct (nElem-1, 1);
							--nElem;
						}

		u32				simpleSearch (const T &tofind) const
						{
							for (u32 i=0; i<nElem; i++)
								if (*memBlock._get_pointer(i *sizeof(T)) == tofind)
									return i;
							return u32MAX;
						}

						// muove tutti gli elementi dell'array a partire a "aPartireDa" (compreso) di "diQuanto" posizioni in avanti
		void			shiftaAvanti (u32 aPartireDa, u32 diQuanto)
						{
							assert (aPartireDa<nElem && diQuanto>0);
							priv_grow (nElem+diQuanto);
							const u32 nElementiDaMuovere = nElem-aPartireDa;
							for (u32 i=0; i<diQuanto; i++)
								priv_insert(nElem);

							/*	0 1 2 3 4 5 6 7 8 9
								a b c d e f g h
								a b c d e f g h X Y
								a b X Y c d w f g h 
							*/
							u32 last = nElem-1;
							for (u32 i=0; i<nElementiDaMuovere; i++)
							{
								getElem(last) = getElem(last - diQuanto);
								last--;
							}

							//devo distruggere e ricreare <nElementiDaMuovere> elementi nuovi
							u32 ct = aPartireDa * sizeof(T);
							for (u32 i=0; i<diQuanto; i++)
							{
								T *t = reinterpret_cast<T*>(memBlock._get_pointer(ct));
								t->~T();
								::new (memBlock._get_pointer(ct)) T();
								ct += sizeof(T);
							}
						}

						// muove tutti gli elementi dell'array a partire a "aPartireDa" (compreso) di "diQuanto" posizioni indietro
		void			shiftaIndietro (u32 aPartireDa, u32 diQuanto)
						{
							assert (aPartireDa<nElem && aPartireDa>0 && diQuanto>0 && diQuanto<=aPartireDa);
							priv_Destruct (aPartireDa-diQuanto, diQuanto);

							const u32 nElementiDaMuovere = nElem-aPartireDa;
							for (u32 i=0; i<nElementiDaMuovere; i++)
								getElem(aPartireDa+i) = getElem(aPartireDa+diQuanto+i);
							nElem -= diQuanto;
						}

						template<typename LAMBDA>
		void			bubbleSort (LAMBDA&& cmpFn)
						{
							u32 n = get_num();
							if (n < 2)
								return;

							bool bEsci = false;
							while (bEsci == false)
							{
								--n;
								bEsci = true;
								u32 ct = 0;
                                T *t1 = reinterpret_cast<T*>(memBlock._get_pointer(ct));
								for (u32 i=0; i<n; i++)
								{
									ct+=sizeof(T);
                                    T *t2 = reinterpret_cast<T*>(memBlock._get_pointer(ct));
									if (cmpFn(*t1, *t2))
									{
										bEsci = false;
										swap (i, i+1);
									}
									t1 = t2;
								}
							}
						}						

						//===================== query
		u32				get_num()	const										{ return nElem; }
		u32				getNAllocatedElem() const								{ assert (nallocati*sizeof(T) <= memBlock.get_total_size_allocated()); return nallocati; }
		Allocator*		get_allocator() const									{ return memBlock.get_allocator(); }

				

	private:
		void			priv_grow (u32 nuovoNumMaxDiElementi)
						{
							if (nuovoNumMaxDiElementi <= nallocati)
								return;
#ifdef _DEBUG
							assert(memBlock.grow_up_to (nuovoNumMaxDiElementi * sizeof(T)));
#else
							memBlock.grow_up_to (nuovoNumMaxDiElementi * sizeof(T));
#endif
							nallocati = nuovoNumMaxDiElementi; 
						}

		void			priv_Construct (u32 iFrom, u32 n)
						{
							u32 ct = iFrom * sizeof(T);
							while (n--)
							{
                                ::new (memBlock._get_pointer(ct)) T();
								ct += sizeof(T);
							}
						}

		void			priv_Destruct (u32 iFrom, u32 n)
						{
							u32 ct = iFrom * sizeof(T);
							while (n--)
							{
                                T *t = reinterpret_cast<T*>(memBlock._get_pointer(ct));
								t->~T();
								ct += sizeof(T);
							}
						}

		T*				priv_insert (u32 atPos)
						{
							if (nallocati < 2)
								priv_grow(32);
							while (atPos >= nallocati)
								priv_grow(nallocati + nallocati/2);

#ifdef _DEBUG
                            debugArray = reinterpret_cast<T*>(memBlock._get_pointer(0));
#endif
							if (atPos >= nElem)
							{
								priv_Construct (nElem, atPos+1-nElem);
								nElem = atPos+1;
							}

                            return reinterpret_cast<T*>(memBlock._get_pointer((atPos) * sizeof(T)));
						}

	private:
		BufferLinear		memBlock;
		u32					nElem;
		u32					nallocati;

#ifdef _DEBUG
		const T*			debugArray;
#endif
	};
	
} //namespace gos
#endif	//_gosArray_h_
