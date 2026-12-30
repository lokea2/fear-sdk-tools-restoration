// gl_physicsrender.h : draws the physics constraints of a model with OpenGL.

#ifndef __GL_PHYSICSRENDER_H__
#define __GL_PHYSICSRENDER_H__

class Model;
class ModelNode;
class CModelPhysicsShape;
class CPhysicsRagdoll;
class CPhysicsLimitedHinge;
class CPhysicsBallAndSocket;
class CPhysicsStiffSpring;

// the position of a shape in the space of the model
bool GetShapePosition(Model* pModel, ModelNode* pNode, CModelPhysicsShape* pShape, LTVector& vPos);

bool DrawConstraintRagdoll(const CPhysicsRagdoll* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2);
bool DrawConstraintLimitedHinge(const CPhysicsLimitedHinge* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2);
bool DrawConstraintBallAndSocket(const CPhysicsBallAndSocket* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2);
bool DrawConstraintStiffSpring(const CPhysicsStiffSpring* pConstraint, Model* pModel, ModelNode* pNode1, ModelNode* pNode2);

#endif // __GL_PHYSICSRENDER_H__
