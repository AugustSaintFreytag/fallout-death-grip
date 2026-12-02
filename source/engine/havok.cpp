#include "engine/havok.h"

#include "engine/addresses.h"
#include "utils/memory.h"

namespace sdg::engine {

	using mem::Field;

	namespace {

		// Maximum node tree depth to search. Skeletons and weapon models stay far below.
		constexpr int kMaxDepth = 32;

		bool IsNode(void* sceneObject) {
			void* vtable = Field<void*>(sceneObject, 0);

			return Field<std::uintptr_t>(vtable, kNiObjectVtbl_GetAsNiNode) == kReturnThis;
		}

		void* GetHavokObject(void* worldObject) {
			return Field<void*>(worldObject, kWorldObject_HavokObject);
		}

		void CollectBodyNodes(void* sceneObject, int depth, std::vector<void*>& bodyNodes) {
			if (!sceneObject || depth > kMaxDepth) {
				return;
			}

			if (GetWorldObject(sceneObject)) {
				bodyNodes.push_back(sceneObject);
			}

			if (!IsNode(sceneObject)) {
				return;
			}

			void** children = Field<void**>(sceneObject, kNiNode_Children);
			const std::uint16_t numberOfChildren = Field<std::uint16_t>(sceneObject, kNiNode_NumberOfChildren);

			for (std::uint16_t index = 0; children && index < numberOfChildren; ++index) {
				CollectBodyNodes(children[index], depth + 1, bodyNodes);
			}
		}

	}

	// Returns the Havok world object of a scene object, or null without a physics body.
	void* GetWorldObject(void* sceneObject) {
		void* collisionObject = Field<void*>(sceneObject, kNiObject_CollisionObject);

		if (!collisionObject) {
			return nullptr;
		}

		void* worldObject = Field<void*>(collisionObject, kCollisionObject_WorldObject);

		if (!worldObject || !GetHavokObject(worldObject)) {
			return nullptr;
		}

		return worldObject;
	}

	// Returns the scene objects of a node tree that have a physics body, in tree order.
	//
	// Thread: Main
	std::vector<void*> GetBodyNodes(void* node) {
		std::vector<void*> bodyNodes;
		CollectBodyNodes(node, 0, bodyNodes);

		// Tree order stays the same until the 3D is rebuilt.
		return bodyNodes;
	}

	// Returns the Havok world objects of a node tree in tree order.
	//
	// Thread: Main
	std::vector<void*> GetWorldObjects(void* node) {
		std::vector<void*> worldObjects = GetBodyNodes(node);

		for (void*& worldObject : worldObjects) {
			worldObject = GetWorldObject(worldObject);
		}

		return worldObjects;
	}

	std::uint32_t GetFilterInfo(void* worldObject) {
		return Field<std::uint32_t>(GetHavokObject(worldObject), kHavokObject_FilterInfo);
	}

	// Writes the collision filter info of a world object and updates the Havok world.
	//
	// Thread: Main
	void SetFilterInfo(void* worldObject, std::uint32_t filterInfo) {
		using UpdateCollisionFilterFn = void(__thiscall*)(void* worldObject);

		Field<std::uint32_t>(GetHavokObject(worldObject), kHavokObject_FilterInfo) = filterInfo;
		mem::VirtualFunction<UpdateCollisionFilterFn>(worldObject, kWorldObjectVtbl_UpdateCollisionFilter)(worldObject);
	}

	bool IsRigidBody(void* worldObject) {
		return Field<std::uint8_t>(GetHavokObject(worldObject), kHavokObject_Type) == kHavokObjectType_RigidBody;
	}

	// Returns true for a rigid body moved by physics.
	bool IsMobile(void* worldObject) {
		if (!IsRigidBody(worldObject)) {
			return false;
		}

		return (Field<std::uint8_t>(GetHavokObject(worldObject), kHavokRigidBody_MotionType) & kMotionType_MobileBit) != 0;
	}

	BodyVelocity GetVelocity(void* worldObject) {
		void* rigidBody = GetHavokObject(worldObject);

		return {Field<Vector3>(rigidBody, kHavokRigidBody_LinearVelocity), Field<Vector3>(rigidBody, kHavokRigidBody_AngularVelocity)};
	}

	// Sets the velocity of a mobile rigid body and wakes the body.
	//
	// Thread: Main
	void SetVelocity(void* worldObject, const BodyVelocity& velocity) {
		using ActivateFn = void(__thiscall*)(void* rigidBody);

		void* rigidBody = GetHavokObject(worldObject);
		Field<Vector3>(rigidBody, kHavokRigidBody_LinearVelocity) = velocity.linear;
		Field<Vector3>(rigidBody, kHavokRigidBody_AngularVelocity) = velocity.angular;

		reinterpret_cast<ActivateFn>(kHavokRigidBody_Activate)(rigidBody);
	}

	// Pushes a rigid body by the given impulse in Havok units.
	//
	// Thread: Main
	void ApplyLinearImpulse(void* worldObject, const Vector3& impulse) {
		using ApplyLinearImpulseFn = void(__thiscall*)(void* rigidBody, const float* impulseVector);

		alignas(16) const float impulseVector[4] = {impulse.x, impulse.y, impulse.z, 0.0f};
		reinterpret_cast<ApplyLinearImpulseFn>(kRigidBody_ApplyLinearImpulse)(worldObject, impulseVector);
	}

	std::uint32_t GetSystemGroup(std::uint32_t filterInfo) {
		return filterInfo >> kFilterInfo_GroupShift;
	}

	// Returns the filter info moved into the given system group, with the linked bit cleared.
	std::uint32_t WithSystemGroup(std::uint32_t filterInfo, std::uint32_t systemGroup) {
		// Without the linked bit and a biped layer, the body ignores all bodies of the group.
		const std::uint32_t lowBits = filterInfo & ((1u << kFilterInfo_GroupShift) - 1) & ~kFilterInfo_Linked;

		return lowBits | (systemGroup << kFilterInfo_GroupShift);
	}

	bool IsBipedLayer(std::uint32_t filterInfo) {
		const std::uint32_t layer = filterInfo & kFilterInfo_LayerMask;

		return layer == kCollisionLayer_Biped || layer == kCollisionLayer_BipedNoCC;
	}

}
