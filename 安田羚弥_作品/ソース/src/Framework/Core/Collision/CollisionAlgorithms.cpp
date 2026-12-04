#include "CollisionAlgorithms.h"
#include "CollisionManager.h"

namespace
{
	static void ResolvePush
	(
		Engine::Collision::Collider* a,
		Engine::Collision::Collider* b,
		const DirectX::SimpleMath::Vector3& pushVec,
		const char* source
	)
	{
		Engine::Collision::CollisionState stateA = a->GetState();
		Engine::Collision::CollisionState stateB = b->GetState();

		// どちらも感知
		if (stateA == Engine::Collision::CollisionState::Trigger || stateB == Engine::Collision::CollisionState::Trigger)
		{
			return;
		}

		// 相手のレイヤーから押し返されるか
		const bool pushA = a->CanBePushedBy(b->GetLayer());
		const bool pushB = b->CanBePushedBy(a->GetLayer());

		// Aが動く、Bは動かない
		if (stateA == Engine::Collision::CollisionState::Dynamic && stateB == Engine::Collision::CollisionState::Static && pushA)
		{
			auto& max = a->GetMaxPushVector();

			if (std::abs(pushVec.x) > std::abs(max.x)) max.x = pushVec.x;
			if (std::abs(pushVec.y) > std::abs(max.y)) max.y = pushVec.y;
			if (std::abs(pushVec.z) > std::abs(max.z)) max.z = pushVec.z;
		}
		// Aは動かない、Bは動く
		else if (stateA == Engine::Collision::CollisionState::Static && stateB == Engine::Collision::CollisionState::Dynamic && pushB)
		{
			auto& max = b->GetMaxPushVector();

			DirectX::SimpleMath::Vector3 invPushVec = -pushVec;

			if (std::abs(invPushVec.x) > std::abs(max.x)) max.x = invPushVec.x;
			if (std::abs(invPushVec.y) > std::abs(max.y)) max.y = invPushVec.y;
			if (std::abs(invPushVec.z) > std::abs(max.z)) max.z = invPushVec.z;
		}
		// 両方動く
		else if (stateA == Engine::Collision::CollisionState::Dynamic && stateB == Engine::Collision::CollisionState::Dynamic)
		{
			auto& maxA = a->GetMaxPushVector();
			auto& maxB = b->GetMaxPushVector();

			DirectX::SimpleMath::Vector3 halfPushA = pushVec * 0.5f;
			DirectX::SimpleMath::Vector3 halfPushB = -pushVec * 0.5f;

			// Aが押し返される
			if(pushA)
			{
				if (std::abs(halfPushA.x) > std::abs(maxA.x)) maxA.x = halfPushA.x;
				if (std::abs(halfPushA.y) > std::abs(maxA.y)) maxA.y = halfPushA.y;
				if (std::abs(halfPushA.z) > std::abs(maxA.z)) maxA.z = halfPushA.z;
			}

			// Bが押し返される
			if(pushB)
			{
				if (std::abs(halfPushB.x) > std::abs(maxB.x)) maxB.x = halfPushB.x;
				if (std::abs(halfPushB.y) > std::abs(maxB.y)) maxB.y = halfPushB.y;
				if (std::abs(halfPushB.z) > std::abs(maxB.z)) maxB.z = halfPushB.z;
			}
		}
	}

	DirectX::SimpleMath::Vector3 ClosestPointOnTriangle(
		const DirectX::SimpleMath::Vector3& p,
		const DirectX::SimpleMath::Vector3& v0,
		const DirectX::SimpleMath::Vector3& v1,
		const DirectX::SimpleMath::Vector3& v2)
	{
		DirectX::SimpleMath::Vector3 ab = v1 - v0;
		DirectX::SimpleMath::Vector3 ac = v2 - v0;
		DirectX::SimpleMath::Vector3 ap = p  - v0;
		float d1 = ab.Dot(ap);
		float d2 = ac.Dot(ap);
		if (d1 <= 0.0f && d2 <= 0.0f)return v0;

		DirectX::SimpleMath::Vector3 bp = p - v1;
		float d3 = ab.Dot(bp);
		float d4 = ac.Dot(bp);
		if (d3 >= 0.0f && d4 <= d3) return v1;

		float vc = d1 * d4 - d3 * d2;
		if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
		{
			float v = d1 / (d1 - d3);
			return v0 + ab * v;
		}

		DirectX::SimpleMath::Vector3 cp = p - v2;
		float d5 = ab.Dot(cp);
		float d6 = ac.Dot(cp);
		if (d6 >= 0.0f && d5 <= d6) return v2;

		float vb = d5 * d2 - d1 * d6;
		if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
		{
			float w = d2 / (d2 - d6);
			return v0 + ac * w;
		}

		float va = d3 * d6 - d5 * d4;
		if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
		{
			float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
			return v1 + (v2 - v1) * w;
		}

		float denom = 1.0f / (va + vb + vc);
		float v = vb * denom;
		float w = vc * denom;
		return v0 + ab * v + ac * w;
	}

	static bool ComputeOBBPushVector
	(
		const DirectX::BoundingOrientedBox& a,
		const DirectX::BoundingOrientedBox& b,
		DirectX::SimpleMath::Vector3& pushVec
	)
	{
		// OBBのローカル軸をワールド空間へ
		const DirectX::SimpleMath::Matrix rotA = DirectX::SimpleMath::Matrix::CreateFromQuaternion(a.Orientation);
		const DirectX::SimpleMath::Matrix rotB = DirectX::SimpleMath::Matrix::CreateFromQuaternion(b.Orientation);

		DirectX::SimpleMath::Vector3 axisA[3] =
		{
			DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::UnitX,rotA),
			DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::UnitY,rotA),
			DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::UnitZ,rotA)
		};

		DirectX::SimpleMath::Vector3 axisB[3] =
		{
			DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::UnitX,rotB),
			DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::UnitY,rotB),
			DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::UnitZ,rotB)
		};

		// 正規化
		for (int i = 0; i < 3; ++i)
		{
			axisA[i].Normalize();
			axisB[i].Normalize();
		}

		const DirectX::SimpleMath::Vector3 centerDelta = DirectX::SimpleMath::Vector3(a.Center) - DirectX::SimpleMath::Vector3(b.Center);

		float minOverlap = FLT_MAX;
		DirectX::SimpleMath::Vector3 bestAxis = DirectX::SimpleMath::Vector3::Zero;

		auto TestAxis = [&](DirectX::SimpleMath::Vector3 axis) ->bool
			{
				const float axisLengthSq = axis.LengthSquared();

				// 平行軸は無視
				if (axisLengthSq < 0.001f) return true;

				axis.Normalize();

				// Aを投影した半径
				const float radiusA =
					a.Extents.x * std::abs(axisA[0].Dot(axis)) +
					a.Extents.y * std::abs(axisA[1].Dot(axis)) +
					a.Extents.z * std::abs(axisA[2].Dot(axis));

				// Bを投影した半径
				const float radiusB =
					b.Extents.x * std::abs(axisB[0].Dot(axis)) +
					b.Extents.y * std::abs(axisB[1].Dot(axis)) +
					b.Extents.z * std::abs(axisB[2].Dot(axis));

				const float distance = std::abs(centerDelta.Dot(axis));

				const float overlap = radiusA + radiusB - distance;

				// 分離軸
				if (overlap < 0.0f) return false;

				// 最小のめり込み量を持つ軸を採用
				if (overlap < minOverlap)
				{
					minOverlap = overlap;
					bestAxis = axis;
				}

				return true;
			};

		// Aの３軸
		for (int i = 0; i < 3; ++i)
		{
			if (!TestAxis(axisA[i])) return false;
		}

		// Bの３軸
		for (int i = 0; i < 3; ++i)
		{
			if (!TestAxis(axisB[i])) return false;
		}

		// Aの軸 * Bの軸
		for (int i = 0; i < 3; ++i)
		{
			for (int j = 0; j < 3; ++j)
			{
				DirectX::SimpleMath::Vector3 axis = axisA[i].Cross(axisB[j]);

				if (!TestAxis(axis)) return false;
			}
		}

		// 押し戻す方向を「B -> A」に統一
		if (bestAxis.Dot(centerDelta) < 0.0f)
		{
			bestAxis = -bestAxis;
		}

		pushVec = bestAxis * minOverlap;

		return true;
	}

	static bool ComputeBoxTrianglePushVector
	(
		const DirectX::BoundingOrientedBox& box,
		const DirectX::SimpleMath::Vector3& v0,
		const DirectX::SimpleMath::Vector3& v1,
		const DirectX::SimpleMath::Vector3& v2,
		DirectX::SimpleMath::Vector3& pushVec
	)
	{
		const DirectX::SimpleMath::Vector3 boxCenter = DirectX::SimpleMath::Vector3(box.Center);

		// OBBのローカル軸をワールド空間へ
		const DirectX::SimpleMath::Matrix rotation = DirectX::SimpleMath::Matrix::CreateFromQuaternion(box.Orientation);

		DirectX::SimpleMath::Vector3 boxAxis[3] =
		{
			DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::UnitX,rotation),
			DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::UnitY,rotation),
			DirectX::SimpleMath::Vector3::TransformNormal(DirectX::SimpleMath::Vector3::UnitZ,rotation)
		};

		for (auto& axis : boxAxis)
		{
			axis.Normalize();
		}

		const DirectX::SimpleMath::Vector3 triangleEdges[3] =
		{
			v1 - v0,
			v2 - v1,
			v0 - v2
		};

		const DirectX::SimpleMath::Vector3 triangleNormal = (v1 - v0).Cross(v2 - v0);

		if (triangleNormal.LengthSquared() < 0.001f)
		{
			return false;
		}

		DirectX::SimpleMath::Vector3 axes[13];
		int axisCount = 0;

		// Boxの３軸
		axes[axisCount++] = boxAxis[0];
		axes[axisCount++] = boxAxis[1];
		axes[axisCount++] = boxAxis[2];

		// Triangleの法線
		DirectX::SimpleMath::Vector3 triNormal = triangleNormal;
		triNormal.Normalize();
		axes[axisCount++] = triNormal;

		// Box軸 ＊ Triangle辺
		for (int i = 0; i < 3; ++i)
		{
			for (int j = 0; j < 3; ++j)
			{
				DirectX::SimpleMath::Vector3 axis = boxAxis[i].Cross(triangleEdges[j]);

				if (axis.LengthSquared() < 0.001f)
				{
					continue;
				}

				axis.Normalize();
				axes[axisCount++] = axis;
			}
		}

		float minOverlap = FLT_MAX;
		DirectX::SimpleMath::Vector3 bestAxis = DirectX::SimpleMath::Vector3::Zero;

		const DirectX::SimpleMath::Vector3 triangleCenter = (v0 + v1 + v2) / 3.0f;

		for (int i = 0; i < axisCount; ++i)
		{
			DirectX::SimpleMath::Vector3 axis = axes[i];

			// Boxの投影半径
			float boxRadius =
				box.Extents.x * std::abs(boxAxis[0].Dot(axis)) +
				box.Extents.y * std::abs(boxAxis[1].Dot(axis)) +
				box.Extents.z * std::abs(boxAxis[2].Dot(axis));

			// Box中心を基準にした投影
			float boxCenterProjection = boxCenter.Dot(axis);

			float boxMin = boxCenterProjection - boxRadius;
			float boxMax = boxCenterProjection + boxRadius;

			// Triangleの投影
			float p0 = v0.Dot(axis);
			float p1 = v1.Dot(axis);
			float p2 = v2.Dot(axis);

			float triangleMin = std::min({ p0,p1,p2 });
			float triangleMax = std::max({ p0,p1,p2 });

			// 分離してる
			if (boxMax < triangleMin || triangleMax < boxMin)
			{
				return false;
			}

			float overlap = std::min(boxMax, triangleMax) - std::max(boxMin, triangleMin);

			if (overlap < minOverlap)
			{
				minOverlap = overlap;
				bestAxis = axis;
			}
		}

		if (minOverlap <= 0.0f)
		{
			return false;
		}

		// BoxをTriangleから離す方向へ向ける
		DirectX::SimpleMath::Vector3 centerDelta = boxCenter - triangleCenter;

		if (centerDelta.Dot(bestAxis) < 0.0f)
		{
			bestAxis = -bestAxis;
		}

		pushVec = bestAxis * minOverlap;

		return true;
	}
}

bool Engine::Collision::CollisionAlgorithm::AABBvsAABB(AABBCollider* a, AABBCollider* b)
{
	DirectX::BoundingBox wa, wb;
	a->GetLocalBox().Transform(wa, a->GetOwner().GetWorldMatrix());
	b->GetLocalBox().Transform(wb, b->GetOwner().GetWorldMatrix());

	if (!wa.Intersects(wb))
	{
		return false;
	}

	float diffX = wa.Center.x - wb.Center.x;
	float diffZ = wa.Center.z - wb.Center.z;

	float overlapX = (wa.Extents.x + wb.Extents.x) - std::abs(diffX);
	float overlapZ = (wa.Extents.z + wb.Extents.z) - std::abs(diffZ);

	DirectX::SimpleMath::Vector3 pushVec = { 0,0,0 };

	if (overlapX < overlapZ)
	{
		pushVec.x = (diffX > 0) ? overlapX : -overlapX;
	}
	else
	{
		pushVec.z = (diffZ > 0) ? overlapZ : -overlapZ;
	}

	ResolvePush(a, b, pushVec, "AABBvsAABB");

	return true;
}

bool Engine::Collision::CollisionAlgorithm::AABBvsSphere(AABBCollider* a, SphereCollider* b)
{
	DirectX::BoundingBox wa;
	a->GetLocalBox().Transform(wa, a->GetOwner().GetWorldMatrix());
	DirectX::BoundingSphere wb;
	b->GetLocalSphere().Transform(wb, b->GetOwner().GetWorldMatrix());

	if (!wa.Intersects(wb)) return false;

	DirectX::SimpleMath::Vector3 centerA = wa.Center;
	DirectX::SimpleMath::Vector3 extentsA = wa.Extents;
	DirectX::SimpleMath::Vector3 centerB = wb.Center;

	DirectX::SimpleMath::Vector3 minA = centerA - extentsA;
	DirectX::SimpleMath::Vector3 maxA = centerA + extentsA;

	DirectX::SimpleMath::Vector3 closestPoint;
	closestPoint.x = std::max(minA.x, std::min(centerB.x, maxA.x));
	closestPoint.y = std::max(minA.y, std::min(centerB.y, maxA.y));
	closestPoint.z = std::max(minA.z, std::min(centerB.z, maxA.z));

	DirectX::SimpleMath::Vector3 pushVec = { 0,0,0 };

	if (closestPoint != centerB)
	{
		DirectX::SimpleMath::Vector3 dir = closestPoint - centerB;
		float distance = dir.Length();

		if (distance > 0.0f)
		{
			dir /= distance;

			float overlap = wb.Radius - distance;

			pushVec = dir * overlap;
		}
	}
	else
	{
		float overlapX = extentsA.x - std::abs(centerB.x - centerA.x);
		float overlapY = extentsA.y - std::abs(centerB.y - centerA.y);
		float overlapZ = extentsA.z - std::abs(centerB.z - centerA.z);

		float signX = (centerA.x > centerB.x) ? 1.0f : -1.0f;
		float signY = (centerA.y > centerB.y) ? 1.0f : -1.0f;
		float signZ = (centerA.z > centerB.z) ? 1.0f : -1.0f;

		if (overlapX < overlapY && overlapX < overlapZ)
		{
			pushVec.x = signX * (overlapX + wb.Radius);
		}
		else if (overlapY < overlapX && overlapY < overlapZ)
		{
			pushVec.y = signY * (overlapY + wb.Radius);
		}
		else
		{
			pushVec.z = signZ * (overlapZ + wb.Radius);
		}
	}

	if (pushVec != DirectX::SimpleMath::Vector3::Zero)
	{
		ResolvePush(a, b, pushVec, "AABBvsSphere");
	}

	return true;
}

bool Engine::Collision::CollisionAlgorithm::AABBvsOBB(AABBCollider* a, OBBCollider* b)
{
	// ワールド空間のAABBとOBB取得
	DirectX::BoundingBox boxA;
	a->GetLocalBox().Transform(boxA, a->GetOwner().GetWorldMatrix());

	DirectX::BoundingOrientedBox boxB;
	b->GetLocalOBB().Transform(boxB, b->GetOwner().GetWorldMatrix());

	// AABBをOBBとして扱う
	DirectX::BoundingOrientedBox obbA;

	obbA.Center = boxA.Center;
	obbA.Extents = boxA.Extents;
	obbA.Orientation = DirectX::SimpleMath::Quaternion::Identity;

	DirectX::SimpleMath::Vector3 pushVec;

	if (!ComputeOBBPushVector(obbA, boxB, pushVec))
	{
		return false;
	}

	ResolvePush(a, b, pushVec, "AABBvsOBB");

	return true;
}

bool Engine::Collision::CollisionAlgorithm::AABBvsCapsule(AABBCollider* a, CapsuleCollider* b)
{
	// ワールド空間の形状を取得
	DirectX::BoundingBox wa;
	a->GetLocalBox().Transform(wa, a->GetOwner().GetWorldMatrix());

	DirectX::SimpleMath::Vector3 segStart	= b->GetWorldBottom();
	DirectX::SimpleMath::Vector3 segEnd		= b->GetWorldTop();
	float capsuleRadius = b->GetScaledRadius();

	if (!wa.Intersects(b->GetCurrentAABB()))
	{
		return false;
	}

	DirectX::SimpleMath::Vector3 segDir = segEnd - segStart;
	float segLengthSq = segDir.LengthSquared();

	DirectX::SimpleMath::Vector3 closestOnSegment = segStart;

	if (segLengthSq > 0.00001f)
	{
		float t = (wa.Center - segStart).Dot(segDir) / segLengthSq;
		t = std::max(0.0f, std::min(1.0f, t));
		closestOnSegment = segStart + segDir * t;
	}

	// 最近接点とAABBの表面上の最近接点を決める
	DirectX::SimpleMath::Vector3 closestOnAABB;
	closestOnAABB.x = std::max(wa.Center.x - wa.Extents.x, std::min(closestOnSegment.x, wa.Center.x + wa.Extents.x));
	closestOnAABB.y = std::max(wa.Center.y - wa.Extents.y, std::min(closestOnSegment.y, wa.Center.y + wa.Extents.y));
	closestOnAABB.z = std::max(wa.Center.z - wa.Extents.z, std::min(closestOnSegment.z, wa.Center.z + wa.Extents.z));

	DirectX::SimpleMath::Vector3 dir = closestOnAABB - closestOnSegment;
	float distanceSq = dir.LengthSquared();

	if(distanceSq > 0.0f)
	{
		float distance = std::sqrt(distanceSq);

		if (distance >= capsuleRadius)
		{
			return false;
		}

		dir /= distance;

		float overlap = capsuleRadius - distance;

		// 押し返しベクトルの計算
		DirectX::SimpleMath::Vector3 pushVec = dir * overlap;

		ResolvePush(a, b, pushVec, "AABBvsCapsule");

		return true;
	}

	// AABB内部にカプセルがある場合、押し返しベクトルを計算する
	float dx = wa.Extents.x - std::abs(closestOnSegment.x - wa.Center.x);
	float dy = wa.Extents.y - std::abs(closestOnSegment.y - wa.Center.y);
	float dz = wa.Extents.z - std::abs(closestOnSegment.z - wa.Center.z);

	DirectX::SimpleMath::Vector3 normal;
	float penetration;

	if (dx < dy && dx < dz)
	{
		normal = { closestOnSegment.x >= wa.Center.x ? 1.0f : -1.0f, 0, 0 };
		penetration = capsuleRadius + dx;
	}
	else if (dy < dz)
	{
		normal = { 0.0f, closestOnSegment.y >= wa.Center.y ? 1.0f : -1.0f, 0};
		penetration = capsuleRadius + dy;
	}
	else
	{
		normal = { 0, 0, closestOnSegment.z >= wa.Center.z ? 1.0f : -1.0f };
		penetration = capsuleRadius + dz;
	}

	DirectX::SimpleMath::Vector3 pushVec = normal * penetration;

	ResolvePush(a, b, pushVec, "AABBvs Capsule");

	return true;
}

bool Engine::Collision::CollisionAlgorithm::AABBvsMesh(AABBCollider* a, MeshCollider* b)
{
	// ワールド空間のAABBを取得
	DirectX::BoundingBox boxA;
	a->GetLocalBox().Transform(boxA, a->GetOwner().GetWorldMatrix());

	if (!boxA.Intersects(b->GetCurrentAABB())) return false;

	const auto& vertices = b->GetVertices();

	if (vertices.empty() || vertices.size() % 3 != 0)
	{
		return false;
	}

	const DirectX::SimpleMath::Matrix meshWorld	 = b->GetOwner().GetWorldMatrix();

	bool isHitAny = false;

	float minOverlap = FLT_MAX;

	DirectX::SimpleMath::Vector3 bestPushVec = DirectX::SimpleMath::Vector3::Zero;

	//AABBをOBBとして扱う
	DirectX::BoundingOrientedBox obb;

	obb.Center = boxA.Center;
	obb.Extents = boxA.Extents;
	obb.Orientation = DirectX::SimpleMath::Quaternion::Identity;

	for (const auto& tri : b->GetTriangles())
	{
		if (!tri.localAABB.Intersects(a->GetCurrentAABB()))
		{
			continue;
		}

		DirectX::SimpleMath::Vector3 v0 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex], meshWorld);
		DirectX::SimpleMath::Vector3 v1 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex+1], meshWorld);
		DirectX::SimpleMath::Vector3 v2 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex+2], meshWorld);

		DirectX::SimpleMath::Vector3 pushVec;

		if (!ComputeBoxTrianglePushVector(obb, v0, v1, v2, pushVec))
		{
			continue;
		}

		float overlap = pushVec.Length();

		if (overlap < minOverlap)
		{
			minOverlap = overlap;
			bestPushVec = pushVec;
			isHitAny = true;
		}
	}

	if (!isHitAny)
	{
		return false;
	}

	ResolvePush(a, b, bestPushVec, "AABBvsMesh");

	return true;
}

bool Engine::Collision::CollisionAlgorithm::OBBvsOBB(OBBCollider* a, OBBCollider* b)
{
	// ワールド空間のOBBを取得
	DirectX::BoundingOrientedBox boxA, boxB;
	a->GetLocalOBB().Transform(boxA, a->GetOwner().GetWorldMatrix());
	b->GetLocalOBB().Transform(boxB, b->GetOwner().GetWorldMatrix());

	DirectX::SimpleMath::Vector3 pushVec;

	if (!ComputeOBBPushVector(boxA, boxB, pushVec)) 
	{
		return false;
	}

	ResolvePush(a, b, pushVec, "AABBvsOBB");

	return true;
}

bool Engine::Collision::CollisionAlgorithm::OBBvsSphere(OBBCollider* a, SphereCollider* b)
{
	// ワールド空間のOBBと球を取得
	DirectX::BoundingOrientedBox wa;
	a->GetLocalOBB().Transform(wa, a->GetOwner().GetWorldMatrix());

	DirectX::BoundingSphere wb;
	b->GetLocalSphere().Transform(wb, b->GetOwner().GetWorldMatrix());

	if (!wa.Intersects(wb))
	{
		return false;
	}

	DirectX::SimpleMath::Vector3 centerA = wa.Center;
	DirectX::SimpleMath::Vector3 centerB = wb.Center;
	DirectX::SimpleMath::Vector3 dir = centerA - centerB;

	// 押し戻し計算
	float distance = dir.Length();
	DirectX::SimpleMath::Vector3 pushVec = { 0, 0, 0 };

	if (distance > 0.0f)
	{
		dir /= distance;
		float boxRadius = std::abs(wa.Extents.x * dir.x) + std::abs(wa.Extents.y * dir.y) + std::abs(wa.Extents.z * dir.z);
		float overlap = (boxRadius + wb.Radius) - distance;

		if (overlap > 0.0f)
		{
			pushVec = dir * overlap;
		}
	}
	else
	{
		pushVec = DirectX::SimpleMath::Vector3::Up * (wa.Extents.y + wb.Radius);
	}

	ResolvePush(a, b, pushVec, "AABBvsSphere");

	return true;
}

bool Engine::Collision::CollisionAlgorithm::OBBvsCapsule(OBBCollider* a, CapsuleCollider* b)
{
	// ワールド空間のOBBを取得
	DirectX::BoundingOrientedBox wa;
	a->GetLocalOBB().Transform(wa, a->GetOwner().GetWorldMatrix());

	if (!wa.Intersects(b->GetCurrentAABB()))
	{
		return false;
	}

	DirectX::SimpleMath::Vector3 segStart	= b->GetWorldBottom();
	DirectX::SimpleMath::Vector3 segEnd		= b->GetWorldTop();

	float capsuleRadius = b->GetScaledRadius();

	// OBBの回転をワールドからローカルへ
	DirectX::SimpleMath::Matrix rotation = DirectX::SimpleMath::Matrix::CreateFromQuaternion(wa.Orientation);

	DirectX::SimpleMath::Matrix inverseRotation = rotation.Invert();

	// カプセルの線分をOBBのローカル空間に変換
	DirectX::SimpleMath::Vector3 localSegStart	= DirectX::SimpleMath::Vector3::Transform(segStart - wa.Center, inverseRotation);
	DirectX::SimpleMath::Vector3 localSegEnd	= DirectX::SimpleMath::Vector3::Transform(segEnd - wa.Center, inverseRotation);
	DirectX::SimpleMath::Vector3 localSegCenter = DirectX::SimpleMath::Vector3::Zero;

	// 線分
	DirectX::SimpleMath::Vector3 segDir = localSegEnd - localSegStart;

	float segLengthSq = segDir.LengthSquared();
	DirectX::SimpleMath::Vector3 closestOnSegment = localSegStart;

	if (segLengthSq > 0.00001f)
	{
		float t = (-localSegStart).Dot(segDir) / segLengthSq;
		t = std::max(0.0f, std::min(1.0f, t));
		closestOnSegment = localSegStart + segDir * t;
	}

	DirectX::SimpleMath::Vector3 min(-wa.Extents.x, -wa.Extents.y, -wa.Extents.z);
	DirectX::SimpleMath::Vector3 max( wa.Extents.x,  wa.Extents.y,  wa.Extents.z);

	// AABB上の最近接点を求める
	DirectX::SimpleMath::Vector3 closestOnAABB;

	closestOnAABB.x = std::max(min.x, std::min(closestOnSegment.x, max.x));
	closestOnAABB.y = std::max(min.y, std::min(closestOnSegment.y, max.y));
	closestOnAABB.z = std::max(min.z, std::min(closestOnSegment.z, max.z));

	DirectX::SimpleMath::Vector3 localDir = closestOnAABB - closestOnSegment;

	float distance = localDir.Length();

	if (distance >= capsuleRadius)
	{
		return false;
	}

	// 押し戻し計算
	DirectX::SimpleMath::Vector3 pushVec = { 0,0,0 };
	
	if (distance > 0.0f)
	{
		localDir /= distance;
		float overlap = capsuleRadius - distance;
		pushVec = DirectX::SimpleMath::Vector3::TransformNormal(localDir, rotation) * overlap;
	}
	else
	{
		// 距離が0の場合、最も近いOBBの面の法線方向に押し戻す
		float dx = wa.Extents.x - std::abs(closestOnSegment.x);
		float dy = wa.Extents.y - std::abs(closestOnSegment.y);
		float dz = wa.Extents.z - std::abs(closestOnSegment.z);

		DirectX::SimpleMath::Vector3 localNormal = { 0,0,0 };

		if (dx < dy && dx < dz)
		{
			localNormal = DirectX::SimpleMath::Vector3(closestOnSegment.x >= 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f);

			float overlap = capsuleRadius + dx;

			pushVec = DirectX::SimpleMath::Vector3::TransformNormal(localNormal, rotation) * overlap;
		}
		else if (dy < dz)
		{
			localNormal = DirectX::SimpleMath::Vector3(0.0f,closestOnSegment.y >= 0.0f ? 1.0f : -1.0f,0.0f);

			float overlap = capsuleRadius + dy;

			pushVec = DirectX::SimpleMath::Vector3::TransformNormal(localNormal,rotation) * overlap;
		}
		else
		{
			localNormal = DirectX::SimpleMath::Vector3(0.0f,0.0f,closestOnSegment.z >= 0.0f ? 1.0f : -1.0f);

			float overlap = capsuleRadius + dz;

			pushVec = DirectX::SimpleMath::Vector3::TransformNormal(localNormal,rotation) * overlap;
		}
	}

	ResolvePush(a, b, pushVec, "OBBvsCapsule");

	return true;
}

bool Engine::Collision::CollisionAlgorithm::OBBvsMesh(OBBCollider* a, MeshCollider* b)
{
	// ワールド空間のOBB取得
	DirectX::BoundingOrientedBox boxA;
	a->GetLocalOBB().Transform(boxA, a->GetOwner().GetWorldMatrix());

	if (!boxA.Intersects(b->GetCurrentAABB()))
	{
		return false;
	}

	const auto& vertices = b->GetVertices();

	if (vertices.empty() || vertices.size() % 3 != 0)
	{
		return false;
	}

	DirectX::SimpleMath::Matrix meshWorld = b->GetOwner().GetWorldMatrix();

	// 押し戻し計算

	bool isHitAny = false;
	float minOverlap = FLT_MAX;
	DirectX::SimpleMath::Vector3 bestPushVec = DirectX::SimpleMath::Vector3::Zero;

	for (const auto& tri : b->GetTriangles())
	{
		if (!tri.localAABB.Intersects(a->GetCurrentAABB()))
		{
			continue;
		}

		DirectX::SimpleMath::Vector3 v0 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex], meshWorld);
		DirectX::SimpleMath::Vector3 v1 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex + 1], meshWorld);
		DirectX::SimpleMath::Vector3 v2 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex + 2], meshWorld);

		DirectX::SimpleMath::Vector3 pushVec;

		if (!ComputeBoxTrianglePushVector(boxA, v0, v1, v2, pushVec))
		{
			continue;
		}

		float overlap = pushVec.Length();

		if (overlap < minOverlap)
		{
			minOverlap = overlap;
			bestPushVec = pushVec;
			isHitAny = true;
		}
	}

	if (!isHitAny)
	{
		return false;
	}

	ResolvePush(a, b, bestPushVec, "OBBvsMesh");
	
	return true;
}

bool Engine::Collision::CollisionAlgorithm::SpherevsSphere(SphereCollider* a, SphereCollider* b)
{
	DirectX::BoundingSphere wa, wb;
	a->GetLocalSphere().Transform(wa, a->GetOwner().GetWorldMatrix());
	b->GetLocalSphere().Transform(wb, b->GetOwner().GetWorldMatrix());

	if (!wa.Intersects(wb)) return false;

	DirectX::SimpleMath::Vector3 centerA = wa.Center;
	DirectX::SimpleMath::Vector3 centerB = wb.Center;

	DirectX::SimpleMath::Vector3 dir = centerA - centerB;
	float distance = dir.Length();

	if (distance > 0.0f)
	{
		dir /= distance;
		float overlap = (wa.Radius + wb.Radius) - distance;

		// 押し戻し計算
		DirectX::SimpleMath::Vector3 pushVec = dir * overlap;

		ResolvePush(a, b, pushVec, "SpherevsSphere");
	}

	return true;
}

bool Engine::Collision::CollisionAlgorithm::SpherevsCapsule(SphereCollider* a, CapsuleCollider* b)
{
	// ワールド空間状の球を取得
	DirectX::BoundingSphere sphereA;
	a->GetLocalSphere().Transform(sphereA, a->GetOwner().GetWorldMatrix());

	// ワールド空間のカプセルの半径とセグメントの両端を取得
	DirectX::SimpleMath::Vector3 segStart = b->GetWorldBottom();
	DirectX::SimpleMath::Vector3 segEnd = b->GetWorldTop();
	float capsuleRadius = b->GetScaledRadius();

	// 球の中心からカプセルのセグメントへの最近接点を計算
	DirectX::SimpleMath::Vector3 segDir = segEnd - segStart;
	float segLengthSquared = segDir.LengthSquared();

	DirectX::SimpleMath::Vector3 closestPoint;

	if (segLengthSquared < 0.0001f)
	{
		closestPoint = segStart;
	}
	else
	{
		DirectX::SimpleMath::Vector3 v = sphereA.Center - segStart;
		float t = v.Dot(segDir) / segLengthSquared;
		t = std::max(0.0f, std::min(1.0f, t));

		// 最近接点を計算
		closestPoint = segStart + segDir * t;
	}

	// 球の中心とカプセルの最近接点で判定をする
	DirectX::SimpleMath::Vector3 dir = sphereA.Center - closestPoint;
	float distance = dir.Length();
	float totalRadius = sphereA.Radius + capsuleRadius;

	if (distance >= totalRadius)
	{
		// めり込み無し
		return false;
	}

	// 押し戻し計算
	DirectX::SimpleMath::Vector3 pushVec = { 0,0,0 };
	if (distance > 0.0f)
	{
		dir /= distance;
		float overlap = totalRadius - distance;
		pushVec = dir * overlap;
	}
	else
	{
		// 球の中心がカプセルのセグメント上にある場合、適当な方向に押し返す
		pushVec = DirectX::SimpleMath::Vector3::Up * totalRadius;
	}

	ResolvePush(a, b, pushVec, "SpherevsCapsule");

	return true;
}

bool Engine::Collision::CollisionAlgorithm::SpherevsMesh(SphereCollider* a, MeshCollider* b)
{
	// ワールド空間の球を取得
	DirectX::BoundingSphere wa;
	a->GetLocalSphere().Transform(wa, a->GetOwner().GetWorldMatrix());

	if (!wa.Intersects(b->GetCurrentAABB()))
	{
		return false;
	}


	DirectX::SimpleMath::Matrix meshWorld = b->GetOwner().GetWorldMatrix();
	DirectX::SimpleMath::Matrix meshWorldInv = meshWorld.Invert();

	DirectX::BoundingBox meshLocalCapsuleAABB;
	a->GetCurrentAABB().Transform(meshLocalCapsuleAABB, meshWorldInv);

	const auto& vertices = b->GetVertices();
	if (vertices.empty() || vertices.size() % 3 != 0)
	{
		return false;
	}

	// 押し戻し計算
	bool isHitAny = false;
	float maxOverlap = 0.0f;
	DirectX::SimpleMath::Vector3 bestPushVec = { 0,0,0 };

	for (const auto& tri : b->GetTriangles())
	{
		if (!tri.localAABB.Intersects(meshLocalCapsuleAABB))
		{
			continue;
		}

		DirectX::SimpleMath::Vector3 v0 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex], meshWorld);
		DirectX::SimpleMath::Vector3 v1 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex + 1], meshWorld);
		DirectX::SimpleMath::Vector3 v2 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex + 2], meshWorld);

		if (!wa.Intersects(v0, v1, v2)) continue;
		
		isHitAny = true;

		// 法線計算
		DirectX::SimpleMath::Vector3 edge1 = v1 - v0;
		DirectX::SimpleMath::Vector3 edge2 = v2 - v0;
		DirectX::SimpleMath::Vector3 normal = edge1.Cross(edge2);
		float normalLength = normal.Length();
		if (normalLength <= 0.00001f)
		{
			continue;
		}
		normal /= normalLength;

		float distToPlane = normal.Dot(wa.Center - v0);
		float overlap = wa.Radius - std::abs(distToPlane);

		if (overlap < 0.0f) continue;

		if (maxOverlap < overlap)
		{
			maxOverlap = overlap;
			bestPushVec = normal * ((distToPlane > 0.0f) ? overlap : -overlap);
		}
	}

	if (isHitAny)
	{
		ResolvePush(a, b, bestPushVec, "SpherevsMesh");
		return true;
	}

	return false;
}

bool Engine::Collision::CollisionAlgorithm::CapsulevsCapsule(CapsuleCollider* a, CapsuleCollider* b)
{
	if (!a->GetCurrentAABB().Intersects(b->GetCurrentAABB()))
	{
		return false;
	}

	// カプセルA
	DirectX::SimpleMath::Vector3 p1 = a->GetWorldBottom();
	DirectX::SimpleMath::Vector3 q1 = a->GetWorldTop();
	float r1 = a->GetScaledRadius();

	// カプセルB
	DirectX::SimpleMath::Vector3 p2 = b->GetWorldBottom();
	DirectX::SimpleMath::Vector3 q2 = b->GetWorldTop();
	float r2 = b->GetScaledRadius();

	// 2つの最近接点を求める
	DirectX::SimpleMath::Vector3 d1 = q1 - p1; // 線分Aの方向ベクトル
	DirectX::SimpleMath::Vector3 d2 = q2 - p2; // 線分Bの方向ベクトル
	DirectX::SimpleMath::Vector3 r = p1 - p2;

	float a_val = d1.LengthSquared();
	float e_val = d2.LengthSquared();
	float f_val = d2.Dot(r);

	float t1 = 0.0f;
	float t2 = 0.0f;

	// 線分が点になっていないかチェック
	if (a_val <= 0.00001f && e_val <= 0.00001f)
	{
		t1 = t2 = 0.0f;
	}
	else if (a_val <= 0.00001f)
	{
		t1 = 0.0f;
		t2 = std::max(0.0f, std::min(1.0f, f_val / e_val));
	}
	else
	{
		float c_val = d1.Dot(r);
		if (e_val <= 0.00001f)
		{
			t2 = 0.0f;
			t1 = std::max(0.0f, std::min(1.0f, -c_val / a_val));
		}
		else
		{
			float b_val = d1.Dot(d2);
			float denom = a_val * e_val - b_val * b_val;

			if (denom != 0.0f)
			{
				t1 = std::max(0.0f, std::min(1.0f, (b_val * f_val - c_val * e_val) / denom));
			}
			else
			{
				t1 = 0.0f;
			}

			t2 = (b_val * t1 + f_val) / e_val;

			if (t2 < 0.0f)
			{
				t2 = 0.0f;
				t1 = std::max(0.0f, std::min(1.0f, -c_val / a_val));
			}
			else if (t2 > 1.0f)
			{
				t2 = 1.0f;
				t1 = std::max(0.0f, std::min(1.0f, (b_val - c_val) / a_val));
			}
		}
	}

	DirectX::SimpleMath::Vector3 closestA = p1 + d1 * t1;
	DirectX::SimpleMath::Vector3 closestB = p2 + d2 * t2;

	DirectX::SimpleMath::Vector3 dir = closestA - closestB;
	float distance = dir.Length();
	float totalRadius = r1 + r2;

	if (distance >= totalRadius)
	{
		return false;
	}

	// 押し戻し計算
	DirectX::SimpleMath::Vector3 pushVec = { 0,0,0 };

	if (distance > 0.0f)
	{
		dir /= distance;
		float overlap = totalRadius - distance;
		pushVec = dir * overlap;
	}
	else
	{
		pushVec = DirectX::SimpleMath::Vector3::Up * totalRadius;
	}

	ResolvePush(a, b, pushVec, "CapsulevsCapsule");

	return true;
}

bool Engine::Collision::CollisionAlgorithm::CapsulevsMesh(CapsuleCollider* a, MeshCollider* b)
{
	if (!a->GetCurrentAABB().Intersects(b->GetCurrentAABB()))
	{
		return false;
	}

	DirectX::SimpleMath::Matrix meshWorld = b->GetOwner().GetWorldMatrix();
	DirectX::SimpleMath::Matrix meshWorldInv = meshWorld.Invert();

	DirectX::BoundingBox meshLocalCapsuleAABB;
	a->GetCurrentAABB().Transform(meshLocalCapsuleAABB, meshWorldInv);

	// ワールド空間のカプセルの半径とセグメントの両端を取得
	DirectX::SimpleMath::Vector3 segStart = a->GetWorldBottom();
	DirectX::SimpleMath::Vector3 segEnd   = a->GetWorldTop();
	float capsuleRadius = a->GetScaledRadius();

	// 球の中心からカプセルのセグメントへの最近接点を計算
	DirectX::SimpleMath::Vector3 segDir = segEnd - segStart;

	const auto& vertices = b->GetVertices();
	if (vertices.empty() || vertices.size() % 3 != 0)
	{
		return false;
	}

	// 押し戻し計算
	bool isHitAny = false;
	float maxOverlap = 0.0f;
	DirectX::SimpleMath::Vector3 bestPushVec = { 0,0,0 };

	for (const auto& tri : b->GetTriangles())
	{
		if (!tri.localAABB.Intersects(meshLocalCapsuleAABB))
		{
			continue;
		}

		DirectX::SimpleMath::Vector3 v0 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex],     meshWorld);
		DirectX::SimpleMath::Vector3 v1 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex + 1], meshWorld);
		DirectX::SimpleMath::Vector3 v2 = DirectX::SimpleMath::Vector3::Transform(vertices[tri.vertexStartIndex + 2], meshWorld);

		// 法線計算
		DirectX::SimpleMath::Vector3 edge1  = v1 - v0;
		DirectX::SimpleMath::Vector3 edge2  = v2 - v0;
		DirectX::SimpleMath::Vector3 normal = edge1.Cross(edge2);
		float normalLength = normal.Length();
		if (normalLength <= 0.00001f)
		{
			continue;
		}
		normal /= normalLength;

		float dStart = normal.Dot(segStart - v0);
		float dEnd   = normal.Dot(segEnd   - v0);

		DirectX::SimpleMath::Vector3 closestOnSegment = segStart;
		if (std::abs(dStart) > std::abs(dEnd))
		{
			closestOnSegment = segEnd;
		}

		if (dStart * dEnd < 0.0f)
		{
			float t = dStart / (dStart - dEnd);
			closestOnSegment = segStart + segDir * t;
		}

		DirectX::BoundingSphere testSphere(closestOnSegment, capsuleRadius);

		if (testSphere.Intersects(v0, v1, v2))
		{
			// 三角形上の正確な接点を求める
			DirectX::SimpleMath::Vector3 closestOnTriangle = ClosestPointOnTriangle(closestOnSegment, v0, v1, v2);

			// カプセル上の点と三角形の点のベクトル
			DirectX::SimpleMath::Vector3 diff = closestOnSegment - closestOnTriangle;
			float dist = diff.Length();

			float overlap = capsuleRadius - dist;

			if (overlap > 0.0f)
			{
				isHitAny = true;

				DirectX::SimpleMath::Vector3 pushDir = (dist > 0.00001f) ? (diff / dist) : normal;

				if (overlap > maxOverlap)
				{
					maxOverlap	= overlap;
					bestPushVec = pushDir * overlap;
				}
			}
		}
	}

	if (isHitAny)
	{
		ResolvePush(a, b, bestPushVec, "CapsulevsMesh");
		return true;
	}

	return false;
}