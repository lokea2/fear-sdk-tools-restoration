/* HKSORT.H (WorldPacker Havok, PC build): hkAlgorithm's quick sort, as in the
   Havok SDK's hkSort.inl (the 2004 build swaps through the array directly,
   without the later SDK's element references). */

#ifndef HKSORT_H
#define HKSORT_H

#include "hkbasedefs.h"

namespace hkAlgorithm
{
	template <typename T>
	HK_FORCE_INLINE void __cdecl swap(T &x, T &y)
	{
		T t(x);
		x = y;
		y = t;
	}

	template <typename T, typename L>
	void __cdecl quickSortRecursive(T *pArr, int d, int h, L cmpLess)
	{
		int i, j;
		HK_ALIGN16(T str);
	begin:
		i = h;
		j = d;

		str = pArr[(d + h) >> 1];

		do
		{
			while (cmpLess(pArr[j], str))
			{
				j++;
			}
			while (cmpLess(str, pArr[i]))
			{
				i--;
			}

			if (i >= j)
			{
				if (i != j)
				{
					HK_ALIGN16(T zal);
					zal = pArr[i];
					pArr[i] = pArr[j];
					pArr[j] = zal;
				}

				i--;
				j++;
			}
		}
		while (j <= i);

		if (d < i)
		{
			quickSortRecursive(pArr, d, i, cmpLess);
		}

		if (j < h)
		{
			d = j;
			goto begin;
		}
	}

	template <typename T, typename L>
	HK_FORCE_INLINE void __cdecl quickSort(T *pArr, int iSize, L cmpLess)
	{
		if (iSize > 1)
		{
			int low = 0;
			int high = iSize - 1;
			quickSortRecursive(pArr, low, high, cmpLess);
		}
	}
}

#endif
