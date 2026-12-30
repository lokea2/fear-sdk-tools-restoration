// Havok (third-party physics library): the MOPP compiler's default settings.
#include "mopp_compiler_parts.h"

// @retail 0x1006cd70
hkMoppSplitParams::hkMoppSplitParams(int level)
{
	check_all_every_n = 5;
	min_range_max_list_check = 5;
	tolerance = 0.1f;
	max_primitives_per_node = 1000;
	max_depth = 10;
	switch (level)
	{
	case 0:
		tolerance = 0.2f;
		break;
	case 1:
		tolerance = 0.05f;
		max_depth = 30;
		break;
	}
}

// @retail 0x1006cdc0
hkMoppSplitCostParams::hkMoppSplitCostParams(int)
{
	primitive_split = 1.0f;
	primitive_id_spread = 1.0f;
	plane_distance = 1.0f;
	num_unbalanced = 1.0f;
	plane_rightness = 1.0f;
	interval_size = 0.5f;
}
