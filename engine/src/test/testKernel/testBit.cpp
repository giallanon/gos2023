#include "TTest.h"
#include "gosBit.h"

using namespace gos;

namespace test_bit
{

	
//****************************************************
int test1()
{
	const u32	NBYTE = 32;
	const u32	NBIT = NBYTE * 8;
	u8			buffer[NBYTE];

	//setto un bit alla volta e verifico che sia l'unico bit settato nel buffer
	for (u32 i=0; i<NBIT; i++)
	{
		bitZERO (buffer, NBYTE);
		bitSET (buffer, NBYTE, i);

		for (u32 i2=0; i2<NBIT; i2++)
		{
			if (i2 == i)
			{
				TEST_ASSERT (isBitSET (buffer, NBYTE, i2));
			}
			else
			{
				TEST_ASSERT (!isBitSET (buffer, NBYTE, i2));
			}
		}
	}

	//setto un bit alla volta e verifico che i primi i-bit siano gli unici settati
	bitZERO (buffer, NBYTE);
	for (u32 i=0; i<NBIT; i++)
	{
		bitSET (buffer, NBYTE, i);

		for (u32 i2=0; i2<NBIT; i2++)
		{
			if (i2 <= i)
			{
				TEST_ASSERT (isBitSET (buffer, NBYTE, i2));
			}
			else
			{
				TEST_ASSERT (!isBitSET (buffer, NBYTE, i2));
			}
		}
	}	

	//test dei setMANY
	const u32 SEQ_LEN = 6;
	for (u32 i=0; i<NBIT-SEQ_LEN; i++)
	{
		bitZERO (buffer, NBYTE);
		bit::setMany_MSB_LSB (buffer, NBYTE, i, SEQ_LEN);

		TEST_ASSERT ( bit::findFirstSequenceOfONE_MSB_LSB (buffer, NBYTE, 0, SEQ_LEN) == i);
		TEST_ASSERT ( bit::findFirstSequenceOfONE_MSB_LSB (buffer, NBYTE, i, SEQ_LEN) == i);
		if (i != NBIT-SEQ_LEN-1)
		{
			TEST_ASSERT ( u32MAX == bit::findFirstSequenceOfONE_MSB_LSB (buffer, NBYTE, i+1, SEQ_LEN));
		}
	}

	for (u32 i=0; i<NBIT-SEQ_LEN; i++)
	{
		bit::setMany_MSB_LSB (buffer, NBYTE, 0, NBIT);
		bit::clearMany_MSB_LSB (buffer, NBYTE, i, SEQ_LEN);

		TEST_ASSERT ( bit::findFirstSequenceOfZERO_MSB_LSB (buffer, NBYTE, 0, SEQ_LEN) == i);
		TEST_ASSERT ( bit::findFirstSequenceOfZERO_MSB_LSB (buffer, NBYTE, i, SEQ_LEN) == i);
		if (i != NBIT-SEQ_LEN-1)
		{
			TEST_ASSERT ( u32MAX == bit::findFirstSequenceOfZERO_MSB_LSB (buffer, NBYTE, i+1, SEQ_LEN));
		}
	}

	return 0;
}	


} //namespace test_bit



//********************************+
void testBit (Tester &tester)
{
   tester.run("testBits::test1", test_bit::test1);
}