// Havok (third-party physics library): the terms of a splitting plane's cost.
#include <math.h>
#include "mopp_compiler_parts.h"

// @retail 0x100717f0
hkReal hkMoppCostFunction::get_extent(const mopp_split_candidate *c) const
{
	return c->axis->extent;
}

// @retail 0x10071800
hkReal hkMoppCostFunction::balance_cost(const mopp_split_candidate *c) const
{
	hkReal x = (hkReal)fabs((hkReal)(c->left_primitives - c->right_primitives)) * c->primitive_scale;
	if (c->left_count < c->right_count)
	{
		x = (x - 0.75f) * 6.0f;
		if (x < 0)
		{
			return 0;
		}
	}
	else
	{
		x = x * x;
	}
	hkReal x4 = x * x * x * x;
	return x4 * weights.plane_distance;
}

// @retail 0x10071860
hkReal hkMoppCostFunction::low_plane_cost(const mopp_split_candidate *c) const
{
	hkReal center = (c->max + c->min) * 0.5f;
	hkReal d = c->low_plane - center;
	hkReal scale;
	if (c->left_count < c->right_count)
	{
		hkReal extent = c->max - c->min;
		scale = 1.0f / (extent + hkMath::min2(weights.interval_size, extent));
	}
	else
	{
		scale = c->scale;
	}
	d *= scale;
	if (d < 0)
	{
		return 0;
	}
	hkReal d2 = d * d;
	hkReal d4 = d2 * d2;
	hkReal d8 = d4 * d4;
	return (d8 * 1500.0f + d4 * 3.0f + d2 * 2.9f) * weights.num_unbalanced;
}

// @retail 0x100718f0
hkReal hkMoppCostFunction::high_plane_cost(const mopp_split_candidate *c) const
{
	hkReal center = (c->max + c->min) * 0.5f;
	hkReal d = c->high_plane - center;
	hkReal scale;
	if (c->left_count < c->right_count)
	{
		hkReal extent = c->max - c->min;
		scale = 1.0f / (extent + hkMath::min2(weights.interval_size, extent));
	}
	else
	{
		scale = c->scale;
	}
	d *= scale;
	if (d > 0)
	{
		return 0;
	}
	hkReal d2 = d * d;
	hkReal d4 = d2 * d2;
	hkReal d8 = d4 * d4;
	return (d8 * 1500.0f + d4 * 3.0f + d2 * 2.9f) * weights.num_unbalanced;
}
