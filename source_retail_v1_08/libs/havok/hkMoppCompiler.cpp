// Havok (PC build): the MOPP compiler's driver. The primitives, the tree's
// node pools and the code all live in one scratch block; the tree is built,
// flushed to the assembler, and the code gets its header.
#include "mopp_compiler_parts.h"

// @retail 0x1006cad0
void mopp_compiler_settings::set_splitter(const hkMoppSplitParams &v)
{
	splitter = v;
}

// @retail 0x1006cb00
void mopp_compiler_settings::set_weights(const hkMoppSplitCostParams &v)
{
	weights = v;
}

// @retail 0x1006cb30
int mopp_compiler_settings::get_code_size(hkMoppMediator *mediator)
{
	return (mediator->getNumPrimitives() + splitter.max_primitives_per_node + 0x1b400) << 4;
}

// @retail 0x1006cb50
mopp_compiler_settings::mopp_compiler_settings(int level) : splitter(level), weights(level)
{
}

// @retail 0x100629f0 (an empty function the linker folded with others)
mopp_compiler_settings::~mopp_compiler_settings()
{
}

// @retail 0x1006cbb0
hkMoppCode *mopp_compiler_settings::compile(hkMoppMediator *mediator, char *buffer, int bufferSize)
{
	const int numPrimitives = mediator->getNumPrimitives() + splitter.max_primitives_per_node;
	mopp_code_writer writer(numPrimitives * 12);
	hkMoppCostFunction cost(weights);
	hkMoppDefaultAssembler assembler(fit, &writer, mediator);
	hkMoppDefaultAssembler *nodeSupply = &assembler;

	const int size = (mediator->getNumPrimitives() + splitter.max_primitives_per_node + 0x1b400) << 4;
	void *memory;
	if (buffer && bufferSize >= size)
	{
		memory = buffer;
	}
	else
	{
		memory = hkMemoryInstance->allocate(size, 0x23);
	}
	mopp_build_buffers buffers;
	buffers.primitives = static_cast<hkMoppCompilerPrimitive *>(memory);
	buffers.inner = static_cast<hkMoppTreeInternalNode *>(static_cast<void *>(buffers.primitives + numPrimitives));
	buffers.terminals = buffers.inner + 4096;
	mediator->getPrimitives(buffers.primitives);

	hkMoppTreeNode *top;
	{
		hkMoppDefaultSplitter nodes;
		top = nodes.buildTree(mediator, &cost, &assembler, &splitter, &buffers);
		nodeSupply->refill(top, &nodes, 0x2000);
	}
	if (memory != buffer)
	{
		hkMemoryInstance->deallocate(memory);
	}
	root = top;

	for (int i = 0; i < 48; i++)
	{
		writer.write_byte(0);
	}
	hkMoppCode *code = static_cast<hkMoppCode *>(writer.detach_code());
	code->m_size = writer.capacity;
	code->m_referenceCount = 1;
	code->m_unknown10 = 255;
	nodeSupply->getScaleInfo(top, code->m_info);
	return code;
}

// @retail 0x1006cd30
void mopp_compiler_settings::set_split(const hkMoppAssemblerParams &s)
{
	fit = s;
}
