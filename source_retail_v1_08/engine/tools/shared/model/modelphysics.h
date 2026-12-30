// modelphysics.h : physics data stored with a model (physics-properties,
// physics-shapes and physics-constraints of the lt-model-0 node).

#ifndef __MODELPHYSICS_H__
#define __MODELPHYSICS_H__

#include <string>
#include <vector>
#include "ltbasetypes.h"

class CLTANode;
class ILTOutConverter;
class Model;
class CModelPhysicsShape;
class CModelConstraint;
class CPhysicsWeightSet;
class CLTANodeBuilder;

// Base of the physics constraints (ball-and-socket, hinge, ragdoll, ...).
class CModelConstraint
{
public:
	enum EType { eConstraint_BallAndSocket, eConstraint_StiffSpring, eConstraint_Hinge, eConstraint_LimitedHinge, eConstraint_Ragdoll, eConstraint_Wheel, eConstraint_Prismatic, eConstraintSize };

	CModelConstraint();
	virtual ~CModelConstraint() {}
	virtual EType GetType() const = 0;
	virtual void Write(CLTANodeBuilder& Builder) const = 0;
	virtual bool Read(CLTANode* pNode) = 0;

	std::string m_sName;
	std::string m_sNode1;
	std::string m_sNode2;
	std::string m_sShape1;
	std::string m_sShape2;
	LTVector m_vPosition1;
	LTVector m_vPosition2;
	// The retail constructor clears this flag. LTA I/O leaves it untouched.
	bool m_bConstraintFlag;
};


struct SNodePhysicsProperties
{
	SNodePhysicsProperties();
	~SNodePhysicsProperties();
	bool HasShapes() const { return m_Shapes.size() != 0; }
	void FreeShapes();
	void AddShape(CModelPhysicsShape* pShape);
	bool ReadShape(CLTANode* pNode);
	void Read(CLTANode* pNode);
	void Write(CLTANodeBuilder& Builder) const;
	void WriteShapes(CLTANodeBuilder& Builder) const;

	std::vector<CModelPhysicsShape*> m_Shapes;
	float m_fCoefficientOfRestitution;
	float m_fFriction;
	uint32 m_nCollisionGroup;
};

// Named set of per-node physics weights (physics-weight-sets of the lt-model-0 node).
class CPhysicsWeightSet
{
public:
	~CPhysicsWeightSet();
	void SetName(const char* pszName) { m_sName = pszName; }
	const char* GetName() const { return m_sName.c_str(); }
	void SetNumNodes(uint32 nNumNodes);
	bool Read(Model* pModel, CLTANode* pNode);
	void Write(Model* pModel, CLTANodeBuilder& Builder) const;

	struct SNodeWeight
	{
		SNodeWeight();

		bool m_bPhysics;
		float m_fVelocityGain;
		float m_fHierarchyGain;
	};

	std::vector<SNodeWeight> m_NodeWeights;
	std::string m_sName;
};

class CModelPhysics
{
public:
	CModelPhysics();
	~CModelPhysics();

	void ReadProperties(CLTANode* pNode);
	void WriteProperties(CLTANodeBuilder& Builder) const;

	void FreeConstraints();
	void FreeWeightSets();

	bool ReadConstraint(CLTANode* pNode);
	bool ReadWeightSets(Model* pModel, CLTANode* pNode);
	void WriteConstraints(CLTANodeBuilder& Builder) const;
	void WriteWeightSets(Model* pModel, CLTANodeBuilder& Builder) const;

	std::string							m_sVisibilityNode;
	float								m_fVisibilityRadius;
	float								m_fWeight;
	float								m_fDensity;
	std::vector<CModelConstraint*>	m_Constraints;
	std::vector<CPhysicsWeightSet*>		m_PhysicsWeightSets;
};

template<class TChar> class CStringTableHashCompare;
template<class TChar, class THashCompare> class CStringTableTemplate;
typedef CStringTableTemplate<char, CStringTableHashCompare<char> > TModelStringTable;
// Physics shapes keep a minimum radius of 0.5, and a box keeps a minimum
// half-extent of 0.5 with its convex radius taken out of the half-extents.
float ClampPhysicsRadius(float fRadius);
void AdjustPhysicsBox(const LTVector& vHalfDims, float fRadius, LTVector& vCoreHalfDims, float& fCoreRadius);

bool PackModelPhysics(Model* pModel, ILTOutConverter& file, const TModelStringTable& StringTable);

#endif // __MODELPHYSICS_H__
