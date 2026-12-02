#pragma once

namespace Engine::Collision
{
	class AABBCollider;
	class OBBCollider;
	class SphereCollider;
	class CapsuleCollider;
	class MeshCollider;

	struct CollisionAlgorithm
	{
		static bool AABBvsAABB(AABBCollider* a, AABBCollider* b);
		static bool AABBvsSphere(AABBCollider* a, SphereCollider* b);
		static bool AABBvsOBB(AABBCollider* a, OBBCollider* b);
		static bool AABBvsCapsule(AABBCollider* a, CapsuleCollider* b);
		static bool AABBvsMesh(AABBCollider* a, MeshCollider* b);
		static bool OBBvsOBB(OBBCollider* a, OBBCollider* b);
		static bool OBBvsSphere(OBBCollider* a, SphereCollider* b);
		static bool OBBvsCapsule(OBBCollider* a, CapsuleCollider* b);
		static bool OBBvsMesh(OBBCollider* a, MeshCollider* b);
		static bool SpherevsSphere(SphereCollider* a, SphereCollider* b);
		static bool SpherevsCapsule(SphereCollider* a, CapsuleCollider* b);
		static bool SpherevsMesh(SphereCollider* a, MeshCollider* b);
		static bool CapsulevsCapsule(CapsuleCollider* a, CapsuleCollider* b);
		static bool CapsulevsMesh(CapsuleCollider* a, MeshCollider* b);
	};
}