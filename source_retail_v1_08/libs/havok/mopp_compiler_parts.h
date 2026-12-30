#ifndef MOPP_COMPILER_PARTS_H
#define MOPP_COMPILER_PARTS_H
// Havok (third-party physics library): small helper classes of the MOPP
// compiler (splitter, cost function and assembler settings, the code
// writer). The MOPP compiler ships closed, so the names are descriptive.
#include "hkmath_fpu.h"
#include "hkMoppCode.h"
#include "hkReferencedObject.h"
#include "hkArrayUtil.h"
#include "hkSerializable.h"
#include "hkmoppshapemediator.h"

struct hkMoppSplitCostParams
{
	hkReal primitive_split;
	hkReal primitive_id_spread;
	hkReal plane_distance;
	hkReal num_unbalanced;
	hkReal plane_rightness;
	hkReal interval_size;

	hkMoppSplitCostParams(int unused);
};

// how finely the splitter cuts: tolerance, primitive and depth limits
struct hkMoppSplitParams
{
	hkReal tolerance;
	long max_primitives_per_node;
	long max_depth;
	long min_range_max_list_check;
	long check_all_every_n;

	hkMoppSplitParams(int level);
};

struct hkMoppTreeNode;

// the fit tolerances the compiler builds to, filled from hkMoppCompilerInput
struct hkMoppAssemblerParams
{
	hkReal relative_internal;
	hkReal absolute_internal;
	hkReal absolute_triangles;
	hkVector4 axis_aligned_triangles;
	// every how many levels the assembler starts a new chunk
	long group_levels;

	hkMoppAssemblerParams()
	{
		relative_internal = 0.5f;
		absolute_internal = 0.2f;
		absolute_triangles = 1.0f;
		group_levels = 4;
		axis_aligned_triangles.set(0.2f, 0.2f, 0.05f, 0);
	}
};


struct mopp_compiler_settings
{
	hkMoppTreeNode *root;
	hkMoppSplitParams splitter;
	hkMoppSplitCostParams weights;
	hkMoppAssemblerParams fit;

	mopp_compiler_settings(int level);
	~mopp_compiler_settings();
	void set_splitter(const hkMoppSplitParams &v);
	void set_weights(const hkMoppSplitCostParams &v);
	void set_split(const hkMoppAssemblerParams &s);
	int get_code_size(hkMoppMediator *mediator);
	hkMoppCode *compile(hkMoppMediator *mediator, char *buffer, int bufferSize);
};





// the byte stream the MOPP assembler writes backwards into a growing buffer
class mopp_code_writer : public hkReferencedObject
{
public:
	HK_CLASS_SIZED_DELETE(0x23)
	mopp_code_writer(long capacity);

	long capacity;
	long count;
	unsigned char *data;

	void write_byte(int value);
	void write_op(int op, int argument);
	void write_op8(int op, int value);
	void write_op16(int op, int value);
	void write_op_int24(int op, int value);
	void write_op24(int op, unsigned int value);
	void *detach_code();
	void write_int24(int value);
	void grow();
};

class hkMoppDefaultSplitter;
struct hkMoppSplittingPlaneDirection;
struct hkMoppTreeNode;

// the code generator; to the tree builder it is also the supply of
// splitting directions and the place full subtrees are flushed to
class hkMoppDefaultAssembler : public hkReferencedObject
{
public:
	hkMoppDefaultAssembler(const hkMoppAssemblerParams &tolerances, mopp_code_writer *codeWriter, hkMoppMediator *shapeMediator);
	virtual ~hkMoppDefaultAssembler();
	virtual int getNumSplittingPlaneDirections() const;
	virtual hkMoppSplittingPlaneDirection *getSplittingPlaneDirections();
	virtual void refill(hkMoppTreeNode *root, hkMoppDefaultSplitter *nodes, int count);
	virtual void getScaleInfo(const hkMoppTreeNode *root, hkVector4 &info) const;

	HK_CLASS_SIZED_DELETE(0x23)

	hkMoppMediator *mediator;
	hkMoppDefaultSplitter *pool;
	mopp_code_writer *writer;
	long min_depth_to_build;
	long half_tree_depth;
	long depth_top_down_scale;
	long min_assembled_elems;
	long num_nodes_assembled;
	long unknown28[2];
	hkVector4 code_info;
	long unknown40[4];
	hkMoppAssemblerParams fit;

	void releaseNode(struct hkMoppTreeNode *node);

	void addRescale(const struct hkMoppAssemblerRescaleCommand *scaled);
	void addTermIdOffset(unsigned int offset);
	void write_value(int op, int value);
	void mark_path(struct hkMoppTreeNode *node);
	hkBool shouldAssemble(const struct hkMoppTreeNode *node, const struct hkMoppAssemblerNodeInfo *chunk) const;
	void choose_code_offset(const struct hkMoppTreeNode *node, const struct hkMoppAssemblerNodeInfo *parent, struct hkMoppAssemblerNodeInfo *chunk);
	void write_chunk_start(const struct hkMoppTreeNode *node, const struct hkMoppAssemblerNodeInfo *parent, const struct hkMoppAssemblerNodeInfo *chunk);
	void addJump(int target);
	int addTerminals(const struct hkMoppTreeNode *node, const struct hkMoppAssemblerNodeInfo *table, const struct hkMoppAssemblerNodeInfo *chunk);
	void addCut(const struct hkMoppTreeNode *node, const struct hkMoppAssemblerNodeInfo *chunk);
	hkBool shouldRescale(const struct hkMoppTreeNode *node, const struct hkMoppAssemblerNodeInfo *parent, const struct hkMoppAssemblerNodeInfo *chunk) const;
	void recalcRescale(const struct hkMoppAssemblerNodeInfo *parent, struct hkMoppAssemblerNodeInfo *chunk, struct hkMoppAssemblerRescaleCommand *out) const;
	int preCalcScale(hkMoppTreeNode *node, const struct hkMoppAssemblerNodeInfo *parent, struct hkMoppAssemblerNodeInfo *chunk);
	void calcTermCut(struct hkMoppTreeNode *node, const struct hkMoppAssemblerNodeInfo *chunk) const;
	int getSplitCode(const hkVector4 &dir) const;
	void findPlanes(const struct hkMoppTreeInternalNode *node, const struct hkMoppAssemblerNodeInfo *chunk, int *high, int *low) const;
	void addSplit(int low, int high, int axis, int left, int right);
	void preCalcCutPositions(hkMoppTreeNode *node, const hkMoppAssemblerNodeInfo *parent, struct hkMoppAssemblerCutInfo *chunk);
	int assemblesubNode(hkMoppTreeNode *node, const struct hkMoppAssemblerNodeInfo *parent, struct hkMoppAssemblerNodeInfo *chunk);
};




// one of the directions the tree is split along
struct hkMoppSplittingPlaneDirection
{
	hkVector4 direction;
	hkReal extent;
	int index;
	long unknown18[2];
};

// one candidate splitting plane as the cost function sees it
struct mopp_split_candidate
{
	int left_count;
	int right_count;
	hkReal min;
	hkReal max;
	hkReal scale;
	int left_primitives;
	int num_primitives;
	hkReal primitive_scale;
	hkReal low_plane;
	const hkMoppSplittingPlaneDirection *axis;
	long min_key;
	long max_key;
	int split_primitives;
	int right_primitives;
	hkReal high_plane;
};

// the terms of one candidate's cost, as breakdown() reports them
struct mopp_cost_terms
{
	hkReal split;
	hkReal low_plane;
	hkReal primitive_id_spread;
	hkReal high_plane;
	hkReal balance;
	hkReal plane_spread;
	hkReal min;
	hkReal max;
	hkReal direction_cost;
};

class hkMoppCostFunction : public hkReferencedObject
{
public:
	HK_CLASS_SIZED_DELETE(0x23)
	hkMoppCostFunction(const hkMoppSplitCostParams &w);
	virtual ~hkMoppCostFunction() {}
	virtual hkReal cost(const mopp_split_candidate *c) const;
	virtual hkReal plane_cost(const mopp_split_candidate *c) const;
	virtual hkReal get_extent(const mopp_split_candidate *c) const;
	virtual void breakdown(const mopp_split_candidate *c, mopp_cost_terms *out) const;

	hkReal balance_cost(const mopp_split_candidate *c) const;
	hkReal low_plane_cost(const mopp_split_candidate *c) const;
	hkReal high_plane_cost(const mopp_split_candidate *c) const;

	hkMoppSplitCostParams weights;
};

// the MOPP compiler's tolerances (hkMoppCompilerInput; 5.1 renamed it
// hkpMoppCompilerInput and dropped the virtual base)
class hkMoppCompilerInput : public hkReferencedObject
{
public:
	HK_DECLARE_CLASS_ALLOCATOR(0x22)
	hkMoppCompilerInput();
	hkReal getRelativeFitToleranceOfInternalNodes() const;
	hkReal getAbsoluteFitToleranceOfInternalNodes() const;
	hkReal getAbsoluteFitToleranceOfTriangles() const;
	hkVector4 getAbsoluteFitToleranceOfAxisAlignedTriangles() const;

	hkVector4 m_absoluteFitToleranceOfAxisAlignedTriangles;
	hkReal m_relativeFitToleranceOfInternalNodes;
	hkReal m_absoluteFitToleranceOfInternalNodes;
	hkReal m_absoluteFitToleranceOfTriangles;
	hkBool m_useShapeKeys;
	hkBool m_enablePrimitiveSplitting;
};

// a primitive's bounds while the compiler sorts them
struct mopp_primitive_bounds
{
	long unknown00;
	hkReal y;
	long unknown08[2];
	hkReal w;
};

hkBool __cdecl mopp_compare_y(const mopp_primitive_bounds *a, const mopp_primitive_bounds *b);
hkBool __cdecl mopp_compare_w(const mopp_primitive_bounds *a, const mopp_primitive_bounds *b);

// a chunk's code range and bounds as the assembler hands them over
// what a chunk inherits from its parent
struct hkMoppAssemblerNodeInfo
{
	int depth;
	hkBool is_finished;
	int level_shift;
	struct { long min; long max; } extent[3];
	long shift;
	// the chunk's origin per axis, in the parent's grid
	long accum_offset[3];
	long code_offset;
	long code_size;
	int num_terminals;
	long terminal_starts[2];

	hkMoppAssemblerNodeInfo() {}

	// the top chunk of a pass, over the whole tree
	hkMoppAssemblerNodeInfo(const hkMoppTreeNode *source, const hkVector4 &grid)
	{
		updateExtents(source, grid);
		shift = 16;
		accum_offset[2] = 0;
		accum_offset[1] = 0;
		accum_offset[0] = 0;
		depth = -1;
		code_offset = 0;
		is_finished = false;
		updateOffsetAndSpread(source);
		calcMaxExtentsSignificantBits();
	}

	// a chunk one level below parent
	hkMoppAssemblerNodeInfo(const hkMoppAssemblerNodeInfo *parent, const hkMoppTreeNode *source, const hkVector4 &grid)
	{
		*this = *parent;
		updateOffsetAndSpread(source);
		updateExtents(source, grid);
		depth = parent->depth + 1;
		is_finished = false;
		calcMaxExtentsSignificantBits();
	}

	void updateOffsetAndSpread(const hkMoppTreeNode *source);
	void updateExtents(const hkMoppTreeNode *source, const hkVector4 &grid);
	void calcMaxExtentsSignificantBits();
};

// one chunk of MOPP code: its integer extents snapped to the grid
struct hkMoppAssemblerCutInfo : public hkMoppAssemblerNodeInfo
{
	long low[3];
	long high[3];

	hkMoppAssemblerCutInfo() {}
	hkMoppAssemblerCutInfo(const hkMoppTreeNode *source, const hkVector4 &grid) : hkMoppAssemblerNodeInfo(source, grid) {}
	hkMoppAssemblerCutInfo(const hkMoppAssemblerNodeInfo *parent, const hkMoppTreeNode *source, const hkVector4 &grid) : hkMoppAssemblerNodeInfo(parent, source, grid) {}
	void snap();
};

// a node's extent along one of the first three axes, and along all three
struct mopp_axis_extent
{
	hkReal min;
	hkReal max;
};

struct mopp_node_extents
{
	mopp_axis_extent axis[3];

	mopp_axis_extent &operator[](int i) { return axis[i]; }
	const mopp_axis_extent &operator[](int i) const { return axis[i]; }
};

// a node of the tree under construction; its 32 child/primitive slots
// what the assembler passes record on a node
struct hkMoppAssemblerData
{
	union
	{
		struct
		{
			// written into the code by the last pass
			hkBool emitted;
			// lies on the path to an emitted node
			hkBool marked;
			char unknown02[2];
			// the node starts a rescaled chunk
			unsigned char rescale;
			char unknown05[3];
			// how the bounds are written per axis: 0 none, 1 in bytes
			// relative to the chunk, 2 as absolute 24-bit values
			signed char mode[3];
			long low[3];
			long high[3];
			// where the node's code starts
			int code_position;
		};
		long words[32];
	};
};

struct hkMoppTreeNode
{
	hkMoppTreeNode *parent;
	hkBool is_terminal;
	int num_primitives;
	mopp_node_extents extent;
	unsigned long min_key;
	unsigned long max_key;
	int num_properties;
	unsigned long property_range[2];
	hkMoppAssemblerData code;
	union
	{
		// the primitive of a terminal
		const struct hkMoppCompilerPrimitive *terminal;
		// the axis an inner node is split along, and where
		const hkMoppSplittingPlaneDirection *split_axis;
	};

	void init();
};

// an inner node: the best split found so far and the two subtrees
struct hkMoppTreeInternalNode : public hkMoppTreeNode
{
	hkReal split_low;
	hkReal split_high;
	hkReal split_cost;
	mopp_cost_terms split_terms;
	hkMoppTreeNode *children[2];
	int run_count;
};

// the node storage the caller hands the builder
struct mopp_build_buffers
{
	hkMoppCompilerPrimitive *primitives;
	hkMoppTreeInternalNode *inner;
	hkMoppTreeNode *terminals;
};

// a primitive handed to the compiler: its shape key, and its projection on
// the axis being split (the plane search keeps them ranked)

// a run of primitives
struct mopp_primitive_key
{
	hkMoppCompilerPrimitive *primitives;
	int count;
	int max_list;
};

class hkMoppMaxList;

// the tree builder: its free inner and terminal nodes, the splitting
// directions, and the plane search's ranked list and costs
class hkMoppDefaultSplitter : public hkReferencedObject
{
public:
	hkMoppDefaultSplitter();
	virtual ~hkMoppDefaultSplitter();
	virtual void releaseNode(hkMoppTreeNode *node);
	virtual int getFreeNodes() const;
	virtual hkMoppTreeNode *buildTree(hkMoppMediator *shapes, hkMoppCostFunction *costs, hkMoppDefaultAssembler *nodes, const hkMoppSplitParams *settings, const mopp_build_buffers *buffers);

	static void operator delete(void *block)
	{
		hkMemoryInstance->deallocateChunk(block, ((hkReferencedObject *)block)->m_memSizeAndFlags, 0x19);
	}

	const hkMoppSplitParams *params;
	hkMoppMaxList *list;
	hkMoppTreeInternalNode *free_inner;
	int num_free_inner;
	hkMoppTreeNode *free_nodes;
	int num_free_nodes;
	hkMoppCostFunction *cost;
	hkMoppDefaultAssembler *supply;
	hkMoppMediator *mediator;
	hkMoppTreeNode *root;
	int num_axes;
	hkMoppSplittingPlaneDirection *axes;
	int num_primitive_bits;

	hkMoppTreeNode *createTerminal(hkMoppTreeNode *parent, const mopp_primitive_key *primitive);
	void add_primitive(const mopp_primitive_key *primitive, hkMoppTreeNode *node);
	void resortAxis(const hkMoppTreeNode *node, int *order, hkReal *cost) const;
	void sortLeftAndRight(int side, const hkMoppTreeInternalNode *node, int depth, int *num_spare, int *num_split, hkMoppCompilerPrimitive **next, hkMoppCompilerPrimitive **left_end, hkMoppCompilerPrimitive **right_begin, hkMoppCompilerPrimitive **far_begin);
	void checkplaneLeftPos(int index, hkMoppTreeInternalNode *node, int *position, mopp_split_candidate *c, const mopp_primitive_key *run);
	void findSplittingPlanePositions(hkMoppTreeInternalNode *node, const hkMoppSplittingPlaneDirection *axis, const mopp_primitive_key *run, const hkReal *range, int left_count);
	hkMoppTreeNode *split(hkMoppTreeInternalNode *parent, const mopp_primitive_key *run, int is_right, int depth);
	void groupPrimitives(const mopp_primitive_key *run, const hkMoppTreeInternalNode *node, int depth, mopp_primitive_key *left, mopp_primitive_key *right);
	void distributeMiddle(hkMoppCompilerPrimitive **left_begin, hkMoppCompilerPrimitive **left_end, hkMoppCompilerPrimitive **right_begin, hkMoppCompilerPrimitive **right_end, hkMoppCompilerPrimitive **next, hkMoppCompilerPrimitive **end, const hkMoppTreeNode *node);
};

// the ranked list; the slots past count are null
class hkMoppMaxList
{
public:
	void addElement(hkMoppCompilerPrimitive *item);
	void removeElementsLessThan(hkReal rank);

	int count;
	long capacity;
	hkMoppCompilerPrimitive **items;
	hkMoppCompilerPrimitive *last_removed;
};

// how far a chunk's coordinates can be scaled down relative to its parent
struct hkMoppAssemblerRescaleCommand
{
	hkBool rescaled;
	int steps;
	long offsets[3];
};

// searches the splitting planes of one axis

#endif
