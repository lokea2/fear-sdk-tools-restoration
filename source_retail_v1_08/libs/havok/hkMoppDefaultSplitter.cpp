// Havok (third-party physics library): the MOPP tree builder: picks each
// node's splitting plane and shares its primitives out between the two sides.
#include <math.h>
#include "mopp_compiler_parts.h"
#include "hkmoppshapemediator.h"
#include "hksort.h"

// @retail 0x10070340
void hkMoppTreeNode::init()
{
	for (int i = 0; i < 32; i++)
	{
		code.words[i] = 0;
	}
}

// @retail 0x100703b0: inserts item behind every item of a higher or equal rank
void hkMoppMaxList::addElement(hkMoppCompilerPrimitive *item)
{
	const hkReal rank = item->m_extent[1];
	int i = count - 1;
	while (i >= 0 && items[i] && items[i]->m_extent[1] < rank)
	{
		items[i + 1] = items[i];
		i--;
	}
	items[i + 1] = item;
	count++;
}

// @retail 0x100704e0: drops the trailing items ranked below rank
void hkMoppMaxList::removeElementsLessThan(hkReal rank)
{
	int i = count - 1;
	while (i >= 0 && items[i] && items[i]->m_extent[1] < rank)
	{
		last_removed = items[i];
		items[i] = 0;
		count--;
		i--;
	}
}

// @retail 0x100705f0: tries the planes of the sorted list against the
// candidate, around the last good position when searching a window, and keeps
// the cheapest split in the node; then adds the run's next primitive
void hkMoppDefaultSplitter::checkplaneLeftPos(int index, hkMoppTreeInternalNode *node, int *position, mopp_split_candidate *c, const mopp_primitive_key *run)
{
	hkMoppCostFunction *costs = cost;
	const int range = params->min_range_max_list_check;
	const long windowed = params->check_all_every_n;
	const hkReal base = costs->cost(c);
	hkReal best = 10000000.0f;
	int i = 0;
	int lowest = 0;
	int end = 0;
	const int window = range >> 1;
	if (list->count == 0)
	{
		if (list->last_removed)
		{
			c->high_plane = list->last_removed->m_extent[1];
			goto evaluate;
		}
	}
	else if (!(base > node->split_cost))
	{
		if (windowed > 0)
		{
			end = *position + window;
			if (end > list->count)
			{
				end = list->count;
			}
			lowest = *position - window;
			if (lowest < 0)
			{
				lowest = 0;
			}
		}
		else
		{
			end = list->count;
		}
		for (i = end - 1; i >= lowest; i--)
		{
			c->high_plane = (i <= list->count ? list->items[i] : 0)->m_extent[1];
	evaluate:
			c->split_primitives = i;
			c->right_primitives = run->count - index + i;
			const hkReal total = costs->plane_cost(c) + base;
			if (total < best)
			{
				best = total;
				*position = i;
				if (total < node->split_cost)
				{
					node->split_cost = total;
					node->split_axis = c->axis;
					node->split_low = c->low_plane;
					node->split_high = c->high_plane;
					if (i - window < lowest)
					{
						lowest = i - window;
						if (lowest < 0)
						{
							lowest = 0;
						}
					}
					costs->breakdown(c, &node->split_terms);
				}
			}
		}
		(*position)--;
	}
	list->addElement(&run->primitives[index]);
}

// @retail 0x10070790: the node's key range, primitive count and property
// ranges over a run of primitives
void hkMoppDefaultSplitter::add_primitive(const mopp_primitive_key *primitive, hkMoppTreeNode *node)
{
	const hkMoppCompilerPrimitive *p = primitive->primitives;
	unsigned long min_key = p->m_primitiveID;
	unsigned long max_key = min_key;
	node->num_properties = 0;
	node->property_range[1] = 0;
	node->property_range[0] = 0xffffffff;
	for (int i = primitive->count - 1; i >= 0; i--, p++)
	{
		if (p->m_primitiveID > max_key)
		{
			max_key = p->m_primitiveID;
		}
		if (p->m_primitiveID < min_key)
		{
			min_key = p->m_primitiveID;
		}
		hkPrimitiveProperty values[1];
		int count = mediator->getPrimitiveProperties(*p, values);
		if (count > node->num_properties)
		{
			node->num_properties = count;
		}
		for (int j = 0; j < count; j++)
		{
			if (values[j] < node->property_range[j])
			{
				node->property_range[j] = values[j];
			}
			if (values[j] > node->property_range[j + 1])
			{
				node->property_range[j + 1] = values[j];
			}
		}
	}
	node->num_primitives = primitive->count;
	node->min_key = min_key;
	node->max_key = max_key;
}

// the cost of splitting along an axis shorter than the longest by d
static inline hkReal calcAxisLengthCost(hkReal d, hkReal longest)
{
	const hkReal inv = 1.0f / longest;
	const hkReal t = d * inv;
	return (t * t * t * 16.0f) * 0.05f;
}

// @retail 0x10070850: the longest axis of the node first, the axis it was
// last split on counting a third shorter; the cost of the other two grows
// with the cube of how much shorter they are
void hkMoppDefaultSplitter::resortAxis(const hkMoppTreeNode *node, int *order, hkReal *cost) const
{
	if (node)
	{
		hkReal size[3];
		int best = 0;
		hkReal longest = 0.0f;

		size[0] = node->extent[0].max - node->extent[0].min;
		if (node->split_axis == &axes[0])
		{
			size[0] *= 0.66f;
		}
		if (size[0] > longest)
		{
			best = 0;
			longest = size[0];
		}
		size[1] = node->extent[1].max - node->extent[1].min;
		if (node->split_axis == &axes[1])
		{
			size[1] *= 0.66f;
		}
		if (size[1] > longest)
		{
			best = 1;
			longest = size[1];
		}
		size[2] = node->extent[2].max - node->extent[2].min;
		if (node->split_axis == &axes[2])
		{
			size[2] *= 0.66f;
		}
		if (size[2] > longest)
		{
			best = 2;
			longest = size[2];
		}

		const int a = (best + 1) % 3;
		const int b = (best + 2) % 3;
		order[0] = best;
		cost[0] = 0.0f;
		if (size[a] < size[b])
		{
			order[1] = b;
			cost[1] = calcAxisLengthCost(longest - size[b], longest);
			order[2] = a;
			cost[2] = calcAxisLengthCost(longest - size[a], longest);
		}
		else
		{
			order[1] = a;
			cost[1] = calcAxisLengthCost(longest - size[a], longest);
			order[2] = b;
			cost[2] = calcAxisLengthCost(longest - size[b], longest);
		}
	}
	else
	{
		order[0] = 0;
		order[1] = 1;
		order[2] = 2;
		cost[0] = 0.0f;
		cost[1] = 0.0f;
		cost[2] = 0.0f;
	}
}

// @retail 0x10070a00: sweeps the run's primitives along axis, keeping in the
// list those still overlapping the sweep plane, and tries every plane
void hkMoppDefaultSplitter::findSplittingPlanePositions(hkMoppTreeInternalNode *node, const hkMoppSplittingPlaneDirection *axis, const mopp_primitive_key *run, const hkReal *range, int left_count)
{
	int position = 0;
	int limit = run->max_list;
	mopp_split_candidate c;
	c.left_count = left_count;
	c.right_count = num_primitive_bits;
	c.min = range[0];
	c.max = range[1];
	c.num_primitives = run->count;
	c.primitive_scale = 1.0f / run->count;
	c.axis = axis;
	c.min_key = run->primitives[0].m_primitiveID;
	c.max_key = run->primitives[0].m_primitiveID;
	const hkReal size = range[1] - range[0];
	c.scale = size < 0.001f ? 1.0f : 1.0f / size;
	if (limit > params->max_depth)
	{
		limit = params->max_depth;
	}
	for (int i = 0; i < run->count; i++)
	{
		const hkMoppCompilerPrimitive &item = run->primitives[i];
		c.left_primitives = i;
		c.low_plane = item.m_extent[0];
		if (c.min_key >= item.m_primitiveID)
		{
			c.min_key = item.m_primitiveID;
		}
		if (c.max_key <= item.m_primitiveID)
		{
			c.max_key = item.m_primitiveID;
		}
		list->removeElementsLessThan(c.low_plane);
		hkMoppMaxList *l = list;
		for (int j = l->count - 1; j > limit; j--)
		{
			l->last_removed = l->items[j];
			l->items[j] = 0;
			l->count--;
		}
		checkplaneLeftPos(i, node, &position, &c, run);
	}
	hkMoppMaxList *l = list;
	for (int j = l->count - 1; j > 0; j--)
	{
		l->items[j] = 0;
	}
	l->last_removed = 0;
	l->count = 0;
}

// @retail 0x10070b70: moves the primitive at next by the side of the split
// it lies on: 1 keeps it on the left, 2 moves it to the right, 0 to the far
// end behind the right, and 3 cuts it at the middle of the split into a
// right copy and the left remainder
void hkMoppDefaultSplitter::sortLeftAndRight(int side, const hkMoppTreeInternalNode *node, int depth, int *num_spare, int *num_split, hkMoppCompilerPrimitive **next, hkMoppCompilerPrimitive **left_end, hkMoppCompilerPrimitive **right_begin, hkMoppCompilerPrimitive **far_begin)
{
	switch (side)
	{
	case 1:
		(*next)++;
		break;
	case 2:
		{
			(*right_begin)--;
			(*left_end)--;
			if (*next != *right_begin)
			{
				const hkMoppCompilerPrimitive last = **left_end;
				**right_begin = **next;
				**next = last;
			}
		}
		break;
	case 3:
		{
			(*num_spare)--;
			(*num_split)++;
			(*right_begin)--;
			const hkMoppSplittingPlaneDirection *axis = node->split_axis;
			const hkReal middle = (node->split_high + node->split_low) * 0.5f;
			mediator->splitPrimitive(**next, axis->direction, middle, depth, *right_begin);
			hkVector4 opposite;
			opposite.setNeg4(axis->direction);
			mediator->splitPrimitive(**next, opposite, -middle, depth, *next);
			(*next)++;
		}
		break;
	case 0:
		{
			(*right_begin)--;
			(*far_begin)--;
			(*left_end)--;
			const hkMoppCompilerPrimitive current = **next;
			const hkMoppCompilerPrimitive last = **left_end;
			**right_begin = **far_begin;
			**far_begin = current;
			if (*next != *left_end)
			{
				**next = last;
			}
		}
		break;
	}
}

// @retail 0x10070d70
hkMoppTreeNode *hkMoppDefaultSplitter::createTerminal(hkMoppTreeNode *parent, const mopp_primitive_key *primitive)
{
	hkMoppTreeNode *node = free_nodes;
	free_nodes = node->parent;
	num_free_nodes--;
	node->init();
	node->parent = parent;
	node->is_terminal = true;
	node->terminal = primitive->primitives;
	add_primitive(primitive, node);
	for (int i = 0; i < 3; i++)
	{
		mediator->findExtents(axes[i].direction, primitive->primitives, primitive->count, &node->extent[i].min, &node->extent[i].max);
	}
	return node;
}

// @retail 0x10070df0
void hkMoppDefaultSplitter::releaseNode(hkMoppTreeNode *node)
{
	if (node)
	{
		if (node->is_terminal)
		{
			node->parent = free_nodes;
			free_nodes = node;
			num_free_nodes++;
		}
		else
		{
			node->parent = free_inner;
			free_inner = static_cast<hkMoppTreeInternalNode *>(node);
			num_free_inner++;
		}
	}
}

// @retail 0x10070e20
int hkMoppDefaultSplitter::getFreeNodes() const
{
	return num_free_nodes + num_free_inner;
}

// @retail 0x10070e30
hkMoppDefaultSplitter::hkMoppDefaultSplitter()
	: hkReferencedObject(hkReferencedObject::COUNT_UNTOUCHED)
{
	free_inner = 0;
	num_free_inner = 0;
	free_nodes = 0;
	num_free_nodes = 0;
	params = 0;
	list = 0;
}

// @retail 0x10070e50
hkMoppDefaultSplitter::~hkMoppDefaultSplitter()
{
}

// orders primitives by where their projection starts
struct mopp_primitive_less
{
	bool operator()(const hkMoppCompilerPrimitive &a, const hkMoppCompilerPrimitive &b) const
	{
		return a.m_extent[0] < b.m_extent[0];
	}
};

// @retail 0x10070fc0: hands the primitives from next to end that straddle the
// split to the smaller side, sorted along the longest axis the node was not
// split on; the left side grows from left_end, the right from right_end
void hkMoppDefaultSplitter::distributeMiddle(hkMoppCompilerPrimitive **left_begin, hkMoppCompilerPrimitive **left_end, hkMoppCompilerPrimitive **right_begin, hkMoppCompilerPrimitive **right_end, hkMoppCompilerPrimitive **next, hkMoppCompilerPrimitive **end, const hkMoppTreeNode *node)
{
	const int split = node->split_axis->index;
	int axis = 0;
	hkReal longest = 0.0f;
	if (split != 0)
	{
		const hkReal size = node->extent[0].max - node->extent[0].min;
		if (size > longest)
		{
			longest = size;
		}
	}
	if (split != 1)
	{
		const hkReal size = node->extent[1].max - node->extent[1].min;
		if (size > longest)
		{
			axis = 1;
			longest = size;
		}
	}
	if (split != 2 && node->extent[2].max - node->extent[2].min > longest)
	{
		axis = 2;
	}

	const int count = *end - *next;
	{
		hkReal range[2];
		mediator->projectPrimitives(axes[axis].direction, *next, count, &range[0], &range[1]);
	}
	hkAlgorithm::quickSort(*next, count, mopp_primitive_less());

	bool left_smaller = *left_end - *left_begin < *right_end - *right_begin;
	while (*next < *end)
	{
		int left = *left_end - *left_begin;
		int right = *right_end - *right_begin;
		if (left_smaller)
		{
			right *= 4;
		}
		else
		{
			left *= 4;
		}
		if (left < right)
		{
			hkMoppCompilerPrimitive *last = *end - 1;
			const hkMoppCompilerPrimitive moved = *last;
			*last = **next;
			const hkMoppCompilerPrimitive first = **right_begin;
			**left_end = moved;
			**next = first;
			(*left_end)++;
			(*right_begin)++;
			(*next)++;
			(*right_end)++;
			left_smaller = true;
		}
		else
		{
			(*right_end)++;
			(*next)++;
			left_smaller = false;
		}
	}
}

// @retail 0x100711c0: splits the run at the node's split into a left and a
// right run; primitives inside the split band go to the smaller one, those across
// it are cut in two. The run's spare slots are shared out by the left share
// of the primitives, and the right run moves up behind the left one's spares.
void hkMoppDefaultSplitter::groupPrimitives(const mopp_primitive_key *run, const hkMoppTreeInternalNode *node, int depth, mopp_primitive_key *left, mopp_primitive_key *right)
{
	int num_spare = run->max_list;
	int num_split = 0;
	hkMoppCompilerPrimitive *left_begin = run->primitives;
	hkMoppCompilerPrimitive *left_end = &run->primitives[run->count];
	hkMoppCompilerPrimitive *right_begin = &run->primitives[run->count + run->max_list];
	hkMoppCompilerPrimitive *far_begin = right_begin;
	hkMoppCompilerPrimitive *end = right_begin;
	hkMoppCompilerPrimitive *next = run->primitives;
	while (next < left_end)
	{
		int side = 0;
		if (next->m_extent[0] < node->split_low)
		{
			if (next->m_extent[1] <= node->split_high)
			{
				side = 1;
			}
			else
			{
				side = 3;
			}
		}
		else if (next->m_extent[1] > node->split_high)
		{
			side = 2;
		}
		sortLeftAndRight(side, node, depth, &num_spare, &num_split, &next, &left_end, &right_begin, &far_begin);
	}

	hkMoppCompilerPrimitive *right_end = far_begin;
	distributeMiddle(&left_begin, &left_end, &right_begin, &right_end, &far_begin, &end, node);

	const int num_left = left_end - left_begin;
	left->count = num_left;
	left->max_list = hkMath::hkFloatToInt(hkReal(num_left) * num_spare / run->count);
	right->count = right_end - right_begin;
	right->max_list = num_spare - left->max_list;
	left->primitives = left_begin;
	right->primitives = left_end + left->max_list;
	if (right->max_list)
	{
		hkMoppCompilerPrimitive *out = right->primitives;
		while (right_begin < right_end)
		{
			*out++ = *right_begin++;
		}
	}
}

// @retail 0x10071350: builds the subtree over a run: a terminal for a single
// primitive, else an inner node split at the cheapest plane found along the
// parent's axes in order of cost and along the extra axes while they can
// still beat it; the run is then partitioned and both halves built
hkMoppTreeNode *hkMoppDefaultSplitter::split(hkMoppTreeInternalNode *parent, const mopp_primitive_key *run, int is_right, int depth)
{
	if (run->count == 1)
	{
		if (!num_free_nodes)
		{
			supply->refill(root, this, 2048);
		}
		return createTerminal(parent, run);
	}

	if (!num_free_inner)
	{
		supply->refill(root, this, 2048);
	}
	hkMoppTreeInternalNode *node = free_inner;
	free_inner = static_cast<hkMoppTreeInternalNode *>(node->parent);
	num_free_inner--;
	node->init();
	node->is_terminal = false;
	node->split_cost = 1000000.0f;
	node->split_low = 1e10f;
	node->children[0] = 0;
	node->children[1] = 0;
	node->run_count = run->count;
	node->parent = parent;
	if (!parent)
	{
		root = node;
	}
	else
	{
		if (!is_right)
		{
			parent->children[0] = node;
		}
		else
		{
			parent->children[1] = node;
		}
		node->extent = parent->extent;
	}

	const hkMoppSplittingPlaneDirection *searched = 0;
	int order[3];
	hkReal cost[3];
	resortAxis(parent, order, cost);
	int i;
	for (i = 0; i < 3; i++)
	{
		const hkMoppSplittingPlaneDirection *axis = &axes[order[i]];
		if (cost[i] + axis->extent > node->split_cost)
		{
			break;
		}
		hkReal *range = &node->extent[order[i]].min;
		mediator->projectPrimitives(axis->direction, run->primitives, run->count, &range[0], &range[1]);
		hkAlgorithm::quickSort(run->primitives, run->count, mopp_primitive_less());
		searched = axis;
		findSplittingPlanePositions(node, axis, run, range, depth);
	}
	for (; i < 3; i++)
	{
		mopp_axis_extent &range = node->extent[order[i]];
		mediator->findExtents(axes[order[i]].direction, run->primitives, run->count, &range.min, &range.max);
	}
	for (int j = 3; j < num_axes; j++)
	{
		const hkMoppSplittingPlaneDirection *axis = &axes[j];
		if (axis->extent > node->split_cost)
		{
			break;
		}
		hkReal range[2];
		mediator->projectPrimitives(axis->direction, run->primitives, run->count, &range[0], &range[1]);
		hkAlgorithm::quickSort(run->primitives, run->count, mopp_primitive_less());
		searched = axis;
		findSplittingPlanePositions(node, axis, run, range, depth);
	}

	add_primitive(run, node);
	if (searched != node->split_axis)
	{
		hkReal min, max;
		mediator->projectPrimitives(node->split_axis->direction, run->primitives, run->count, &min, &max);
	}
	mopp_primitive_key left, right;
	groupPrimitives(run, node, depth, &left, &right);
	node->children[1] = split(node, &right, 1, depth + 1);
	node->children[0] = split(node, &left, 0, depth + 1);
	return node;
}

// @retail 0x10071660: builds the tree over all the mediator's primitives:
// the caller's node storage becomes the free lists, and the plane search
// gets a ranked list as long as the deepest tree allows
hkMoppTreeNode *hkMoppDefaultSplitter::buildTree(hkMoppMediator *shapes, hkMoppCostFunction *costs, hkMoppDefaultAssembler *nodes, const hkMoppSplitParams *settings, const mopp_build_buffers *buffers)
{
	params = settings;
	mediator = shapes;
	cost = costs;
	supply = nodes;

	mopp_primitive_key run;
	int count = shapes->getNumPrimitives();
	run.max_list = settings->max_primitives_per_node;
	run.count = count;
	run.primitives = buffers->primitives;
	num_primitive_bits = 0;
	if (count)
	{
		int bits = 0;
		do
		{
			count >>= 1;
			bits++;
		}
		while (count);
		num_primitive_bits = bits;
	}

	free_inner = 0;
	num_free_inner = 0;
	hkMoppTreeInternalNode *inner = buffers->inner;
	for (int i = 0; i < 4096; i++, inner++)
	{
		inner->parent = free_inner;
		free_inner = inner;
		num_free_inner++;
	}
	free_nodes = 0;
	num_free_nodes = 0;
	hkMoppTreeNode *terminal = buffers->terminals;
	for (int j = 0; j < 4096; j++, terminal++)
	{
		terminal->parent = free_nodes;
		free_nodes = terminal;
		num_free_nodes++;
	}

	num_axes = nodes->getNumSplittingPlaneDirections();
	axes = nodes->getSplittingPlaneDirections();

	hkMoppMaxList ranked;
	const int capacity = params->max_depth + 2;
	ranked.items = (hkMoppCompilerPrimitive **)hkMemoryInstance->allocate(capacity * sizeof(hkMoppCompilerPrimitive *), 0x23);
	list = &ranked;
	ranked.capacity = capacity;
	ranked.count = 0;
	ranked.last_removed = 0;
	hkMoppTreeNode *top = split(0, &run, 0, 0);
	list = 0;
	hkMemoryInstance->deallocate(ranked.items);
	return top;
}
