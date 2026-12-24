#include "TTest.h"
#include "gosFreespaceTracker.h"

namespace test_allocTracker
{


namespace test1
{
    static constexpr u32    MAX_MEM = 32 * 1024 * 1024;
    static constexpr u32    NN = 40;

    gos::Random rnd(8734);

	u32 TO_ALLOC[NN];

	bool riservaSpazio (gos::FreespaceTracker &sm, u32 n, bool bFindBest, gos::FreespaceTracker::AllocInfo *out)
	{
		if ( sm.alloc (n, bFindBest, out))
		{
			sm.DEBUG_sanityCheck();
			return true;
		}

		sm.DEBUG_sanityCheck();
		return false;
	}

	void liberaSpazio (gos::FreespaceTracker &sm, gos::FreespaceTracker::AllocInfo &handle)
	{
		assert (handle.offset >= 0 && handle.size > 0);
		sm.free (handle);
		sm.DEBUG_sanityCheck();
	}

	void test1_mischia (u32 *indexes)
	{
		for (u32 t=0; t<NN; t++)
		{
			const u32 i1 = rnd.getU32(NN-1);
			const u32 i2 = rnd.getU32(NN-1);
			if (i1 != i2)
				GOSSWAP(indexes[i1], indexes[i2]);
		}
	}

    int test1 (gos::FreespaceTracker &sm, bool bFindBest, u32 *indexes)
	{
		gos::FreespaceTracker::AllocInfo aa[NN];

		u32 totFreeMem = MAX_MEM;
		for (u32 i=0; i<NN; i++)
		{
			const u32 i1 = indexes[i];
			TEST_ASSERT ( riservaSpazio (sm, TO_ALLOC[i1], bFindBest, &aa[i1]) );
			totFreeMem -= TO_ALLOC[i1];
			TEST_ASSERT (sm.get_num_free_bytes() == totFreeMem);
		}

		for (u32 i=0; i<NN; i++)
		{
			//verifico che lo spazio allocato non si sovrapponga ad altri gia' allocati
			u32 start = aa[i].offset;
			u32 end = aa[i].offset + aa[i].size - 1;
			for (u32 i1=0; i1<NN; i1++)
			{
				if (i1 == i)
					continue;
				const u32 s1 = aa[i1].offset;
				const u32 s2 = s1 + aa[i1].size -1;
				TEST_FAIL_IF (start >= s1 && start <= s2);
				TEST_FAIL_IF (end >= s1 && end <= s2);
			}
		}

		//free in ordrine causale
		test1_mischia (indexes);
		for (u32 i=0; i<NN; i++)
		{
			const u32 i1 = indexes[i];
			liberaSpazio (sm, aa[i1]);
			totFreeMem += TO_ALLOC[i1];
			TEST_ASSERT (sm.get_num_free_bytes() == totFreeMem);
		}

		TEST_ASSERT (sm.get_num_free_bytes() == MAX_MEM);


		//adesso faccio un po di alloc e poi un po di free, un po' di alloc e poi un po di free
		totFreeMem = MAX_MEM;
		for (u32 i=0; i<NN; i++)
		{
			const u32 i1 = indexes[i];
			TEST_ASSERT ( riservaSpazio (sm, TO_ALLOC[i1], bFindBest, &aa[i1]) );
			totFreeMem -= TO_ALLOC[i1];
			TEST_ASSERT (sm.get_num_free_bytes() == totFreeMem);

			if (rnd.get01() > 0.7f)
			{
				//faccio un po' di free
				for (u32 i2=0; i2<i; i2++)
				{
					const u32 i1 = indexes[i2];
					if (aa[i1].size > 0)
					{
						if (rnd.get01() > 0.3f)
						{
							liberaSpazio (sm, aa[i1]);
							aa[i1].size = 0;
							totFreeMem += TO_ALLOC[i1];
							TEST_ASSERT (sm.get_num_free_bytes() == totFreeMem);
						}
					}
				}
			}
		}

		//free di quello rimasto
		test1_mischia (indexes);
		for (u32 i=0; i<NN; i++)
		{
			const u32 i1 = indexes[i];
			if (aa[i1].size)
			{
				liberaSpazio (sm, aa[i1]);
				totFreeMem += TO_ALLOC[i1];
				TEST_ASSERT (sm.get_num_free_bytes() == totFreeMem);
			}
		}

		TEST_ASSERT (sm.get_num_free_bytes() == MAX_MEM);
        return 0;
	}

    int testMe (bool bFindBest)
    {
        for (u32 i=0; i<NN; i++)
            TO_ALLOC[i] = 1 + rnd.getU32(100);

        gos::FreespaceTracker sm;
        gos::FreespaceTracker::AllocInfo h1, h2;
        sm.setup (MAX_MEM, 1);

        
	    TEST_ASSERT ( riservaSpazio (sm, 1, bFindBest, &h1) );
	    liberaSpazio (sm, h1);
        TEST_ASSERT (sm.get_num_allocated_bytes() == 0);

	    TEST_ASSERT ( riservaSpazio (sm, MAX_MEM, bFindBest, &h1) );
	    liberaSpazio (sm, h1);
        TEST_ASSERT (sm.get_num_allocated_bytes() == 0);

	    TEST_ASSERT ( riservaSpazio (sm, 1, bFindBest, &h1) );
	    TEST_ASSERT ( !riservaSpazio (sm, MAX_MEM, bFindBest, &h2) );
	    TEST_ASSERT ( riservaSpazio (sm, MAX_MEM-1, bFindBest, &h2) );
	    liberaSpazio (sm, h1);
	    liberaSpazio (sm, h2);

        TEST_ASSERT (sm.get_num_allocated_bytes() == 0);



        u32 indexes[NN];
        for (u32 i=0; i<NN; i++)
            indexes[i] = i;
        for (u32 i=0; i< 10000; i++)
        {
            TEST_ASSERT( test1 (sm, bFindBest, indexes) );
            test1_mischia (indexes);
        }

        return 0;
    }

    


    int run()
    {
        TEST_ASSERT (testMe(true));
        TEST_ASSERT (testMe(false));
        return 0;
    }
} //namespace test1

} //namespace test_allocTracker


//********************************+
void testFreespaceTracker (Tester &tester)
{
    tester.run("FreespaceTracker::test1", test_allocTracker::test1::run);
}