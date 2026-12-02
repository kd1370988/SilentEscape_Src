#include "CollisionManager.h"
#include "CollisionAlgorithms.h"

void Engine::Collision::CollisionManager::Add(Collider* collider)
{
	m_allColliders.push_back(collider);
	UpdateColliderCell(collider);
}

void Engine::Collision::CollisionManager::Remove(Collider* collider)
{
	if (!collider) return;

	// グリッドから削除
	if (collider->m_lastCellX != -1 && collider->m_lastCellZ != -1)
	{
		auto& cell = m_grid[collider->m_lastCellX][collider->m_lastCellZ];
		cell.erase(std::remove(cell.begin(), cell.end(), collider), cell.end());

		collider->m_lastCellX = -1;
		collider->m_lastCellZ = -1;
	}

	// 全コライダーから削除
	m_allColliders.erase(std::remove(m_allColliders.begin(), m_allColliders.end(), collider), m_allColliders.end());

	// アクティブコライダーから削除
	m_activeColliders.erase(std::remove(m_activeColliders.begin(), m_activeColliders.end(), collider), m_activeColliders.end());

	// TriggerPairから削除
	auto removeTriggerPair = [collider](auto& pairs)
		{
			std::erase_if(pairs, [collider](const auto& pair)
				{
					return pair.first == collider || pair.second == collider;
				});
		};

	removeTriggerPair(m_currentTriggerPairs);
	removeTriggerPair(m_previousTriggerPairs);
}

void Engine::Collision::CollisionManager::UpdateColliderCell(Collider* collider)
{
	DirectX::SimpleMath::Vector3 center = collider->m_currentAABB.Center;

	int newCellX = GetCellX(center.x);
	int newCellZ = GetCellZ(center.z);

	if (newCellX != collider->m_lastCellX || newCellZ != collider->m_lastCellZ)
	{
		if (collider->m_lastCellX != -1 && collider->m_lastCellZ != -1)
		{
			auto& oldCell = m_grid[collider->m_lastCellX][collider->m_lastCellZ];
			oldCell.erase(std::remove(oldCell.begin(), oldCell.end(), collider), oldCell.end());
		}

		m_grid[newCellX][newCellZ].push_back(collider);
		collider->m_lastCellX = newCellX;
		collider->m_lastCellZ = newCellZ;
	}
}

void Engine::Collision::CollisionManager::Update(const DirectX::SimpleMath::Vector3& activePoint)
{
	static constexpr int dx[] = { 1,0,1,-1 };
	static constexpr int dz[] = { 0,1,1,1 };

	m_activeColliders.reserve(m_allColliders.size());

	// =========== コライダー更新 ===========
	for (auto* collider : m_allColliders)
	{
		// 全ての押し戻し量を０にリセットする
		collider->ClearPushVector();
		// コライダーのオーナーが非アクティブor死んでいるなら次へ
		if (!collider->m_owner.IsActive() || collider->m_owner.IsDead())
		{
			continue;
		}

		collider->UpdateBoundingBox();
		UpdateColliderCell(collider);
		
		// コライダーがStaticなら次へ
		if (collider->GetState() == CollisionState::Static)
		{
			continue;
		}

		m_activeColliders.push_back(collider);
	}

	// =========== 衝突判定 ===========
	// アクティブポイントを中心にACTIVE_RANGEの範囲内にあるコライダーのみ当たり判定をする
	int centerCellX = GetCellX(activePoint.x);
	int centerCellZ = GetCellZ(activePoint.z);

	int startX = std::max(0, centerCellX - ACTIVE_RANGE);
	int endX   = std::min(GRID_WIDTH - 1, centerCellX + ACTIVE_RANGE);
	int startZ = std::max(0, centerCellZ - ACTIVE_RANGE);
	int endZ   = std::min(GRID_HEIGHT - 1, centerCellZ + ACTIVE_RANGE);

	for (int x = startX; x <= endX; ++x)
	{
		for (int z = startZ; z <= endZ; ++z)
		{
			auto& currentCell = m_grid[x][z];
			if (currentCell.empty())
			{
				continue;
			}

			for (size_t i = 0; i < currentCell.size(); ++i)
			{
				for (size_t j = i + 1; j < currentCell.size(); ++j)
				{
					CheckAndNotify(currentCell[i], currentCell[j]);
				}
			}

			for (int dir = 0; dir < 4; ++dir)
			{
				int nx = x + dx[dir];
				int nz = z + dz[dir];

				if (nx >= 0 && nx < GRID_WIDTH && nz >= 0 && nz < GRID_HEIGHT)
				{
					auto& nextCell = m_grid[nx][nz];
					for (auto* c1 : currentCell)
					{
						for (auto* c2 : nextCell)
						{
							CheckAndNotify(c1, c2);
						}
					}
				}
			}
		}
	}

	// =========== 押し返し判定 ===========
	// 当たり判定後登録しておいたコライダーを押し返す
	for (auto* collider : m_activeColliders)
	{
		if (!collider->m_owner.IsActive() || collider->m_owner.IsDead())
		{
			continue;
		}

		if (collider->GetState() == CollisionState::Static)
		{
			continue;
		}

		if (collider->GetMaxPushVector() != DirectX::SimpleMath::Vector3::Zero)
		{
			const auto& mat = collider->m_owner.GetWorldMatrix();
			DirectX::SimpleMath::Vector3 currentPos = mat.Translation();

			collider->m_owner.SetPos(currentPos + collider->GetMaxPushVector());
		}
	}

	// ============ トリガーの処理 ============
	// Enter / Stayを通知
	for (const auto& pair : m_currentTriggerPairs)
	{
		if (m_previousTriggerPairs.contains(pair))
		{
			// 前フレームから継続して衝突してる
			pair.first->GetOwner().OnTriggerStay(*pair.first, *pair.second);
			pair.second->GetOwner().OnTriggerStay(*pair.second, *pair.first);
		}
		else
		{
			// 今フレームから衝突した
			pair.first->GetOwner().OnTriggerEnter(*pair.first, *pair.second);
			pair.second->GetOwner().OnTriggerEnter(*pair.second, *pair.first);
		}
	}

	// Exitを通知
	if(!m_previousTriggerPairs.empty())
	{
		for (const auto& pair : m_previousTriggerPairs)
		{
			if (!m_currentTriggerPairs.contains(pair))
			{
				pair.first->GetOwner().OnTriggerExit(*pair.first, *pair.second);
				pair.second->GetOwner().OnTriggerExit(*pair.second, *pair.first);
			}
		}
	}

	// 今フレームの状態を次のフレームへ
	m_previousTriggerPairs.swap(m_currentTriggerPairs);
	m_currentTriggerPairs.clear();

	// 押し返し後アクティブコライダーをクリアする
	m_activeColliders.clear();
}

void Engine::Collision::CollisionManager::Term()
{
	m_allColliders.clear();
	for (int x = 0; x < GRID_WIDTH; ++x)
	{
		for (int z = 0; z < GRID_HEIGHT; ++z)
		{
			m_grid[x][z].clear();
		}
	}

	m_previousTriggerPairs.clear();
	m_currentTriggerPairs.clear();
}

Engine::Collision::RaycastHitResult Engine::Collision::CollisionManager::Raycast
(
	const DirectX::SimpleMath::Vector3& rayOrigin,
	const DirectX::SimpleMath::Vector3& rayDir,
	float maxDistance,
	CollisionLayer layer
)
{
	RaycastHitResult closestHit;
	closestHit.IsHit = false;
	closestHit.Distance = maxDistance;

	for (auto* collider : m_allColliders)
	{
		if (!collider->GetOwner().IsActive() || collider->GetOwner().IsDead())
		{
			continue;
		}

		// 探しているレイヤーとビットが１つもかぶらなければ次へ
		if ((collider->GetLayer() & layer) == 0)
		{
			continue;
		}

		if (collider->GetState() == CollisionState::Trigger)
		{
			continue;
		}

		RaycastHitResult currentHit = collider->Raycast(rayOrigin, rayDir);

		if (!currentHit.IsHit)
		{
			continue;
		}

		if (currentHit.Distance > maxDistance)
		{
			continue;
		}

		if (currentHit.Distance < closestHit.Distance)
		{
			closestHit = currentHit;

			closestHit.HitCollider = collider;
			closestHit.HitObject = &collider->GetOwner();
		}

	}
	return closestHit;
}

int Engine::Collision::CollisionManager::GetCellX(float x) const
{
	constexpr float HALF_WIDTH = (GRID_WIDTH * CELL_SIZE) * 0.5f;

	int cx = static_cast<int>(x + HALF_WIDTH) / CELL_SIZE;

	return std::max(0,std::min(cx,GRID_WIDTH - 1));
}

int Engine::Collision::CollisionManager::GetCellZ(float z) const
{
	constexpr float HALF_HEIGHT = (GRID_HEIGHT * CELL_SIZE) * 0.5f;

	int cz = static_cast<int>(z + HALF_HEIGHT) / CELL_SIZE;

	return std::max(0,std::min(cz,GRID_HEIGHT - 1));
}

void Engine::Collision::CollisionManager::CheckAndNotify(Collider* c1, Collider* c2)
{
	// どちらか片方でも無効なら早期リターン
	if (!c1->m_owner.IsActive() || c1->m_owner.IsDead() || !c2->m_owner.IsActive() || c2->m_owner.IsDead())
	{
		return;
	}

	// 両方ともStaticなら早期リターン
	if (c1->GetState() == CollisionState::Static && c2->GetState() == CollisionState::Static)
	{
		return;
	}

	// 両方共のオーナーが同じなら早期リターン
	if (&c1->GetOwner() == &c2->GetOwner())
	{
		return;
	}

	if (!c1->m_currentAABB.Intersects(c2->m_currentAABB))
	{
		return;
	}

	bool isHit = false;

	int type1 = static_cast<int>(c1->GetType());
	int type2 = static_cast<int>(c2->GetType());

	// 関数が登録されていれば呼び出す
	if (m_collisionMatrix[type1][type2] != nullptr)
	{
		isHit = m_collisionMatrix[type1][type2](c1, c2);
	}

	if (!isHit) return;

	// コライダーがトリガーか調べる
	const bool isTrigger = c1->GetState() == CollisionState::Trigger || c2->GetState() == CollisionState::Trigger;

	if (isTrigger)
	{
		CollisionPair pair = MakeCollisionPair(c1, c2);

		m_currentTriggerPairs.insert(pair);
	}
	else
	{
		c1->m_owner.OnCollision(*c1, *c2);
		c2->m_owner.OnCollision(*c2, *c1);
	}

}

void Engine::Collision::CollisionManager::InitCollisionMatrix()
{
	// 全てをnullptrで初期化
	for (int i = 0; i < (int)ColliderType::Count; ++i)
	{
		for (int j = 0; j < (int)ColliderType::Count; ++j)
		{
			m_collisionMatrix[i][j] = nullptr;
		}
	}

	// 衝突判定関数をセット
	using Type = ColliderType;
	using Algo = Collision::CollisionAlgorithm;

	// --- AABBシリーズ ---
	m_collisionMatrix[(int)Type::AABB][(int)Type::AABB]		= [](Collider* a, Collider* b) { return Algo::AABBvsAABB(static_cast<AABBCollider*>(a), static_cast<AABBCollider*>(b)); };
	m_collisionMatrix[(int)Type::AABB][(int)Type::Sphere]	= [](Collider* a, Collider* b) { return Algo::AABBvsSphere(static_cast<AABBCollider*>(a), static_cast<SphereCollider*>(b)); };
	m_collisionMatrix[(int)Type::AABB][(int)Type::OBB]		= [](Collider* a, Collider* b) { return Algo::AABBvsOBB(static_cast<AABBCollider*>(a), static_cast<OBBCollider*>(b)); };
	m_collisionMatrix[(int)Type::AABB][(int)Type::Capsule]	= [](Collider* a, Collider* b) { return Algo::AABBvsCapsule(static_cast<AABBCollider*>(a), static_cast<CapsuleCollider*>(b)); };
	m_collisionMatrix[(int)Type::AABB][(int)Type::Mesh]		= [](Collider* a, Collider* b) { return Algo::AABBvsMesh(static_cast<AABBCollider*>(a), static_cast<MeshCollider*>(b)); };

	// --- OBBシリーズ ---
	m_collisionMatrix[(int)Type::OBB][(int)Type::AABB]		= [](Collider* a, Collider* b) { return Algo::AABBvsOBB(static_cast<AABBCollider*>(b), static_cast<OBBCollider*>(a)); };
	m_collisionMatrix[(int)Type::OBB][(int)Type::Sphere]	= [](Collider* a, Collider* b) { return Algo::OBBvsSphere(static_cast<OBBCollider*>(a), static_cast<SphereCollider*>(b)); };
	m_collisionMatrix[(int)Type::OBB][(int)Type::OBB]		= [](Collider* a, Collider* b) { return Algo::OBBvsOBB(static_cast<OBBCollider*>(a), static_cast<OBBCollider*>(b)); };
	m_collisionMatrix[(int)Type::OBB][(int)Type::Capsule]	= [](Collider* a, Collider* b) { return Algo::OBBvsCapsule(static_cast<OBBCollider*>(a), static_cast<CapsuleCollider*>(b)); };
	m_collisionMatrix[(int)Type::OBB][(int)Type::Mesh]		= [](Collider* a, Collider* b) { return Algo::OBBvsMesh(static_cast<OBBCollider*>(a), static_cast<MeshCollider*>(b)); };

	// --- Sphereシリーズ ---
	m_collisionMatrix[(int)Type::Sphere][(int)Type::AABB]	 = [](Collider* a, Collider* b) { return Algo::AABBvsSphere(static_cast<AABBCollider*>(b), static_cast<SphereCollider*>(a)); };
	m_collisionMatrix[(int)Type::Sphere][(int)Type::Sphere]  = [](Collider* a, Collider* b) { return Algo::SpherevsSphere(static_cast<SphereCollider*>(a), static_cast<SphereCollider*>(b)); };
	m_collisionMatrix[(int)Type::Sphere][(int)Type::OBB]	 = [](Collider* a, Collider* b) { return Algo::OBBvsSphere(static_cast<OBBCollider*>(b), static_cast<SphereCollider*>(a)); };
	m_collisionMatrix[(int)Type::Sphere][(int)Type::Capsule] = [](Collider* a, Collider* b) { return Algo::SpherevsCapsule(static_cast<SphereCollider*>(a), static_cast<CapsuleCollider*>(b)); };
	m_collisionMatrix[(int)Type::Sphere][(int)Type::Mesh]	 = [](Collider* a, Collider* b) { return Algo::SpherevsMesh(static_cast<SphereCollider*>(a), static_cast<MeshCollider*>(b)); };

	// --- Capsuleシリーズ ---
	m_collisionMatrix[(int)Type::Capsule][(int)Type::AABB]	  = [](Collider* a, Collider* b) { return Algo::AABBvsCapsule(static_cast<AABBCollider*>(b), static_cast<CapsuleCollider*>(a)); };
	m_collisionMatrix[(int)Type::Capsule][(int)Type::Sphere]  = [](Collider* a, Collider* b) { return Algo::SpherevsCapsule(static_cast<SphereCollider*>(b), static_cast<CapsuleCollider*>(a)); };
	m_collisionMatrix[(int)Type::Capsule][(int)Type::OBB]	  = [](Collider* a, Collider* b) { return Algo::OBBvsCapsule(static_cast<OBBCollider*>(b), static_cast<CapsuleCollider*>(a)); };
	m_collisionMatrix[(int)Type::Capsule][(int)Type::Capsule] = [](Collider* a, Collider* b) { return Algo::CapsulevsCapsule(static_cast<CapsuleCollider*>(a), static_cast<CapsuleCollider*>(b)); };
	m_collisionMatrix[(int)Type::Capsule][(int)Type::Mesh]	  = [](Collider* a, Collider* b) { return Algo::CapsulevsMesh(static_cast<CapsuleCollider*>(a), static_cast<MeshCollider*>(b)); };

	// --- Meshシリーズ ---
	m_collisionMatrix[(int)Type::Mesh][(int)Type::AABB]		= [](Collider* a, Collider* b) { return Algo::AABBvsMesh(static_cast<AABBCollider*>(b), static_cast<MeshCollider*>(a)); };
	m_collisionMatrix[(int)Type::Mesh][(int)Type::Sphere]	= [](Collider* a, Collider* b) { return Algo::SpherevsMesh(static_cast<SphereCollider*>(b), static_cast<MeshCollider*>(a)); };
	m_collisionMatrix[(int)Type::Mesh][(int)Type::OBB]		= [](Collider* a, Collider* b) { return Algo::OBBvsMesh(static_cast<OBBCollider*>(b), static_cast<MeshCollider*>(a)); };
	m_collisionMatrix[(int)Type::Mesh][(int)Type::Capsule]	= [](Collider* a, Collider* b) { return Algo::CapsulevsMesh(static_cast<CapsuleCollider*>(b), static_cast<MeshCollider*>(a)); };
}

// メッシュコライダーのシリアライズ・デシリアライズ
void Engine::Collision::MeshCollider::Serialize(nlohmann::json& outJson) const
{
	Collider::Serialize(outJson);
	outJson["CollisionModelFilePath"] = m_collisionModelFilePath;
}

void Engine::Collision::MeshCollider::Deserialize(const nlohmann::json& jsonObj)
{
	Collider::Deserialize(jsonObj);
	if (jsonObj.contains("CollisionModelFilePath"))
	{
		m_collisionModelFilePath = jsonObj["CollisionModelFilePath"].get<std::string>();
		if (!m_collisionModelFilePath.empty())
		{
			auto spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel(m_collisionModelFilePath);
			if (spModel)
			{
				m_vertices = spModel->GetCollisionVertices();
				UpdateBoundingBox();
				BuildTriangleAABBs();
			}
		}
	}
}

// ========================================================
// 
//	各コライダーのDebug描画用関数
// 
// ========================================================

void Engine::Collision::AABBCollider::DebugDraw()
{
	// 描画フラグが立っていなければ早期リターン
	if (!m_isDebugDraw)return;

	auto& renderer = App::GetInstance().GetRenderer();

	// ワールドのAABBに変換
	DirectX::BoundingBox worldBox;
	m_localBox.Transform(worldBox, m_owner.GetWorldMatrix());

	// 8つの角を取得
	DirectX::SimpleMath::Vector3 corners[8];
	worldBox.GetCorners(corners);

	// 底面
	renderer.AddLine(corners[0], corners[1], m_debugColor); renderer.AddLine(corners[1], corners[2], m_debugColor);
	renderer.AddLine(corners[2], corners[3], m_debugColor); renderer.AddLine(corners[3], corners[0], m_debugColor);
	// 上面
	renderer.AddLine(corners[4], corners[5], m_debugColor); renderer.AddLine(corners[5], corners[6], m_debugColor);
	renderer.AddLine(corners[6], corners[7], m_debugColor); renderer.AddLine(corners[7], corners[4], m_debugColor);
	// 縦の柱
	renderer.AddLine(corners[0], corners[4], m_debugColor); renderer.AddLine(corners[1], corners[5], m_debugColor);
	renderer.AddLine(corners[2], corners[6], m_debugColor); renderer.AddLine(corners[3], corners[7], m_debugColor);
}

void Engine::Collision::OBBCollider::DebugDraw()
{
	// 描画フラグが立っていなければ早期リターン
	if (!m_isDebugDraw)return;

	auto& renderer = App::GetInstance().GetRenderer();

	DirectX::SimpleMath::Matrix world = m_owner.GetWorldMatrix();

	DirectX::BoundingOrientedBox worldOBB;
	m_localOBB.Transform(worldOBB, world);

	DirectX::SimpleMath::Vector3 corners[8];
	worldOBB.GetCorners(corners);

	// 底面
	renderer.AddLine(corners[0], corners[1], m_debugColor); renderer.AddLine(corners[1], corners[2], m_debugColor);
	renderer.AddLine(corners[2], corners[3], m_debugColor); renderer.AddLine(corners[3], corners[0], m_debugColor);
	// 上面
	renderer.AddLine(corners[4], corners[5], m_debugColor); renderer.AddLine(corners[5], corners[6], m_debugColor);
	renderer.AddLine(corners[6], corners[7], m_debugColor); renderer.AddLine(corners[7], corners[4], m_debugColor);
	// 縦の柱
	renderer.AddLine(corners[0], corners[4], m_debugColor); renderer.AddLine(corners[1], corners[5], m_debugColor);
	renderer.AddLine(corners[2], corners[6], m_debugColor); renderer.AddLine(corners[3], corners[7], m_debugColor);
}

void Engine::Collision::SphereCollider::DebugDraw()
{
	// 描画フラグが立っていなければ早期リターン
	if (!m_isDebugDraw)return;

	auto& renderer = App::GetInstance().GetRenderer();

	DirectX::BoundingSphere worldSphere;
	m_localSphere.Transform(worldSphere, m_owner.GetWorldMatrix());

	const int segments = 24;

	DirectX::SimpleMath::Matrix rot45P = DirectX::SimpleMath::Matrix::CreateRotationY(DirectX::XM_PIDIV4);  // +45度
	DirectX::SimpleMath::Matrix rot45M = DirectX::SimpleMath::Matrix::CreateRotationY(-DirectX::XM_PIDIV4); // -45度

	float radius = m_localSphere.Radius;
	DirectX::SimpleMath::Vector3 center = m_localSphere.Center;
	DirectX::SimpleMath::Matrix world	= m_owner.GetWorldMatrix();

	for (int i = 0; i < segments; ++i)
	{
		float theta1 = (float)i * DirectX::XM_2PI / segments;
		float theta2 = (float)(i + 1) * DirectX::XM_2PI / segments;

		float cos1 = cosf(theta1) * radius;
		float sin1 = sinf(theta1) * radius;
		float cos2 = cosf(theta2) * radius;
		float sin2 = sinf(theta2) * radius;

		// --- 横方向の輪っか ---
		DirectX::SimpleMath::Vector3 localH1 = center + DirectX::SimpleMath::Vector3(cos1, 0, sin1);
		DirectX::SimpleMath::Vector3 localH2 = center + DirectX::SimpleMath::Vector3(cos2, 0, sin2);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(localH1, world), DirectX::SimpleMath::Vector3::Transform(localH2, world), m_debugColor);

		// --- 縦方向の輪っか1 ---
		DirectX::SimpleMath::Vector3 localVXY1 = center + DirectX::SimpleMath::Vector3(cos1, sin1, 0);
		DirectX::SimpleMath::Vector3 localVXY2 = center + DirectX::SimpleMath::Vector3(cos2, sin2, 0);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(localVXY1, world), DirectX::SimpleMath::Vector3::Transform(localVXY2, world), m_debugColor);

		// --- 縦方向の輪っか2 ---
		DirectX::SimpleMath::Vector3 localVYZ1 = center + DirectX::SimpleMath::Vector3(0, sin1, cos1);
		DirectX::SimpleMath::Vector3 localVYZ2 = center + DirectX::SimpleMath::Vector3(0, sin2, cos2);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(localVYZ1, world), DirectX::SimpleMath::Vector3::Transform(localVYZ2, world), m_debugColor);

		// ==========================================
		// 基本の縦円(XY)を、Y軸周りに45度ずつ回転させたものを作る
		// ==========================================

		// 基本となる縦円のローカル頂点
		DirectX::SimpleMath::Vector3 baseV(cos1, sin1, 0);
		DirectX::SimpleMath::Vector3 baseV_next(cos2, sin2, 0);

		// --- 斜めの輪っか1 (+45度) ---
		DirectX::SimpleMath::Vector3 localD1_1 = center + DirectX::SimpleMath::Vector3::Transform(baseV, rot45P);
		DirectX::SimpleMath::Vector3 localD1_2 = center + DirectX::SimpleMath::Vector3::Transform(baseV_next, rot45P);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(localD1_1, world), DirectX::SimpleMath::Vector3::Transform(localD1_2, world), m_debugColor);

		// --- 斜めの輪っか2 (-45度) ---
		DirectX::SimpleMath::Vector3 localD2_1 = center + DirectX::SimpleMath::Vector3::Transform(baseV, rot45M);
		DirectX::SimpleMath::Vector3 localD2_2 = center + DirectX::SimpleMath::Vector3::Transform(baseV_next, rot45M);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(localD2_1, world), DirectX::SimpleMath::Vector3::Transform(localD2_2, world), m_debugColor);
	}
}

void Engine::Collision::CapsuleCollider::DebugDraw()
{
	// 描画フラグが立っていなければ早期リターン
	if (!m_isDebugDraw)return;

	auto& renderer = App::GetInstance().GetRenderer();

	DirectX::SimpleMath::Matrix world = m_owner.GetWorldMatrix();

	float cylinderHalfHeight = std::max(0.0f, m_height - (m_radius * 2.0f)) * 0.5f;

	DirectX::SimpleMath::Vector3 localTop = m_localCenter + DirectX::SimpleMath::Vector3(0, cylinderHalfHeight, 0);
	DirectX::SimpleMath::Vector3 localBottom = m_localCenter - DirectX::SimpleMath::Vector3(0, cylinderHalfHeight, 0);

	DirectX::SimpleMath::Vector3 worldTop = DirectX::SimpleMath::Vector3::Transform(localTop, world);
	DirectX::SimpleMath::Vector3 worldBottom = DirectX::SimpleMath::Vector3::Transform(localBottom, world);

	// 2. 上下の球体を繋ぐ「4本の柱（縦線）」を描画
	DirectX::SimpleMath::Vector3 offsets[4] = {
		{ m_radius, 0, 0 }, { -m_radius, 0, 0 },
		{ 0, 0, m_radius }, { 0, 0, -m_radius }
	};

	for (int i = 0; i < 4; ++i)
	{
		// ローカルで作った頂点をワールドに変換して線を結ぶ！
		DirectX::SimpleMath::Vector3 p1 = DirectX::SimpleMath::Vector3::Transform(localTop + offsets[i], world);
		DirectX::SimpleMath::Vector3 p2 = DirectX::SimpleMath::Vector3::Transform(localBottom + offsets[i], world);
		renderer.AddLine(p1, p2, m_debugColor);
	}

	// 3. 上下の「キャップ（半球の輪っか）」を描画
	const int segments = 16;
	for (int i = 0; i < segments; ++i)
	{
		float theta1 = (float)i * DirectX::XM_2PI / segments;
		float theta2 = (float)(i + 1) * DirectX::XM_2PI / segments;

		float phi1 = (float)i * DirectX::XM_PI / segments;
		float phi2 = (float)(i + 1) * DirectX::XM_PI / segments;

		// 上下の水平な円の輪っか
		DirectX::SimpleMath::Vector3 topRing1 = localTop + DirectX::SimpleMath::Vector3(cosf(theta1) * m_radius, 0, sinf(theta1) * m_radius);
		DirectX::SimpleMath::Vector3 topRing2 = localTop + DirectX::SimpleMath::Vector3(cosf(theta2) * m_radius, 0, sinf(theta2) * m_radius);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(topRing1, world), DirectX::SimpleMath::Vector3::Transform(topRing2, world), m_debugColor);

		DirectX::SimpleMath::Vector3 bottomRing1 = localBottom + DirectX::SimpleMath::Vector3(cosf(theta1) * m_radius, 0, sinf(theta1) * m_radius);
		DirectX::SimpleMath::Vector3 bottomRing2 = localBottom + DirectX::SimpleMath::Vector3(cosf(theta2) * m_radius, 0, sinf(theta2) * m_radius);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(bottomRing1, world), DirectX::SimpleMath::Vector3::Transform(bottomRing2, world), m_debugColor);

		// --- 上半球のドーム (Yがプラス方向の半円) ---
		// X-Y平面の半円
		DirectX::SimpleMath::Vector3 topDomeX1 = localTop + DirectX::SimpleMath::Vector3(cosf(phi1) * m_radius, sinf(phi1) * m_radius, 0);
		DirectX::SimpleMath::Vector3 topDomeX2 = localTop + DirectX::SimpleMath::Vector3(cosf(phi2) * m_radius, sinf(phi2) * m_radius, 0);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(topDomeX1, world), DirectX::SimpleMath::Vector3::Transform(topDomeX2, world), m_debugColor);
		// Z-Y平面の半円
		DirectX::SimpleMath::Vector3 topDomeZ1 = localTop + DirectX::SimpleMath::Vector3(0, sinf(phi1) * m_radius, cosf(phi1) * m_radius);
		DirectX::SimpleMath::Vector3 topDomeZ2 = localTop + DirectX::SimpleMath::Vector3(0, sinf(phi2) * m_radius, cosf(phi2) * m_radius);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(topDomeZ1, world), DirectX::SimpleMath::Vector3::Transform(topDomeZ2, world), m_debugColor);

		// --- 下半球のドーム (Yがマイナス方向の半円) ---
		// X-Y平面の半円
		DirectX::SimpleMath::Vector3 botDomeX1 = localBottom + DirectX::SimpleMath::Vector3(cosf(phi1) * m_radius, -sinf(phi1) * m_radius, 0);
		DirectX::SimpleMath::Vector3 botDomeX2 = localBottom + DirectX::SimpleMath::Vector3(cosf(phi2) * m_radius, -sinf(phi2) * m_radius, 0);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(botDomeX1, world), DirectX::SimpleMath::Vector3::Transform(botDomeX2, world), m_debugColor);
		// Z-Y平面の半円
		DirectX::SimpleMath::Vector3 botDomeZ1 = localBottom + DirectX::SimpleMath::Vector3(0, -sinf(phi1) * m_radius, cosf(phi1) * m_radius);
		DirectX::SimpleMath::Vector3 botDomeZ2 = localBottom + DirectX::SimpleMath::Vector3(0, -sinf(phi2) * m_radius, cosf(phi2) * m_radius);
		renderer.AddLine(DirectX::SimpleMath::Vector3::Transform(botDomeZ1, world), DirectX::SimpleMath::Vector3::Transform(botDomeZ2, world), m_debugColor);
	}
}

void Engine::Collision::MeshCollider::DebugDraw()
{
	// 描画フラグが立っていなければ早期リターン
	if (!m_isDebugDraw)return;

	auto& renderer = App::GetInstance().GetRenderer();

	DirectX::SimpleMath::Vector3 corners[8];
	m_currentAABB.GetCorners(corners);

	// 12本の線で外枠の箱を描画
	renderer.AddLine(corners[0], corners[1], m_debugColor); renderer.AddLine(corners[1], corners[2], m_debugColor);
	renderer.AddLine(corners[2], corners[3], m_debugColor); renderer.AddLine(corners[3], corners[0], m_debugColor);
	renderer.AddLine(corners[4], corners[5], m_debugColor); renderer.AddLine(corners[5], corners[6], m_debugColor);
	renderer.AddLine(corners[6], corners[7], m_debugColor); renderer.AddLine(corners[7], corners[4], m_debugColor);
	renderer.AddLine(corners[0], corners[4], m_debugColor); renderer.AddLine(corners[1], corners[5], m_debugColor);
	renderer.AddLine(corners[2], corners[6], m_debugColor); renderer.AddLine(corners[3], corners[7], m_debugColor);
}


// ========================================================
// 
//	各コライダーのImGui描画用関数
// 
// ========================================================

void Engine::Collision::Collider::DrawImGui()
{
	ImGui::Checkbox("Show Debug Wire", &m_isDebugDraw);


	// State
	int currentState = static_cast<int>(m_state);
	const char* states[] = { "Static","Dynamic","Trigger" };
	if (ImGui::Combo("State", &currentState, states, IM_ARRAYSIZE(states)))
	{
		m_state = static_cast<CollisionState>(currentState);
	}

	// Tag
	int currentTag = static_cast<int>(m_tag);

	const char* tags[] =
	{
		"None",
		"Backstab",
		"Goal",
		"Attack",
		"Pickup",
		"Vision"
	};
	if (ImGui::Combo("Tag", &currentTag, tags, IM_ARRAYSIZE(tags)))
	{
		m_tag = static_cast<ColliderTag>(currentTag);
	}

	// Layers
	ImGui::Text("Collision Layers:");
	bool isPlayer = (m_myLayer & Layer::Player) != 0;
	bool isGround = (m_myLayer & Layer::Ground) != 0;
	bool isEnemy  = (m_myLayer & Layer::Enemy)  != 0;

	if (ImGui::Checkbox("Player", &isPlayer)) {
		if (isPlayer) m_myLayer |= Layer::Player; else m_myLayer &= ~Layer::Player;
	}
	ImGui::SameLine();
	if (ImGui::Checkbox("Ground", &isGround)) {
		if (isGround) m_myLayer |= Layer::Ground; else m_myLayer &= ~Layer::Ground;
	}
	ImGui::SameLine();
	if (ImGui::Checkbox("Enemy", &isEnemy)) {
		if (isEnemy) m_myLayer |= Layer::Enemy; else m_myLayer &= ~Layer::Enemy;
	}

	// Push Mask
	ImGui::Separator();
	ImGui::Text("Can Be Pushed By:");

	bool pushByPlayer = (m_pushMask & Layer::Player) != 0;
	bool pushByGround = (m_pushMask & Layer::Ground) != 0;
	bool pushByEnemy  = (m_pushMask & Layer::Enemy)  != 0;

	if (ImGui::Checkbox("Player##Push", &pushByPlayer)) {
		if (pushByPlayer) m_pushMask |= Layer::Player; else m_pushMask &= ~Layer::Player;
	}
	ImGui::SameLine();
	if (ImGui::Checkbox("Ground##Push", &pushByGround)) {
		if (pushByGround) m_pushMask |= Layer::Ground; else m_pushMask &= ~Layer::Ground;
	}
	ImGui::SameLine();
	if (ImGui::Checkbox("Enemy##Push", &pushByEnemy)) {
		if (pushByEnemy) m_pushMask |= Layer::Enemy; else m_pushMask &= ~Layer::Enemy;
	}
}

void Engine::Collision::AABBCollider::DrawImGui()
{
	Collider::DrawImGui();
	ImGui::Separator();

	bool changed = false;
	if (ImGui::DragFloat3("Center", &m_localBox.Center.x, 0.05f)) { changed = true; }
	if (ImGui::DragFloat3("Extents", &m_localBox.Extents.x, 0.05f)) { changed = true; }

	if (changed) { UpdateBoundingBox(); }
}

void Engine::Collision::OBBCollider::DrawImGui()
{
	Collider::DrawImGui();
	ImGui::Separator();

	bool changed = false;
	if (ImGui::DragFloat3("Center", &m_localOBB.Center.x, 0.05f)) { changed = true; }
	if (ImGui::DragFloat3("Extents", &m_localOBB.Extents.x, 0.05f)) { changed = true; }

	

	if (changed) { UpdateBoundingBox(); }
}

void Engine::Collision::SphereCollider::DrawImGui()
{
	Collider::DrawImGui();
	ImGui::Separator();

	bool changed = false;
	if (ImGui::DragFloat3("Center", &m_localSphere.Center.x, 0.05f)) { changed = true; }
	if (ImGui::DragFloat("Radius", &m_localSphere.Radius, 0.05f, 0.01f, 100.0f)) { changed = true; }

	if (changed) { UpdateBoundingBox(); }
}

void Engine::Collision::CapsuleCollider::DrawImGui()
{
	Collider::DrawImGui();
	ImGui::Separator();

	bool changed = false;
	if (ImGui::DragFloat3("Center", &m_localCenter.x, 0.05f)) { changed = true; }
	if (ImGui::DragFloat("Radius", &m_radius, 0.05f, 0.01f, 50.0f)) { changed = true; }
	if (ImGui::DragFloat("Height", &m_height, 0.05f, 0.01f, 50.0f)) { changed = true; }

	if (changed) { UpdateBoundingBox(); }
}

void Engine::Collision::MeshCollider::DrawImGui()
{
	Collider::DrawImGui();

	ImGui::Text("=== Mesh Collider Settings ===");

	ImGui::Text("Current Path:");
	ImGui::TextWrapped(m_collisionModelFilePath.empty() ? "(None)" : m_collisionModelFilePath.c_str());

	if (ImGui::Button("Select Model File..."))
	{
		std::string targetPath = m_collisionModelFilePath;

		if (Window::OpenFileDialog(targetPath, "Open Model For Collider", Engine::Config::Filter::Model))
		{
			m_collisionModelFilePath = targetPath;

			auto spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel(m_collisionModelFilePath);
			if (spModel)
			{
				m_vertices = spModel->GetCollisionVertices();
				UpdateBoundingBox();
				BuildTriangleAABBs();
			}
		}
	}
}
