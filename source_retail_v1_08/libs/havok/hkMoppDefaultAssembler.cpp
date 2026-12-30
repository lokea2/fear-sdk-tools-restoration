// Havok (third-party physics library): the MOPP assembler turns the tree into
// code: it picks the splitting directions, works out offsets and scales, and
// writes the commands.
#include <math.h>
#include "mopp_compiler_parts.h"
#include "hkmoppshapemediator.h"

// a length in grid steps (by value: calcTermCut at 0x1006ec40 needs the copies)
static inline int scaleToInt(hkReal value, hkReal scale)
{
	return hkMath::hkFloatToInt(value * scale);
}

// @retail 0x1006e200
void hkMoppAssemblerNodeInfo::updateOffsetAndSpread(const hkMoppTreeNode *source)
{
	code_size = source->max_key - source->min_key;
	num_terminals = source->num_properties;
	for (int i = 0; i < source->num_properties; i++)
	{
		terminal_starts[i] = source->property_range[i];
		terminal_starts[i + 1] = source->property_range[i + 1] - source->property_range[i];
	}
}

// @retail 0x1006e250
void hkMoppAssemblerCutInfo::snap()
{
	for (int i = 0; i < 3; i++)
	{
		int s = shift;
		low[i] = (extent[i].min >> s) << s;
		high[i] = ((extent[i].max >> s) + 1) << s;
	}
}

// @retail 0x1006e2a0
void hkMoppDefaultAssembler::releaseNode(hkMoppTreeNode *node)
{
	if (!node->is_terminal)
	{
		hkMoppTreeInternalNode *inner = static_cast<hkMoppTreeInternalNode *>(node);
		pool->releaseNode(inner->children[0]);
		pool->releaseNode(inner->children[1]);
		inner->children[0] = 0;
		inner->children[1] = 0;
	}
}

// @retail 0x10065320
hkBool __cdecl mopp_compare_y(const mopp_primitive_bounds *a, const mopp_primitive_bounds *b)
{
	return a->y < b->y;
}

// @retail 0x10065350
hkBool __cdecl mopp_compare_w(const mopp_primitive_bounds *a, const mopp_primitive_bounds *b)
{
	return a->w < b->w;
}

// @retail 0x1006e2f0
void hkMoppDefaultAssembler::mark_path(hkMoppTreeNode *node)
{
	while (node && !node->code.marked)
	{
		node->code.marked = true;
		node = node->parent;
	}
}

// @retail 0x1006e320
hkBool hkMoppDefaultAssembler::shouldAssemble(const hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *chunk) const
{
	if (node->num_primitives < 22)
	{
		return true;
	}
	if (chunk->depth > min_depth_to_build)
	{
		return true;
	}
	return false;
}

// @retail 0x1006e350
void hkMoppDefaultAssembler::choose_code_offset(const hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *parent, hkMoppAssemblerNodeInfo *chunk)
{
	chunk->code_offset = parent->code_offset;
	unsigned long base = node->min_key;
	unsigned long size = chunk->code_size;
	unsigned long distance = size - parent->code_offset + base;
	if (distance < 0x20)
	{
		return;
	}
	if (size <= 2 && distance < 0x100)
	{
		return;
	}
	if ((size < 0x20 && (unsigned long)parent->code_size >= 0x20)
		|| (size < 0x100 && (unsigned long)parent->code_size >= 0x100)
		|| (size < 0x10000 && (unsigned long)parent->code_size >= 0x10000))
	{
		chunk->code_offset = base;
	}
}

// @retail 0x1006e3c0
void hkMoppDefaultAssembler::write_value(int op, int value)
{
	if (value < 0)
	{
		writer->write_op24(op + 0x68, value);
	}
	else if (value < 0x100)
	{
		writer->write_op8(op + 0x60, value);
	}
	else if (value < 0x10000)
	{
		writer->write_op16(op + 0x64, value);
	}
	else
	{
		writer->write_op24(op + 0x68, value);
	}
}

// @retail 0x1006e430
void hkMoppDefaultAssembler::addRescale(const hkMoppAssemblerRescaleCommand *scaled)
{
	writer->write_byte(scaled->offsets[2]);
	writer->write_byte(scaled->offsets[1]);
	writer->write_byte(scaled->offsets[0]);
	writer->write_byte(scaled->steps);
}

// @retail 0x1006e470
void hkMoppDefaultAssembler::addTermIdOffset(unsigned int offset)
{
	if (offset < 0x100)
	{
		writer->write_op8(9, offset);
	}
	else if (offset < 0x10000)
	{
		writer->write_op16(10, offset);
	}
	else
	{
		writer->write_op24(11, offset);
	}
}

// @retail 0x1006e4b0: the bound opcodes of a node; the code is written
// backwards, so the operands come before the opcode
void hkMoppDefaultAssembler::addCut(const hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *chunk)
{
	const hkMoppAssemblerData &info = node->code;
	for (int i = 0; i < 3; i++)
	{
		if (info.mode[i] == 1)
		{
			const int high = ((chunk->extent[i].max - chunk->accum_offset[i]) >> chunk->shift) + 1;
			const int low = (chunk->extent[i].min - chunk->accum_offset[i]) >> chunk->shift;
			writer->write_byte(high);
			writer->write_byte(low);
			writer->write_byte(0x26 + i);
		}
		if (info.mode[i] == 2)
		{
			const int low = chunk->extent[i].min;
			writer->write_int24(chunk->extent[i].max + 1);
			writer->write_int24(low);
			writer->write_byte(0x29 + i);
		}
	}
}

// @retail 0x1006e590
void hkMoppDefaultAssembler::write_chunk_start(const hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *parent, const hkMoppAssemblerNodeInfo *chunk)
{
	if (node->parent)
	{
		if (chunk->terminal_starts[1] == 0 && parent->terminal_starts[1] != 0)
		{
			write_value(0, chunk->terminal_starts[0]);
		}
	}
	else
	{
		if (chunk->terminal_starts[1] == 0 && chunk->terminal_starts[0] != 0)
		{
			write_value(0, chunk->terminal_starts[0]);
		}
	}
}

// @retail 0x1006e5e0
int hkMoppDefaultAssembler::addTerminals(const hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *table, const hkMoppAssemblerNodeInfo *chunk)
{
	int start = writer->count;
	unsigned int id = node->terminal->m_primitiveID - chunk->code_offset;
	if (id < 0x20)
	{
		writer->write_op(0x30, id);
	}
	else if (id < 0x100)
	{
		writer->write_op8(0x50, id);
	}
	else if (id < 0x10000)
	{
		writer->write_op16(0x51, id);
	}
	else if (id < 0x1000000)
	{
		writer->write_op_int24(0x52, id);
	}
	else
	{
		writer->write_op24(0x53, id);
	}
	for (int i = 0; i < node->num_properties; i++)
	{
		if (node->property_range[i] && table->terminal_starts[i + 1])
		{
			write_value(i, node->property_range[i]);
		}
	}
	return writer->count - start;
}

// @retail 0x1006e6b0
void hkMoppDefaultAssembler::addJump(int target)
{
	int distance = writer->count - target;
	if (distance > 0)
	{
		if (distance < 0xff)
		{
			writer->write_op8(5, distance);
		}
		else if (distance < 0xffff)
		{
			writer->write_op16(6, distance);
		}
		else if (distance < 0xffffff)
		{
			writer->write_op_int24(7, distance);
		}
		else
		{
			writer->write_op24(8, distance);
		}
	}
}

// the bound's cell on the grid along one axis
static inline int quantize_bound(hkReal value, const hkReal &offset, hkReal scale)
{
	return hkMath::hkFloatToInt(hkMath::hkFloor((value - offset) * scale));
}

// @retail 0x1006e700
void hkMoppAssemblerNodeInfo::updateExtents(const hkMoppTreeNode *source, const hkVector4 &grid)
{
	int largest = 0;
	for (int i = 0; i < 3; i++)
	{
		extent[i].min = quantize_bound(source->extent[i].min, grid(i), grid(3));
		extent[i].max = quantize_bound(source->extent[i].max, grid(i), grid(3)) + 1;
		int range = extent[i].max - extent[i].min;
		if (largest <= range)
		{
			largest = range;
		}
	}
}

// @retail 0x1006e790
void hkMoppAssemblerNodeInfo::calcMaxExtentsSignificantBits()
{
	int range = extent[0].max - extent[0].min;
	int range1 = extent[1].max - extent[1].min;
	if (range <= range1)
	{
		range = range1;
	}
	int range2 = extent[2].max - extent[2].min;
	if (range <= range2)
	{
		range = range2;
	}
	int bits = 0;
	for (unsigned int v = range; v; v >>= 1)
	{
		bits++;
	}
	int best = -1;
	for (int i = 0; i < 3; i++)
	{
		int rounded = (1 << (bits - 4)) + range;
		int axis_bits = 0;
		for (unsigned int v = rounded; v; v >>= 1)
		{
			axis_bits++;
		}
		if (axis_bits > best)
		{
			best = axis_bits;
		}
	}
	level_shift = best > 24 ? 24 : best;
}

// @retail 0x1006e860
hkBool hkMoppDefaultAssembler::shouldRescale(const hkMoppTreeNode *, const hkMoppAssemblerNodeInfo *parent, const hkMoppAssemblerNodeInfo *chunk) const
{
	int over = chunk->level_shift - 8;
	if (over <= 0)
	{
		over = 0;
	}
	int left = parent->shift - over;
	if (left > parent->shift)
	{
		left = parent->shift;
	}
	if (left > 2)
	{
		return true;
	}
	return false;
}

// @retail 0x1006e8a0: scales the chunk's coordinates down by up to four bits
// more than its parent's, as long as every axis still fits in a byte
void hkMoppDefaultAssembler::recalcRescale(const hkMoppAssemblerNodeInfo *parent, hkMoppAssemblerNodeInfo *chunk, hkMoppAssemblerRescaleCommand *out) const
{
	int over = chunk->level_shift - 8;
	if (over <= 0)
	{
		over = 0;
	}
	int maxSteps = parent->shift - over;
	if (maxSteps > parent->shift)
	{
		maxSteps = parent->shift;
	}
	int steps = maxSteps;
	out->rescaled = false;
	if (steps > 0)
	{
		if (steps >= 4)
		{
			steps = 4;
		}
		hkBool fits;
		do
		{
			chunk->shift = parent->shift - steps;
			fits = true;
			int i = 0;
			while (fits && i < 3)
			{
				const long origin = parent->accum_offset[i];
				const long offset = (chunk->extent[i].min - origin) >> parent->shift;
				chunk->accum_offset[i] = origin + (offset << parent->shift);
				out->offsets[i] = offset;
				if (((chunk->extent[i].max - chunk->accum_offset[i]) >> chunk->shift) >= 255)
				{
					fits = false;
				}
				else
				{
					i++;
				}
			}
			if (!fits)
			{
				steps--;
			}
		} while (!fits);
		out->steps = steps;
		out->rescaled = true;
	}
	else
	{
		chunk->shift = parent->shift;
		chunk->accum_offset[0] = parent->accum_offset[0];
		chunk->accum_offset[1] = parent->accum_offset[1];
		chunk->accum_offset[2] = parent->accum_offset[2];
	}
}

// @retail 0x1006e9b0: the first pass. Decides per terminal how its bounds
// are written and per node whether it starts a rescaled chunk; returns the
// number of bits the node's chunk needs
int hkMoppDefaultAssembler::preCalcScale(hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *parent, hkMoppAssemblerNodeInfo *chunk)
{
	const int bits = chunk->level_shift;
	if (node->is_terminal)
	{
		hkReal smallest = fit.absolute_triangles;
		for (int i = 0; i < 3; i++)
		{
			if (!node->code.marked)
			{
				node->code.mode[i] = 1;
			}
			const hkReal limit = fit.axis_aligned_triangles(i);
			if (node->extent[i].max - node->extent[i].min < limit && limit < smallest)
			{
				if ((scaleToInt(limit, code_info(3)) << 7) >= (1 << bits))
				{
					smallest = limit;
				}
				else if (!node->code.marked)
				{
					node->code.mode[i] = 2;
				}
			}
		}
		unsigned int steps = scaleToInt(smallest, code_info(3) * 0.9f);
		int needed = 0;
		while (steps)
		{
			steps >>= 1;
			needed++;
		}
		if (needed + 6 > bits)
		{
			return needed + 6;
		}
		return bits;
	}

	hkMoppTreeInternalNode *inner = static_cast<hkMoppTreeInternalNode *>(node);
	if (!inner->code.marked && chunk->depth < half_tree_depth)
	{
		if (shouldRescale(inner, parent, chunk))
		{
			inner->code.rescale = 1;
		}
	}
	hkMoppAssemblerRescaleCommand scaled;
	if (inner->code.rescale == 1)
	{
		recalcRescale(parent, chunk, &scaled);
	}
	int smallestChild = 0x7fffffff;
	int childBits[2] = { -1, -1 };
	hkMoppTreeNode *children[2] = { inner->children[0], inner->children[1] };
	for (int i = 1; i >= 0; i--)
	{
		hkMoppTreeNode *child = children[i];
		if (child)
		{
			hkMoppAssemblerNodeInfo sub(chunk, child, code_info);
			childBits[i] = preCalcScale(child, chunk, &sub);
			if (smallestChild >= sub.level_shift)
			{
				smallestChild = sub.level_shift;
			}
		}
	}
	int result = hkMath::min2(bits + 2, smallestChild + 2);
	for (int j = 0; j < 2; j++)
	{
		hkMoppTreeNode *childNode = children[j];
		const int requiredBitsChild = childBits[j];
		if (!childNode)
		{
			continue;
		}
		hkMoppAssemblerData *childData = &childNode->code;
		if (inner->code.marked)
		{
			if (!childData->marked && requiredBitsChild < result)
			{
				childData->rescale = 1;
			}
		}
		else if (requiredBitsChild < bits)
		{
			childData->rescale = 1;
		}
		if (!childData->rescale)
		{
			result = hkMath::min2(result, requiredBitsChild);
		}
	}
	return result;
}

// @retail 0x1006ec40: widens the terminal's chunk bounds by the fitting
// tolerance, at least one grid step of the chunk
void hkMoppDefaultAssembler::calcTermCut(hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *chunk) const
{
	for (int i = 0; i < 3; i++)
	{
		const hkReal size = node->extent[i].max - node->extent[i].min;
		const hkReal step = (hkReal)(1 << chunk->shift) / code_info(3);
		hkReal tolerance = hkMath::max2(step, fit.absolute_triangles);
		const hkReal limit = fit.axis_aligned_triangles(i);
		if (size < limit)
		{
			tolerance = hkMath::min2(tolerance, limit);
		}
		const int widen = scaleToInt(tolerance, code_info(3));
		const int mn = chunk->extent[i].min;
		const int mx = chunk->extent[i].max;
		node->code.low[i] = mn - widen;
		node->code.high[i] = mx + widen + 1;
	}
}

// @retail 0x1006ed30: a split on axis between the planes low and high; left
// and right are the code positions of the two subtrees
void hkMoppDefaultAssembler::addSplit(int low, int high, int axis, int left, int right)
{
	const int right_offset = writer->count - right;
	if (axis < 3)
	{
		const int left_offset = writer->count - left;
		if ((left_offset > 0 || right_offset > 0xf8) && left_offset < 0x10000 && right_offset < 0x10000)
		{
			writer->write_byte(right_offset & 0xff);
			writer->write_byte((right_offset >> 8) & 0xff);
			writer->write_byte(left_offset & 0xff);
			writer->write_byte((left_offset >> 8) & 0xff);
			writer->write_byte(low);
			writer->write_byte(high);
			writer->write_byte(0x23 + axis);
			return;
		}
		if (high - low == 1)
		{
			if (right_offset > 0xfb)
			{
				addJump(right);
				right = writer->count;
			}
			addJump(left);
			writer->write_byte(writer->count - right);
			writer->write_byte(low);
			writer->write_byte(0x20 + axis);
			return;
		}
	}
	if (right_offset > 0xfb)
	{
		addJump(right);
		right = writer->count;
	}
	addJump(left);
	writer->write_byte(writer->count - right);
	writer->write_byte(low);
	writer->write_byte(high);
	writer->write_byte(0x10 + axis);
}

// @retail 0x1006eea0: the code of the splitting direction closest to dir.
// 0..2 are the coordinate axes, 3..12 the diagonals
int hkMoppDefaultAssembler::getSplitCode(const hkVector4 &dir) const
{
	const hkReal tolerance = 0.1f;
	int code;
	if (dir(0) > tolerance)
	{
		code = 0;
		if (dir(2) > tolerance)
		{
			code = 5;
			if (dir(1) > tolerance)
			{
				code = 9;
			}
			else if (dir(1) < -tolerance)
			{
				code = 11;
			}
		}
		else if (dir(2) < -tolerance)
		{
			code = 6;
			if (dir(1) > tolerance)
			{
				code = 10;
			}
			else if (dir(1) < -tolerance)
			{
				code = 12;
			}
		}
		else if (dir(1) > tolerance)
		{
			code = 7;
		}
		else if (dir(1) < -tolerance)
		{
			code = 8;
		}
	}
	else if (dir(1) > tolerance)
	{
		code = 1;
		if (dir(2) > tolerance)
		{
			code = 3;
		}
		else if (dir(2) < -tolerance)
		{
			code = 4;
		}
	}
	else
	{
		code = 2;
	}
	return code;
}

static inline hkReal getScale(const hkVector4 &grid)
{
	return grid(3);
}

// @retail 0x1006efd0: the planes of the node's split in the chunk's byte
// coordinates. A split along a coordinate axis is measured from the chunk's
// origin; a diagonal one from the projection of the chunk's origin, scaled by
// the diagonal's length and shifted by 255 per negative component
void hkMoppDefaultAssembler::findPlanes(const hkMoppTreeInternalNode *node, const hkMoppAssemblerNodeInfo *chunk, int *high, int *low) const
{
	int numAxes = 0;
	int numNeg = 0;
	int direction = 0;
	for (int i = 0; i < 3; i++)
	{
		const hkReal x = node->split_axis->direction(i);
		if (x != 0.0f)
		{
			direction = i;
			numAxes++;
			if (x < 0.0f)
			{
				numNeg++;
			}
		}
	}

	const hkVector4 &normalised = node->split_axis->direction;
	double rp0 = node->split_low;
	double rp1 = node->split_high;
	if (numAxes == 1)
	{
		const int intRp0 = hkMath::hkFloatToInt(hkMath::hkFloor((rp0 - code_info(direction)) * getScale(code_info)));
		const int intRp1 = hkMath::hkFloatToInt(hkMath::hkFloor((hkReal)((rp1 - code_info(direction)) * getScale(code_info))));
		const int imoppRp0 = intRp0 - chunk->accum_offset[direction];
		const int imoppRp1 = intRp1 - chunk->accum_offset[direction];
		int moppRp0 = imoppRp0 >> chunk->shift;
		int moppRp1 = (imoppRp1 >> chunk->shift) + 1;
		moppRp0 = hkMath::max2(moppRp0, 0);
		moppRp0 = hkMath::min2(moppRp0, 255);
		moppRp1 = hkMath::max2(moppRp1, 0);
		moppRp1 = hkMath::min2(moppRp1, 255);
		*low = moppRp0;
		*high = moppRp1;
		if (*low < 0)
		{
			*low = 0;
		}
		return;
	}

	const hkReal sInv = 1.0f / getScale(code_info);
	hkVector4 t0;
	t0.set((hkReal)chunk->accum_offset[0], (hkReal)chunk->accum_offset[1], (hkReal)chunk->accum_offset[2]);
	hkVector4 offset = code_info;
	offset.addMul4(sInv, t0);
	const double toOrigin = normalised.dot3(offset);
	rp0 -= toOrigin;
	rp1 -= toOrigin;
	rp0 *= getScale(code_info);
	rp1 *= getScale(code_info);
	rp0 /= 1 << chunk->shift;
	rp1 /= 1 << chunk->shift;

	double factor0 = 1.0;
	double factor1 = 1.0;
	if (numAxes == 2)
	{
		factor0 = 1.41421354f;
		factor1 = 0.5;
	}
	else if (numAxes == 3)
	{
		factor0 = 1.7320508f;
		factor1 = 1.0 / 3.0;
	}
	rp0 *= factor0;
	rp1 *= factor0;
	if (numNeg)
	{
		rp0 += 255 * numNeg;
		rp1 += 255 * numNeg;
	}
	rp0 *= factor1;
	rp1 *= factor1;

	int moppRp0 = hkMath::hkFloorToInt((hkReal)rp0);
	int moppRp1 = hkMath::hkFloorToInt((hkReal)rp1) + 1;
	moppRp0 = hkMath::max2(moppRp0, 0);
	moppRp0 = hkMath::min2(moppRp0, 255);
	moppRp1 = hkMath::max2(moppRp1, 0);
	moppRp1 = hkMath::min2(moppRp1, 255);
	*low = moppRp0;
	*high = moppRp1;
}

// @retail 0x1006f2c0: the code's origin is the root's lower corner; its scale
// maps the longest side onto 254 * 65536 steps
void hkMoppDefaultAssembler::getScaleInfo(const hkMoppTreeNode *root, hkVector4 &info) const
{
	info.set(root->extent[0].min, root->extent[1].min, root->extent[2].min, 0.0f);
	hkReal longest = 0.0f;
	for (int i = 0; i < 3; i++)
	{
		longest = hkMath::max2(longest, root->extent[i].max - root->extent[i].min);
	}
	hkReal scale = 254.0f / longest;
	info(3) = scale * 65536.0f;
}

// the thirteen splitting directions: the three axes, the six face diagonals
// and the space diagonals (the last one is given twice), each with a cost
// penalty; every assembler rebuilds the table
static hkMoppSplittingPlaneDirection s_axes[13];

// @retail 0x1006f360
hkMoppDefaultAssembler::hkMoppDefaultAssembler(const hkMoppAssemblerParams &tolerances, mopp_code_writer *codeWriter, hkMoppMediator *shapeMediator)
	: hkReferencedObject(hkReferencedObject::COUNT_UNTOUCHED)
{
	s_axes[0].direction.set(1.0f, 0.0f, 0.0f, 0.0f);
	s_axes[1].direction.set(0.0f, 1.0f, 0.0f, 0.0f);
	s_axes[2].direction.set(0.0f, 0.0f, 1.0f, 0.0f);
	s_axes[0].extent = 0.0f;
	s_axes[1].extent = 0.0f;
	s_axes[2].extent = 0.0f;
	s_axes[3].direction.set(0.0f, 1.0f, 1.0f, 0.0f);
	s_axes[4].direction.set(1.0f, 0.0f, 1.0f, 0.0f);
	s_axes[5].direction.set(1.0f, 1.0f, 0.0f, 0.0f);
	s_axes[3].extent = 0.2f;
	s_axes[4].extent = 0.2f;
	s_axes[5].extent = 0.2f;
	s_axes[6].direction.set(0.0f, 1.0f, -1.0f, 0.0f);
	s_axes[7].direction.set(1.0f, 0.0f, -1.0f, 0.0f);
	s_axes[8].direction.set(1.0f, -1.0f, 0.0f, 0.0f);
	s_axes[6].extent = 0.25f;
	s_axes[7].extent = 0.25f;
	s_axes[8].extent = 0.25f;
	s_axes[9].direction.set(1.0f, 1.0f, 1.0f, 0.0f);
	s_axes[10].direction.set(1.0f, 1.0f, -1.0f, 0.0f);
	s_axes[11].direction.set(1.0f, -1.0f, -1.0f, 0.0f);
	s_axes[12].direction.set(1.0f, -1.0f, -1.0f, 0.0f);
	s_axes[9].extent = 0.3f;
	s_axes[10].extent = 0.32f;
	s_axes[11].extent = 0.32f;
	s_axes[12].extent = 0.34f;
	for (int i = 0; i < 13; i++)
	{
		s_axes[i].direction.normalize3();
		s_axes[i].index = i;
	}
	fit = tolerances;
	writer = codeWriter;
	mediator = shapeMediator;
	pool = 0;
}

// @retail 0x10070e50 (folded with the splitter's)
hkMoppDefaultAssembler::~hkMoppDefaultAssembler()
{
}

// @retail 0x1006f6e0
int hkMoppDefaultAssembler::getNumSplittingPlaneDirections() const
{
	return 13;
}

// @retail 0x1006f6f0
hkMoppSplittingPlaneDirection *hkMoppDefaultAssembler::getSplittingPlaneDirections()
{
	return s_axes;
}

// @retail 0x1006f700: the second pass. Gives every node the integer bounds
// its code tests: a terminal its fitted box, an inner node the part of the
// chunk all its children cover; a bound the children already test is dropped
void hkMoppDefaultAssembler::preCalcCutPositions(hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *parent, hkMoppAssemblerCutInfo *chunk)
{
	hkMoppAssemblerData *code = &node->code;
	if (code->emitted)
	{
		return;
	}
	if (node->is_terminal)
	{
		chunk->snap();
		calcTermCut(node, chunk);
		return;
	}
	hkMoppTreeInternalNode *inner = static_cast<hkMoppTreeInternalNode *>(node);
	hkMoppAssemblerRescaleCommand scaled;
	if (code->rescale == 1)
	{
		recalcRescale(parent, chunk, &scaled);
	}
	chunk->snap();
	const int axis = getSplitCode(inner->split_axis->direction);
	int high;
	int low;
	findPlanes(inner, chunk, &high, &low);
	hkMoppTreeNode *leftNode = inner->children[1];
	hkMoppTreeNode *rightNode = inner->children[0];
	hkMoppTreeNode *children[2] = { leftNode, rightNode };
	for (int i = 0; i < 3; i++)
	{
		const int tolerance = hkMath::hkFloatToInt(fit.absolute_internal * code_info(3));
		code->low[i] = 0;
		code->high[i] = 0x7fffffff;
	}
	hkMoppAssemblerCutInfo childInfo;
	for (int c = 0; c < 2; c++)
	{
		hkMoppTreeNode *child = children[c];
		hkMoppAssemblerData *childCode = &child->code;
		if (child)
		{
			*static_cast<hkMoppAssemblerNodeInfo *>(&childInfo) = *chunk;
			childInfo.updateOffsetAndSpread(child);
			childInfo.updateExtents(child, code_info);
			childInfo.depth = chunk->depth + 1;
			childInfo.is_finished = false;
			childInfo.calcMaxExtentsSignificantBits();
			preCalcCutPositions(child, chunk, &childInfo);
			if (child == leftNode)
			{
				if (axis <= 2)
				{
					child->code.low[axis] = 0;
				}
			}
			else if (axis <= 2)
			{
				child->code.high[axis] = 0x7fffffff;
			}
			for (int j = 0; j < 3; j++)
			{
				const int cutType = childCode->mode[j];
				if (cutType == 1 && childCode->low[j] <= chunk->low[j] && childCode->high[j] >= chunk->high[j])
				{
					code->mode[j] = hkMath::max2<int>(cutType, code->mode[j]);
					childCode->mode[j] = 0;
				}
				if (cutType == 2 && childCode->low[j] <= chunk->extent[j].min && childCode->high[j] >= chunk->extent[j].max)
				{
					code->mode[j] = cutType;
					childCode->mode[j] = 0;
				}
				if (!childCode->mode[j])
				{
					code->low[j] = hkMath::max2(code->low[j], childCode->low[j]);
					code->high[j] = hkMath::min2(code->high[j], childCode->high[j]);
				}
			}
		}
	}
}

// @retail 0x1006f9b0: the third pass writes the code, children first since
// the code runs backwards. Returns the size of the node's code, or -1 when
// the chunk has to be split further. Every fit.group_levels-th level down to
// min_depth_to_build starts a new chunk: if nothing could be written there, the
// limit is lowered one step and the chunk tried again
int hkMoppDefaultAssembler::assemblesubNode(hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *parent, hkMoppAssemblerNodeInfo *chunk)
{
	if (node->code.emitted)
	{
		return 3;
	}
	if (chunk->depth <= min_depth_to_build && !chunk->is_finished && chunk->depth % fit.group_levels == 0)
	{
		chunk->is_finished = true;
		int size = -1;
		const int limit = min_depth_to_build;
		while (!node->code.emitted)
		{
			const int start = writer->count;
			hkMoppAssemblerNodeInfo retry = *chunk;
			size = assemblesubNode(node, parent, &retry);
			if (num_nodes_assembled > min_assembled_elems)
			{
				break;
			}
			if (start == writer->count)
			{
				if (min_depth_to_build < 0)
				{
					break;
				}
				min_depth_to_build -= fit.group_levels;
			}
		}
		min_depth_to_build = limit;
		chunk->is_finished = false;
		return size;
	}

	if (node->is_terminal)
	{
		mark_path(node);
		if (!shouldAssemble(node, chunk))
		{
			return -1;
		}
		num_nodes_assembled++;
		const int start = writer->count;
		addTerminals(node, parent, chunk);
		addCut(node, chunk);
		node->code.code_position = writer->count;
		const int end = writer->count;
		node->code.emitted = true;
		return end - start;
	}

	hkMoppTreeInternalNode *inner = static_cast<hkMoppTreeInternalNode *>(node);
	hkMoppAssemblerRescaleCommand scaled;
	scaled.rescaled = false;
	if (inner->code.rescale == 1)
	{
		recalcRescale(parent, chunk, &scaled);
	}
	choose_code_offset(inner, parent, chunk);
	const int axis = getSplitCode(inner->split_axis->direction);
	int high;
	int low;
	findPlanes(inner, chunk, &high, &low);
	int rightPosition = -1;
	int rightSize = -1;
	int leftSize = -1;
	int leftPosition = -1;
	if (inner->children[1])
	{
		hkMoppTreeNode *child = inner->children[1];
		hkMoppAssemblerNodeInfo sub(chunk, child, code_info);
		rightSize = assemblesubNode(child, chunk, &sub);
		if (rightSize >= 0)
		{
			rightPosition = child->code.code_position;
			releaseNode(child);
		}
	}
	if (inner->children[0])
	{
		hkMoppTreeNode *child = inner->children[0];
		hkMoppAssemblerNodeInfo sub(chunk, child, code_info);
		leftSize = assemblesubNode(child, chunk, &sub);
		if (leftSize >= 0)
		{
			leftPosition = child->code.code_position;
			releaseNode(child);
		}
	}
	if (leftSize < 0 || rightSize < 0)
	{
		return -1;
	}
	if (!shouldAssemble(inner, chunk))
	{
		return -1;
	}
	mark_path(inner);
	num_nodes_assembled++;
	const int start = writer->count;
	addSplit(low, high, axis, leftPosition, rightPosition);
	if (chunk->code_offset - parent->code_offset)
	{
		addTermIdOffset(chunk->code_offset - parent->code_offset);
	}
	write_chunk_start(inner, parent, chunk);
	addCut(inner, chunk);
	if (scaled.rescaled)
	{
		addRescale(&scaled);
	}
	inner->code.code_position = writer->count;
	inner->code.emitted = true;
	return writer->count - start + leftSize + rightSize;
}

// @retail 0x1006fcc0: the tree is done; the key and property bit widths are
// set, then the code is assembled in three passes over the tree
void hkMoppDefaultAssembler::refill(hkMoppTreeNode *root, hkMoppDefaultSplitter *nodes, int count)
{
	pool = nodes;
	min_assembled_elems = count;
	num_nodes_assembled = 0;
	getScaleInfo(root, code_info);
	if (root)
	{
		min_depth_to_build = 0;
		unsigned long keys = root->max_key;
		if (keys)
		{
			int bits = 0;
			do
			{
				keys >>= 1;
				bits++;
			} while (keys);
			min_depth_to_build = bits;
		}
		const int bits = min_depth_to_build;
		half_tree_depth = bits >> 1;
		min_depth_to_build = fit.group_levels * (bits / fit.group_levels + 2) - 1;

		hkMoppAssemblerNodeInfo top(root, code_info);
		{
			hkMoppAssemblerNodeInfo chunk(&top, root, code_info);
			preCalcScale(root, &top, &chunk);
		}
		{
			hkMoppAssemblerCutInfo top2(root, code_info);
			hkMoppAssemblerCutInfo chunk2(&top2, root, code_info);
			preCalcCutPositions(root, &top2, &chunk2);
		}
		{
			hkMoppAssemblerNodeInfo chunk3(&top, root, code_info);
			assemblesubNode(root, &top, &chunk3);
		}
	}
}
