// Havok (third-party physics library): the cost the MOPP tree builder gives a
// splitting plane.
#include "mopp_compiler_parts.h"

// @retail 0x10071980
hkMoppCostFunction::hkMoppCostFunction(const hkMoppSplitCostParams &w)
	: hkReferencedObject(hkReferencedObject::COUNT_UNTOUCHED), weights(0)
{
	weights = w;
}

// @retail 0x10071a00
hkReal hkMoppCostFunction::cost(const mopp_split_candidate *c) const
{
	mopp_cost_terms terms;
	terms.low_plane = low_plane_cost(c);
	hkReal extent = get_extent(c);
	hkReal rightness = c->max_key - c->min_key < 16 ? weights.plane_rightness * -0.03f : 0.0f;
	return terms.low_plane + (extent + rightness);
}

// @retail 0x10071a60
hkReal hkMoppCostFunction::plane_cost(const mopp_split_candidate *c) const
{
	mopp_cost_terms terms;
	terms.high_plane = high_plane_cost(c);
	terms.balance = balance_cost(c);
	terms.split = c->split_primitives * c->primitive_scale * weights.primitive_split * 5.0f;
	terms.plane_spread = (c->high_plane - c->low_plane) * c->scale * weights.primitive_id_spread;
	return terms.high_plane + (terms.balance + (terms.plane_spread + terms.split));
}

// @retail 0x10071ab0
void hkMoppCostFunction::breakdown(const mopp_split_candidate *c, mopp_cost_terms *out) const
{
	out->low_plane = low_plane_cost(c);
	out->high_plane = high_plane_cost(c);
	out->balance = balance_cost(c);
	out->split = c->split_primitives * c->primitive_scale * weights.primitive_split * 5.0f;
	out->plane_spread = (c->high_plane - c->low_plane) * c->scale * weights.primitive_id_spread;
	out->min = c->min;
	out->max = c->max;
}
