#include "gosFreespaceTracker2D.h"
#include "gosBit.h"

using namespace gos;


//**********************************************************
void FreespaceTracker2D::setup (Allocator *allocatorIN, u32 dimxIN, u32 dimyIN, u8 granularityIN)
{
	assert (dimxIN && dimxIN < 0xffff && dimyIN && dimyIN < 0xffff && granularityIN && allocatorIN);
	unsetup();
	allocator = allocatorIN;
	granularity = granularityIN;
	original_dimx = (u16)dimxIN;
	original_dimy = (u16)dimyIN;

	/*	per questioni di ottimizzazione, e' bene che dimxIN/dimyIN siano un multiplo di granularityIN.
		Diversamente parte dello spazio non sarà mai allocato. Per es. con dimx=5 e gran=2, le possibili
		allocazioni sono in x=0 e x=2 e le possibili dimensioni allocabili sono dimx=2 e dimx=4
		Nella migliore ipotesi quindi, alloco un rect con x1=0 e dimx=4. Di fatto, il bit 5 non viene mai sfruttato.
		Non è obbligatorio che gran sia multiplo di dimx/y, pero' è consigliato quindi in fase di debug ci sono delle
		assert che mi ricordano sta cosa
	*/
#ifdef _DEBUG
	assert (dimxIN % granularityIN == 0);
	assert (dimyIN % granularityIN == 0);
#endif
	quanti_bit_per_x = (u16) (dimxIN / granularityIN);
	assert (quanti_bit_per_x);

	allocated_dimx_in_byte = quanti_bit_per_x / 8;
	if (allocated_dimx_in_byte * 8 < quanti_bit_per_x)
		++allocated_dimx_in_byte;

	allocated_dimy_in_byte = (u16)(dimyIN  / granularityIN);
	assert (allocated_dimy_in_byte);


	allocateBufferSizeInByte = allocated_dimx_in_byte * allocated_dimy_in_byte;
	buffer = GOSALLOCT(u8*, allocator, allocateBufferSizeInByte);
	reset();
}


//**********************************************************
void FreespaceTracker2D::unsetup()
{
	if (buffer)
	{
		GOSFREE (allocator, buffer);
		allocator = NULL;
		buffer = NULL;
	}
	granularity=0;
	original_dimx = original_dimy = allocated_dimx_in_byte = allocated_dimy_in_byte = 0; 
	allocateBufferSizeInByte = 0;
	quanti_bit_per_x = 0;
}

//**********************************************************
u32 FreespaceTracker2D::priv_fromRealDimToGranulatedDim (u32 c) const
{ 
	u32 ret = c / granularity; 
	if (ret * granularity < c)
		++ret;
	return ret;
}


//**********************************************************
void FreespaceTracker2D::free (u32 x, u32 y, u32 dimx, u32 dimy)
{
	assert (dimx && dimy);
	assert (x % granularity == 0);		//dato che x,y li ho ritornati io con la alloc(), devono essere multipli di granularity
	assert (y % granularity == 0);
	assert (x + dimx <= original_dimx);
	assert (y + dimy <= original_dimy);

	const u32 gx = priv_fromRealDimToGranulatedDim (x);
	const u32 gy = priv_fromRealDimToGranulatedDim (y);
	const u32 gdx = priv_fromRealDimToGranulatedDim (dimx);
	const u32 gdy = priv_fromRealDimToGranulatedDim (dimy);

	assert (gx + gdx <= quanti_bit_per_x);
	assert (gy + gdy <= allocated_dimy_in_byte);


	u8 *p = &buffer[gy*allocated_dimx_in_byte];
	for (u32 i=0; i<gdy; i++)
	{
		for (u32 ix = 0; ix < gdx; ix++)
			gos::bit::clear_MSB_LSB (p, allocated_dimx_in_byte, gx + ix);
		p += allocated_dimx_in_byte;
	}
}

/**********************************************************
 * le coordinate sono già nella versione granularizzata
 */
bool FreespaceTracker2D::priv_doesFitHereWithGranularity (i32 gx, u32 gy, u32 gdx, u32 gdy) const
{
	assert (gy + gdy <= allocated_dimy_in_byte && gx + gdx <= quanti_bit_per_x);
	
	u8 *p = &buffer[gy * allocated_dimx_in_byte];
	while (gdy--)
	{
		if (!bit::isSequenceOfZERO_MSB_LSB (p, allocated_dimx_in_byte, gx, gdx))
			return false;
		p += allocated_dimx_in_byte;
	}
	return true;
}

//**********************************************************
bool FreespaceTracker2D::alloc (u32 dimxIN, u32 dimyIN, u32 *outX, u32 *outY)
{
	assert (dimxIN && dimyIN);
	assert (dimxIN <= original_dimx);
	assert (dimyIN <= original_dimy);
	const u32 gdx = priv_fromRealDimToGranulatedDim (dimxIN);
	const u32 gdy = priv_fromRealDimToGranulatedDim (dimyIN);
	assert (gdx <= quanti_bit_per_x);
	assert (gdy <= allocated_dimy_in_byte);


	const u32 gyEnd =  allocated_dimy_in_byte - gdy;
	const u32 gxEnd =  quanti_bit_per_x - gdx;
	u8 *p = buffer;
	for (u32 gy=0; gy<=gyEnd; gy++)
	{
		u32 gx = 0;
		while (gx <= gxEnd)
		{
			gx = bit::findFirstSequenceOfZERO_MSB_LSB (p, allocated_dimx_in_byte, gx, gdx);
			if (gx != u32MAX)
			{
				if (gx + gdx <= quanti_bit_per_x)
				{
					if (priv_doesFitHereWithGranularity (gx, gy+1, gdx, gdy-1))
					{
						*outX = gx * granularity;
						*outY = gy * granularity;

						//fillo di 1 il rect occupato
						for (u32 i=0; i<gdy; i++)
						{
							for (u32 ix = 0; ix < gdx; ix++)
								bit::set_MSB_LSB (p, allocated_dimx_in_byte, gx + ix);
							p += allocated_dimx_in_byte;
						}
						return true;
					}
				}
				++gx;
			}
		}
		p += allocated_dimx_in_byte;
	}

	return false;
}