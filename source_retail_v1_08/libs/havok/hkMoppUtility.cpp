// Havok (PC build): hkMoppUtility::buildCode. The compiler takes its cost
// weights, fit tolerances and splitter limits from the input, then compiles
// the collection into a scratch buffer sized for it.
#include "hkmopputility.h"

// @retail 0x1006b670
hkMoppCode *hkMoppUtility::buildCode(const hkShapeCollection *shapeCollection, const hkMoppCompilerInput &moppInput)
{
	hkMoppShapeMediator mediator(shapeCollection);
	mopp_compiler_settings compiler(0);
	{
		hkMoppSplitCostParams costParams(0);
		costParams.primitive_split = 1.0f;
		if (!moppInput.m_useShapeKeys)
		{
			costParams.plane_rightness = 0;
		}
		compiler.set_weights(costParams);
	}
	{
		hkMoppAssemblerParams fit;
		fit.relative_internal = moppInput.getRelativeFitToleranceOfInternalNodes();
		fit.absolute_internal = moppInput.getAbsoluteFitToleranceOfInternalNodes();
		fit.absolute_triangles = moppInput.getAbsoluteFitToleranceOfTriangles();
		fit.axis_aligned_triangles = moppInput.getAbsoluteFitToleranceOfAxisAlignedTriangles();
		compiler.set_split(fit);
	}
	{
		hkMoppSplitParams splitParams(0);
		if (moppInput.m_enablePrimitiveSplitting)
		{
			splitParams.max_depth = 50;
		}
		else
		{
			splitParams.max_primitives_per_node = 0;
			splitParams.max_depth = 0;
		}
		splitParams.min_range_max_list_check = 5;
		compiler.set_splitter(splitParams);
	}
	const int bufferSize = compiler.get_code_size(&mediator);
	char *buffer = (char *)hkMemoryInstance->allocate(bufferSize, 0x23);
	hkMoppCode *code = compiler.compile(&mediator, buffer, bufferSize);
	hkMemoryInstance->deallocate(buffer);
	return code;
}
