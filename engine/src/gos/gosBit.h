#ifndef _gosBit_h_
#define _gosBit_h_
#include "gosEnumAndDefine.h"

namespace gos
{
	class Allocator;	//fwd

	/**
	 * @brief Manipolazione di BIT 
	 * Settano/resettano il bit in posizione [pos].
	 * [pos] == 0  => LSBit
	*/        
	void    bitZERO  (void *dst, u32 sizeof_dst);
	void    bitSET (void *dst, u32 sizeof_dst, u32 pos);
	void    bitCLEAR (void *dst, u32 sizeof_dst, u32 pos);
	bool    isBitSET (const void *src, u32 sizeof_src, u32 pos);

	//spèecializzazione per un singolo u32
	void    bit32SET (u32 *dst, u32 pos);
	void    bit32CLEAR (u32 *dst, u32 pos);
	bool    isBit32SET (u32 src, u32 pos);


	namespace bit
	{
		/*
		 * 	Il bit 0 e' il primo bit a sinistra (MSB)
		*/        
		void 	set_MSB_LSB (void *dst, u32 sizeof_dst, u32 pos);
		void 	clear_MSB_LSB (void *dst, u32 sizeof_dst, u32 pos);
		bool    is_set_MSB_LSB (const void *src, u32 sizeof_src, u32 pos);
		
		void	setMany_MSB_LSB	 (void *dst, u32 sizeof_dst, u32 pos, u32 nBitToSet);
		void	clearMany_MSB_LSB (void *dst, u32 sizeof_dst, u32 pos, u32 nBitToClear);	

		/**
		 * @brief 	find_first..
		 * 			ritorna il primo bit a zero/uno. La ricerca parte dal bit <pos>
		 * 			ritorna u32MAX se non trova nessun bit a zero/uno
		 * 
		 * 			Il bit 0 e' il primo bit a sinistra (MSB)
		*/        
		u32		findFirstZERO_MSB_LSB (const void *src, u32 sizeof_src, u32 pos);
		u32		findFirstONE_MSB_LSB (const void *src, u32 sizeof_src, u32 pos);


		/**
		 * @brief 	isSequenceOf..
		 * 			ritorna true se i primi <nBitToCheck> a partire dal bit <pos> (compreso) sono tutti ZERO/ONE
		 * 
		 * 			Il bit 0 e' il primo bit a sinistra (MSB)
		*/        
		bool	isSequenceOfZERO_MSB_LSB (const void *src, u32 sizeof_src, u32 pos, u32 nBitToCheck);
		bool	isSequenceOfONE_MSB_LSB (const void *src, u32 sizeof_src, u32 pos, u32 nBitToCheck);

		/**
		 * @brief 	findFirstSequenceOf..
		 * 			cerca una sequenza di <nBitToFind> tutti a zero/uno e, se la trova, ritorna il bit di partenza della sequenza.
		 * 			La ricerca parte dal bit <pos>.
		 * 			Ritorna u32MAX se non trova la sequenza
		 * 
		 * 			Il bit 0 e' il primo bit a sinistra (MSB)
		*/        
		u32		findFirstSequenceOfZERO_MSB_LSB (const void *src, u32 sizeof_src, u32 pos, u32 nBitToFind);
		u32		findFirstSequenceOfONE_MSB_LSB (const void *src, u32 sizeof_src, u32 pos, u32 nBitToFind);

	} //namespace bit



	/**
	 * @brief Manipolazione di BYTE 
	 * setta/resetta il byte posizione [pos].
	 * [pos] == 0  => LSB
	*/        
	void    byte32SET (u32 *dst, u8 value, u32 pos);
	u8      byte32GET (u32 src, u32 pos);    



	/**
	 * @brief un U64 usato a mo' di bitflag
	 */
	struct Flag64
	{
	public:
		void 	zero()									{ flag = 0; }
		void 	setAll()								{ flag = u64MAX; }
		void 	set (u32 pos)							{ assert (pos < 64); flag |= ((u64)1 << pos); }
		void 	clear (u32 pos)                       	{ assert (pos < 64); flag &= ~(((u64)1 << pos)); }
		bool 	isBitSet (u32 pos) const				{ assert (pos < 64); return ((flag & ((u64)1 << pos)) != 0); }
		bool 	isZero() const							{ return (flag==0); }

		bool	operator== (const Flag64& b) const		{ return flag == b.flag; }
		bool	operator!= (const Flag64& b) const		{ return flag != b.flag; }

		u64		getBitmask() const						{ return flag; }
		void	setBitmask(u64 bitmask)					{ flag = bitmask; }

	private:
		u64 	flag;
	};

	/**
	 * @brief un U32 usato a mo' di bitflag
	 */
	struct Flag32
	{
	public:
		void 	zero()									{ flag = 0; }
		void 	setAll()								{ flag = u32MAX; }
		void 	set (u32 pos)							{ assert (pos < 32); flag |= (0x00000001 << pos); }
		void 	clear (u32 pos)                       	{ assert (pos < 32); flag &= ~((0x00000001 << pos)); }
		bool 	isBitSet (u32 pos) const				{ assert (pos < 32); return ((flag & (0x00000001 << pos)) != 0); }
		bool 	isZero() const							{ return (flag==0); }

		bool	operator== (const Flag32& b) const		{ return flag == b.flag; }
		bool	operator!= (const Flag32& b) const		{ return flag != b.flag; }

		u32		getBitmask() const 						{ return flag; }
		void	setBitmask(u32 bitmask)					{ flag = bitmask; }

	private:
		u32 	flag;
	};



	/**
	 * @brief un U16 usato a mo' di bitflag
	 */
	struct Flag16
	{
	public:
		void 	zero()									{ flag = 0; }
		void 	setAll()								{ flag = u16MAX; }
		void 	set (u32 pos)							{ assert (pos < 16); flag |= (0x00001 << pos); }
		void 	clear (u32 pos)                       	{ assert (pos < 16); flag &= ~((0x00001 << pos)); }
		bool 	isBitSet (u32 pos) const				{ assert (pos < 16); return ((flag & (0x00001 << pos)) != 0); }
		bool 	isZero() const							{ return (flag==0); }

		bool	operator== (const Flag16& b) const		{ return flag == b.flag; }
		bool	operator!= (const Flag16& b) const		{ return flag != b.flag; }

		u16		getBitmask() const						{ return flag; }
		void	setBitmask(u16 bitmask)					{ flag = bitmask; }

	private:
		u16 	flag;
	};



	/**
	 * @brief un U8 usato a mo' di bitflag
	 */
	struct Flag8
	{
	public:
		void 	zero()									{ flag = 0; }
		void 	setAll()								{ flag = 0xff; }
		void 	set (u32 pos)							{ assert (pos < 8); flag |= (0x01 << pos); }
		void 	clear (u32 pos)                       	{ assert (pos < 8); flag &= ~((0x01 << pos)); }
		bool 	isBitSet (u32 pos) const				{ assert (pos < 8); return ((flag & (0x01 << pos)) != 0); }
		bool 	isZero() const							{ return (flag==0); }

		void	operator|= (const Flag8& b)				{ flag |= b.flag; }
		void 	operator&= (const Flag8& b)				{ flag &= b.flag; }

		bool	operator== (const Flag8& b) const		{ return flag == b.flag; }
		bool	operator!= (const Flag8& b) const		{ return flag != b.flag; }
		
		u8 		getBitmask() const 						{ return flag; }
		void	setBitmask(u8 bitmask)					{ flag = bitmask; }

	private:
		u8 		flag;
	};				

       
} //namespace gos

#endif //_gosBit_h_