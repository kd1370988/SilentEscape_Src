#pragma once

namespace Engine::Collision
{
	using CollisionLayer = uint32_t;

	namespace Layer
	{
		const CollisionLayer None   = 0;
		const CollisionLayer Player = 1 << 0;
		const CollisionLayer Ground = 1 << 1;
		const CollisionLayer Enemy  = 1 << 2;
		const CollisionLayer Item	= 1 << 3;
	}

	struct RaycastHitResult
	{
		bool						 IsHit = false;
		float						 Distance = 0.0f;
		Collider*					 HitCollider = nullptr;
		GameObject*					 HitObject = nullptr;
		DirectX::SimpleMath::Vector3 HitPoint;
		DirectX::SimpleMath::Vector3 Normal;
	};

	enum class ColliderType
	{
		AABB,
		OBB,
		Sphere,
		Ray,
		Capsule,
		Mesh,
		Count
	};

	enum class CollisionState
	{
		Static,		// 動かない
		Dynamic,	// 動く
		Trigger		// 押し返さない（感知のみ）
	};

	enum class ColliderTag
	{
		None,
		Backstab,
		Goal,
		Attack,
		Pickup,
		Vision,
	};

	class Collider
	{
	public:

		Collider(GameObject& owner, ColliderType type,CollisionState state,CollisionLayer layer)
			:m_owner(owner), m_type(type),m_state(state),m_myLayer(layer) {}

		virtual ~Collider() = default;

		virtual void UpdateBoundingBox() = 0;

		virtual RaycastHitResult Raycast(const DirectX::SimpleMath::Vector3& rayOrigin, const DirectX::SimpleMath::Vector3& rayDir) = 0;

		// ゲッター
		GameObject&		GetOwner() const { return m_owner; }
		ColliderType	GetType()  const { return m_type; }
		CollisionState	GetState() const { return m_state; }
		CollisionLayer	GetLayer() const { return m_myLayer; }
		ColliderTag		GetTag()   const { return m_tag; }
		DirectX::SimpleMath::Vector3& GetMaxPushVector()
		{
			return m_maxPushVector;
		}
		const DirectX::BoundingBox& GetCurrentAABB() const
		{
			return m_currentAABB;
		}

		void ClearPushVector()
		{
			m_maxPushVector = { 0,0,0 };
		}

		// シリアライズ・デシリアライズ
		virtual void Serialize(nlohmann::json& outJson) const
		{
			outJson["Type"]  = static_cast<int>(m_type);
			outJson["State"] = static_cast<int>(m_state);
			outJson["Layer"] = m_myLayer;
			outJson["Tag"]	 = m_tag;
			outJson["PushMask"] = m_pushMask;
		}

		virtual void Deserialize(const nlohmann::json& jsonObj)
		{
			if (jsonObj.contains("State")) m_state   = static_cast<CollisionState>(jsonObj["State"]);
			if (jsonObj.contains("Layer")) m_myLayer = jsonObj["Layer"].get<CollisionLayer>();
			if (jsonObj.contains("Tag"))   m_tag	 = static_cast<ColliderTag>(jsonObj["Tag"]);
			if (jsonObj.contains("PushMask")) m_pushMask = jsonObj["PushMask"].get<CollisionLayer>();
		}

		void SetPushMask(CollisionLayer mask)
		{
			m_pushMask = mask;
		}
		CollisionLayer GetPushMask() const
		{
			return m_pushMask;
		}

		bool CanBePushedBy(CollisionLayer otherLayer) const
		{
			return (m_pushMask & otherLayer) != 0;
		}

		void SetDebugDraw(bool enable)
		{
			m_isDebugDraw = enable;
		}
		bool IsDebugDraw() const
		{
			return m_isDebugDraw;
		}
		void SetDebugColor(const DirectX::SimpleMath::Color color)
		{
			m_debugColor = color;
		}

		void SetColliderTag(ColliderTag tag)
		{
			m_tag = tag;
		}

		virtual void DebugDraw() = 0;

		virtual void DrawImGui();

	protected:

		GameObject&				m_owner;								// 登録するオブジェクト
		ColliderType			m_type		= ColliderType::AABB;		// コライダーのタイプ
		DirectX::BoundingBox	m_currentAABB;							// コライダー全体を覆うBox
		CollisionState			m_state		= CollisionState::Trigger;	// コライダーのオブジェクトの状態
		CollisionLayer			m_myLayer	= Layer::None;				// コライダーのレイヤー
		CollisionLayer			m_pushMask	= Layer::None;				// 押し返されるコライダーのマスク
		ColliderTag				m_tag		= ColliderTag::None;		// コライダーのタグ

		DirectX::SimpleMath::Vector3 m_maxPushVector = { 0,0,0 }; // 押し返すべクトルの量の最大値

		int m_lastCellX = -1;
		int m_lastCellZ = -1;

		// コライダーのラインを描画するか
		bool						m_isDebugDraw = false;
		DirectX::SimpleMath::Color	m_debugColor  = { 1,1,1,1 };

		friend class CollisionManager;
	};

	// AABBコライダー
	class AABBCollider : public Collider
	{
	public:

		AABBCollider(GameObject& owner,CollisionState state, CollisionLayer layer, const DirectX::SimpleMath::Vector3& center, const DirectX::SimpleMath::Vector3& extents)
			:Collider(owner,ColliderType::AABB,state,layer)
		{
			m_localBox.Center  = center;
			m_localBox.Extents = extents;
		}

		void UpdateBoundingBox() override
		{
			DirectX::SimpleMath::Matrix world = m_owner.GetWorldMatrix();

			m_localBox.Transform(m_currentAABB, world);
		}

		RaycastHitResult Raycast(const DirectX::SimpleMath::Vector3& rayOrigin, const DirectX::SimpleMath::Vector3& rayDir) override
		{
			RaycastHitResult result;
			result.IsHit = false;
			result.Distance = FLT_MAX;

			float distance = 0.0f;

			if (m_currentAABB.Intersects(rayOrigin, rayDir, distance))
			{
				result.IsHit = true;
				result.Distance = distance;
				result.HitCollider = this;
				result.HitObject = &m_owner;
				result.HitPoint = rayOrigin + rayDir * distance;

				DirectX::SimpleMath::Vector3 localHit =
					result.HitPoint - m_currentAABB.Center;

				const auto& extents = m_currentAABB.Extents;

				// 各面との距離を比較
				float dx = std::abs(std::abs(localHit.x) - extents.x);
				float dy = std::abs(std::abs(localHit.y) - extents.y);
				float dz = std::abs(std::abs(localHit.z) - extents.z);

				// 最も近い面の法線を設定
				if (dx <= dy && dx <= dz)
				{
					result.Normal.x = (localHit.x >= 0.0f) ? 1.0f : -1.0f;
				}
				else if (dy <= dz)
				{
					result.Normal.y = (localHit.y >= 0.0f) ? 1.0f : -1.0f;
				}
				else
				{
					result.Normal.z = (localHit.z >= 0.0f) ? 1.0f : -1.0f;
				}
			}

			return result;
		}

		const DirectX::BoundingBox& GetLocalBox() const { return m_localBox; }

		void Serialize(nlohmann::json& outJson) const override
		{
			Collider::Serialize(outJson);
			outJson["Center"]  = { m_localBox.Center.x, m_localBox.Center.y, m_localBox.Center.z };
			outJson["Extents"] = { m_localBox.Extents.x,m_localBox.Extents.y,m_localBox.Extents.z };
		}

		void Deserialize(const nlohmann::json& jsonObj) override
		{
			Collider::Deserialize(jsonObj);
			if (jsonObj.contains("Center")) m_localBox.Center  = { jsonObj["Center"][0],  jsonObj["Center"][1],  jsonObj["Center"][2] };
			if (jsonObj.contains("Extents"))m_localBox.Extents = { jsonObj["Extents"][0], jsonObj["Extents"][1], jsonObj["Extents"][2] };
		}

		void DebugDraw() override;

		void DrawImGui() override;

	private:

		DirectX::BoundingBox m_localBox;
	};

	// OBBコライダー
	class OBBCollider : public Collider
	{
	public:

		OBBCollider(GameObject& owner, CollisionState state, CollisionLayer layer, const DirectX::SimpleMath::Vector3& center, const DirectX::SimpleMath::Vector3& extents)
			:Collider(owner,ColliderType::OBB,state,layer)
		{
			m_localOBB.Center		= center;
			m_localOBB.Extents		= extents;
			m_localOBB.Orientation	= DirectX::SimpleMath::Quaternion::Identity;
		}

		void UpdateBoundingBox() override
		{
			DirectX::SimpleMath::Matrix world = m_owner.GetWorldMatrix();

			DirectX::BoundingOrientedBox worldOBB;
			m_localOBB.Transform(worldOBB, world);

			DirectX::SimpleMath::Vector3 corners[8];
			worldOBB.GetCorners(corners);

			DirectX::SimpleMath::Vector3 minCorner = corners[0];
			DirectX::SimpleMath::Vector3 maxCorner = corners[0];

			for (int i = 1; i < 8; ++i)
			{
				minCorner = DirectX::SimpleMath::Vector3::Min(minCorner, corners[i]);
				maxCorner = DirectX::SimpleMath::Vector3::Max(maxCorner, corners[i]);
			}

			m_currentAABB.Center  = (minCorner + maxCorner) * 0.5f;
			m_currentAABB.Extents = (maxCorner - minCorner) * 0.5f;
		}

		RaycastHitResult Raycast(const DirectX::SimpleMath::Vector3& rayOrigin, const DirectX::SimpleMath::Vector3& rayDir) override
		{
			RaycastHitResult result;
			result.IsHit	= false;
			result.Distance	= FLT_MAX;

			DirectX::BoundingOrientedBox worldOBB;
			m_localOBB.Transform(worldOBB, m_owner.GetWorldMatrix());

			float distance = 0.0f;
			
			if (worldOBB.Intersects(rayOrigin, rayDir, distance))
			{
				result.IsHit		= true;
				result.Distance		= distance;
				result.HitCollider	= this;
				result.HitObject	= &m_owner;
				result.HitPoint		= rayOrigin + rayDir * distance;

				DirectX::SimpleMath::Quaternion invOrientation = worldOBB.Orientation;
				invOrientation.Inverse(invOrientation);

				DirectX::SimpleMath::Vector3 localHit = result.HitPoint - worldOBB.Center;

				localHit = DirectX::SimpleMath::Vector3::Transform(localHit, invOrientation);

				float dx = std::abs(std::abs(localHit.x) - worldOBB.Extents.x);
				float dy = std::abs(std::abs(localHit.y) - worldOBB.Extents.y);
				float dz = std::abs(std::abs(localHit.z) - worldOBB.Extents.z);

				DirectX::SimpleMath::Vector3 localNormal = {};

				if (dx <= dy && dx <= dz)
				{
					localNormal.x = (localHit.x >= 0.0f) ? 1.0f : -1.0f;
				}
				else if (dy <= dz)
				{
					localNormal.y = (localHit.y >= 0.0f) ? 1.0f : -1.0f;
				}
				else
				{
					localNormal.z = (localHit.z >= 0.0f) ? 1.0f : -1.0f;
				}

				result.Normal = DirectX::SimpleMath::Vector3::Transform(
					localNormal,
					worldOBB.Orientation
				);
				result.Normal.Normalize();
			}

			return result;
		}

		const DirectX::BoundingOrientedBox& GetLocalOBB() const { return m_localOBB; }
		
		void Serialize(nlohmann::json& outJson) const override
		{
			Collider::Serialize(outJson);
			outJson["Center"]		= { m_localOBB.Center.x,m_localOBB.Center.y,m_localOBB.Center.z };
			outJson["Extents"]		= { m_localOBB.Extents.x,m_localOBB.Extents.y,m_localOBB.Extents.z };
			outJson["Orientation"]	= { m_localOBB.Orientation.x,m_localOBB.Orientation.y,m_localOBB.Orientation.z ,m_localOBB.Orientation.w};

		}

		void Deserialize(const nlohmann::json& jsonObj) override
		{
			Collider::Deserialize(jsonObj);
			if (jsonObj.contains("Center"))m_localOBB.Center			= { jsonObj["Center"][0],jsonObj["Center"][1], jsonObj["Center"][2] };
			if (jsonObj.contains("Extents"))m_localOBB.Extents			= { jsonObj["Extents"][0], jsonObj["Extents"][1], jsonObj["Extents"][2] };
			if (jsonObj.contains("Orientation"))m_localOBB.Orientation	= { jsonObj["Orientation"][0], jsonObj["Orientation"][1], jsonObj["Orientation"][2], jsonObj["Orientation"][3] };
		}

		void DebugDraw() override;

		void DrawImGui() override;

	private:

		DirectX::BoundingOrientedBox m_localOBB;

	};

	// 球コライダー
	class SphereCollider : public Collider
	{
	public:

		SphereCollider(GameObject& owner, CollisionState state, CollisionLayer layer, float r, const DirectX::SimpleMath::Vector3& center = { 0,0,0 })
			:Collider(owner, ColliderType::Sphere,state,layer)
		{
			m_localSphere.Radius = r;
			m_localSphere.Center = center;
		}

		// コライダー全体を覆うBoxの更新
		void UpdateBoundingBox() override
		{
			DirectX::SimpleMath::Matrix world = m_owner.GetWorldMatrix();

			DirectX::BoundingSphere worldSphere;
			m_localSphere.Transform(worldSphere, world);

			DirectX::BoundingBox::CreateFromSphere(m_currentAABB, worldSphere);
		}

		RaycastHitResult Raycast(const DirectX::SimpleMath::Vector3& rayOrigin, const DirectX::SimpleMath::Vector3& rayDir) override
		{
			RaycastHitResult result;
			result.IsHit	= false;
			result.Distance	= FLT_MAX;

			DirectX::BoundingSphere worldSphere;
			m_localSphere.Transform(worldSphere, m_owner.GetWorldMatrix());

			float distance = 0.0f;

			if (worldSphere.Intersects(rayOrigin, rayDir, distance))
			{
				result.IsHit		= true;
				result.Distance		= distance;
				result.HitCollider	= this;
				result.HitObject	= &m_owner;
				result.HitPoint		= rayOrigin + rayDir * distance;

				result.Normal = result.HitPoint - worldSphere.Center;
				result.Normal.Normalize();
			}

			return result;
		}

		const DirectX::BoundingSphere& GetLocalSphere() const { return m_localSphere; }


		void Serialize(nlohmann::json& outJson) const override
		{
			Collider::Serialize(outJson);
			outJson["Center"] = { m_localSphere.Center.x,m_localSphere.Center.y,m_localSphere.Center.z };
			outJson["Radius"] = m_localSphere.Radius;
		}

		void Deserialize(const nlohmann::json& jsonObj) override
		{
			Collider::Deserialize(jsonObj);
			if (jsonObj.contains("Center"))m_localSphere.Center = { jsonObj["Center"][0],jsonObj["Center"][1], jsonObj["Center"][2] };
			if (jsonObj.contains("Radius"))m_localSphere.Radius = jsonObj["Radius"];
		}

		void DebugDraw() override;

		void DrawImGui() override;

	private:

		DirectX::BoundingSphere m_localSphere;
	};

	// カプセルコライダー
	class CapsuleCollider : public Collider
	{
	public:

		CapsuleCollider(GameObject& owner, CollisionState state, CollisionLayer layer, float radius, float height, const DirectX::SimpleMath::Vector3& center = { 0,0,0 })
			:Collider(owner,ColliderType::Capsule,state,layer),m_radius(radius),m_height(height),m_localCenter(center){}

		void UpdateBoundingBox() override
		{
			DirectX::SimpleMath::Matrix world = m_owner.GetWorldMatrix();

			float cylinderHalfHeight = std::max(0.0f, m_height - (m_radius * 2.0f)) * .05f;

			DirectX::SimpleMath::Vector3 localTop	 = m_localCenter + DirectX::SimpleMath::Vector3(0, cylinderHalfHeight, 0);
			DirectX::SimpleMath::Vector3 localBottom = m_localCenter - DirectX::SimpleMath::Vector3(0, cylinderHalfHeight, 0);

			DirectX::SimpleMath::Vector3 worldTop	 = DirectX::SimpleMath::Vector3::Transform(localTop, world);
			DirectX::SimpleMath::Vector3 worldBottom = DirectX::SimpleMath::Vector3::Transform(localBottom, world);

			m_currentAABB.Center	= (worldTop + worldBottom) * 0.5f;
			m_currentAABB.Extents.x = (std::abs(worldTop.x - worldBottom.x) * 0.5f) + m_radius;
			m_currentAABB.Extents.y = (std::abs(worldTop.y - worldBottom.y) * 0.5f) + m_radius;
			m_currentAABB.Extents.z = (std::abs(worldTop.z - worldBottom.z) * 0.5f) + m_radius;
		}

		RaycastHitResult Raycast(const DirectX::SimpleMath::Vector3& rayOrigin, const DirectX::SimpleMath::Vector3& rayDir) override
		{
			RaycastHitResult result;
			result.IsHit	= false;
			result.Distance = FLT_MAX;
			
			float distance = 0.0f;

			if (m_currentAABB.Intersects(rayOrigin, rayDir, distance))
			{
				result.IsHit		= true;
				result.Distance		= distance;
				result.HitCollider	= this;
				result.HitObject	= &m_owner;
				result.HitPoint		= rayOrigin + rayDir * distance;
			}
			return result;
		}

		void Serialize(nlohmann::json& outJson) const override
		{
			Collider::Serialize(outJson);
			outJson["Center"] = { m_localCenter.x,m_localCenter.y,m_localCenter.z };
			outJson["Radius"] = m_radius;
			outJson["Height"] = m_height;
		}

		void Deserialize(const nlohmann::json& jsonObj) override
		{
			Collider::Deserialize(jsonObj);
			if (jsonObj.contains("Center"))m_localCenter = { jsonObj["Center"][0],jsonObj["Center"][1], jsonObj["Center"][2] };
			if (jsonObj.contains("Radius"))m_radius		 = jsonObj["Radius"];
			if (jsonObj.contains("Height"))m_height		 = jsonObj["Height"];

		}

		void DebugDraw() override;

		void DrawImGui() override;

		float GetScaledRadius() const
		{
			DirectX::SimpleMath::Matrix world = m_owner.GetWorldMatrix();

			DirectX::SimpleMath::Vector3 scaleX = { world._11,world._12,world._13 };
			float scale = scaleX.Length();
			return m_radius * scale; 
		}

		DirectX::SimpleMath::Vector3 GetWorldTop() const
		{
			DirectX::SimpleMath::Matrix		world				= m_owner.GetWorldMatrix();
			float							cylinderHalfHeight	= std::max(0.0f, m_height - (m_radius * 2.0f)) * .05f;
			DirectX::SimpleMath::Vector3	localTop			= m_localCenter + DirectX::SimpleMath::Vector3(0, cylinderHalfHeight, 0);
			return DirectX::SimpleMath::Vector3::Transform(localTop, world);
		}

		DirectX::SimpleMath::Vector3 GetWorldBottom() const
		{
			DirectX::SimpleMath::Matrix		world				= m_owner.GetWorldMatrix();
			float							cylinderHalfHeight	= std::max(0.0f, m_height - (m_radius * 2.0f)) * .05f;
			DirectX::SimpleMath::Vector3	localBottom			= m_localCenter - DirectX::SimpleMath::Vector3(0, cylinderHalfHeight, 0);
			return DirectX::SimpleMath::Vector3::Transform(localBottom, world);
		}

	private:
		
		DirectX::SimpleMath::Vector3 m_localCenter;
		float						 m_radius;
		float						 m_height;

	};

	// メッシュコライダー
	class MeshCollider : public Collider
	{
	public:

		struct TriangleInstance
		{
			size_t				 vertexStartIndex = 0;
			DirectX::BoundingBox localAABB;
		};

		MeshCollider(GameObject& owner, CollisionState state, CollisionLayer layer, const std::vector<DirectX::SimpleMath::Vector3>& vertices)
			:Collider(owner, ColliderType::Mesh, state,layer), m_vertices(vertices) 
		{
			UpdateBoundingBox();
			BuildTriangleAABBs();
		}

		void UpdateBoundingBox() override
		{
			DirectX::BoundingBox::CreateFromPoints(
				m_localAABB,
				m_vertices.size(),
				m_vertices.data(),
				sizeof(DirectX::SimpleMath::Vector3));

			m_localAABB.Transform(m_currentAABB, m_owner.GetWorldMatrix());
		}

		void BuildTriangleAABBs()
		{
			m_triangles.clear();
			for (size_t i = 0; i < m_vertices.size(); i += 3)
			{
				TriangleInstance tri;
				tri.vertexStartIndex = i;

				DirectX::BoundingBox::CreateFromPoints(
					tri.localAABB,
					3,
					&m_vertices[i],
					sizeof(DirectX::SimpleMath::Vector3));

				tri.localAABB.Extents.x += 0.01f;
				tri.localAABB.Extents.y += 0.01f;
				tri.localAABB.Extents.z += 0.01f;

				m_triangles.push_back(tri);
			}
		}

		RaycastHitResult Raycast(const DirectX::SimpleMath::Vector3& rayOrigin, const DirectX::SimpleMath::Vector3& rayDir) override
		{
			RaycastHitResult result;
			result.IsHit	= false;
			result.Distance = FLT_MAX;

			// レイをオブジェクトのローカル空間に変換
			DirectX::SimpleMath::Matrix worldMat = m_owner.GetWorldMatrix();

			// ワールドの逆行列を作る
			DirectX::SimpleMath::Matrix invWorldMat = worldMat.Invert();

			// レイをローカル空間に変換
			DirectX::SimpleMath::Vector3 localRayOrigin = DirectX::SimpleMath::Vector3::Transform(rayOrigin, invWorldMat);
			DirectX::SimpleMath::Vector3 localRayDir	= DirectX::SimpleMath::Vector3::TransformNormal(rayDir, invWorldMat);
			localRayDir.Normalize();

			float boxDist = 0.0f;
			if (!m_currentAABB.Intersects(rayOrigin, rayDir, boxDist))
			{
				return result;
			}

			for (const auto& tri : m_triangles)
			{
				float triBoxDist = 0.0f;
				if (!tri.localAABB.Intersects(localRayOrigin, localRayDir, triBoxDist))
				{
					continue;
				}

				const DirectX::SimpleMath::Vector3& v0 = m_vertices[tri.vertexStartIndex];
				const DirectX::SimpleMath::Vector3& v1 = m_vertices[tri.vertexStartIndex + 1];
				const DirectX::SimpleMath::Vector3& v2 = m_vertices[tri.vertexStartIndex + 2];

				float dist = 0.0f;

				if (DirectX::TriangleTests::Intersects(localRayOrigin, localRayDir, v0, v1, v2, dist))
				{
					if (dist < result.Distance)
					{
						result.Distance = dist;
						result.IsHit	= true;

						DirectX::SimpleMath::Vector3 localHitPoint = localRayOrigin + (localRayDir * dist);

						result.HitPoint		= DirectX::SimpleMath::Vector3::Transform(localHitPoint, worldMat);

						DirectX::SimpleMath::Vector3 edge1 = v1 - v0;
						DirectX::SimpleMath::Vector3 edge2 = v2 - v0;

						DirectX::SimpleMath::Vector3 localNormal =
							edge1.Cross(edge2);

						localNormal.Normalize();

						DirectX::SimpleMath::Matrix normalMat =
							invWorldMat.Transpose();

						result.Normal =
							DirectX::SimpleMath::Vector3::TransformNormal(
								localNormal, normalMat)
;
						result.Normal.Normalize();

						result.HitCollider	= this;
						result.HitObject	= &m_owner;
					}
				}
			}

			if (result.IsHit)
			{
				result.Distance = DirectX::SimpleMath::Vector3::Distance(rayOrigin, result.HitPoint);
			}

			return result;
		}

		void Serialize(nlohmann::json& outJson) const override;

		void Deserialize(const nlohmann::json& jsonObj) override;

		void DebugDraw() override;

		void DrawImGui() override;

		std::vector<DirectX::SimpleMath::Vector3>& GetVertices()
		{
			return m_vertices;
		}

		const std::vector<TriangleInstance>& GetTriangles() const
		{
			return m_triangles;
		}

	private:

		DirectX::BoundingBox						m_localAABB;
		std::vector<DirectX::SimpleMath::Vector3>	m_vertices;
		std::vector<TriangleInstance>				m_triangles;
		std::string									m_collisionModelFilePath = "Assets/Models/";
	};

	class CollisionManager
	{
	public:

		CollisionManager()
		{
			InitCollisionMatrix();
		}
		~CollisionManager() = default;

		void Add(Collider* collider);
		void Remove(Collider* collider);
		void UpdateColliderCell(Collider* collider);
		void Update(const DirectX::SimpleMath::Vector3& activePoint = {0,0,0});
		void Term();

		// レイキャスト関数
		RaycastHitResult Raycast(
			const DirectX::SimpleMath::Vector3& rayOrigin,
			const DirectX::SimpleMath::Vector3& rayDir,
			float maxDistance = FLT_MAX,
			CollisionLayer layer = Layer::None);

	private:

		struct CollisionPair
		{
			Collider* first;
			Collider* second;

			bool operator==(const CollisionPair& other) const
			{
				return first == other.first && second == other.second;
			}
		};

		struct CollisionPairHash
		{
			size_t operator()(const CollisionPair& pair) const
			{
				size_t h1 = std::hash<Collider*>{}(pair.first);
				size_t h2 = std::hash<Collider*>{}(pair.second);

				return h1 ^ (h2 << 1);
			}
		};

		// ワールド座標からセルのX・Z座標を取得
		int GetCellX(float x) const;
		int GetCellZ(float z) const;

		// コライダー同士の衝突をチェックして、衝突していたら通知する
		void CheckAndNotify(Collider* c1, Collider* c2);

		// 衝突判定関数の初期化
		void InitCollisionMatrix();

		CollisionPair MakeCollisionPair(Collider* c1, Collider* c2)
		{
			if (c1 < c2) return { c1,c2 };

			return { c2,c1 };
		}

		using CollisionFunc = std::function<bool(Collider*, Collider*)>;

		CollisionFunc m_collisionMatrix[static_cast<int>(ColliderType::Count)][static_cast<int>(ColliderType::Count)];

		static const int CELL_SIZE	 = 16;	// セルのサイズ
		static const int GRID_WIDTH  = 30;	// グリッドの幅
		static const int GRID_HEIGHT = 20;	// グリッドの高さ

		std::vector<Collider*> m_grid[GRID_WIDTH][GRID_HEIGHT];
		std::vector<Collider*> m_allColliders;

		// アクティブにする範囲とコライダー
		static const int		ACTIVE_RANGE = 2;
		std::vector<Collider*>  m_activeColliders;

		// 衝突してるTriggerのペア
		std::unordered_set<CollisionPair, CollisionPairHash> m_previousTriggerPairs;	// 前フレーム
		std::unordered_set<CollisionPair, CollisionPairHash> m_currentTriggerPairs;		// 今フレーム

	private:
		CollisionManager			 (const CollisionManager&) = delete;	// アクセス禁止
		CollisionManager& operator = (const CollisionManager&) = delete;	// アクセス禁止
	};
}