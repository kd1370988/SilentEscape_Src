#pragma once

// ==========================
// PatrolRoute Class
// ==========================
class PatrolRoute : public GameObject
{
public:

	enum class PatrolRouteType
	{
		Loop,
		PingPong
	};

	GENERATE_CLASS_TYPE(PatrolRoute);

	PatrolRoute() = default;
	~PatrolRoute();

	void Init() override;
	void Submit() override;
	void DrawImGui() override;

	ObjectType GetObjectType() const override { return ObjectType::PatrolRoute; }

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

	const std::vector<DirectX::SimpleMath::Vector3>& GetPatrolPoints() const
	{
		return m_patrolPoints;
	}

	PatrolRouteType GetPatrolRouteType() const
	{
		return m_patrolRouteType;
	}

	const DirectX::SimpleMath::Vector3& GetNextPatrolPoint(size_t& currentIndex, bool& isReverse) const;

private:

	void AddPatrolPoint(const DirectX::SimpleMath::Vector3& point);
	void RemovePatrolPoint(size_t index);
	size_t GetNextPatrolPointIndex(size_t currentIndex, bool& isReverse)const;

	std::vector<DirectX::SimpleMath::Vector3> m_patrolPoints;

	PatrolRouteType m_patrolRouteType = PatrolRouteType::Loop;

	bool						m_isDebugDrawEnabled = true;
	DirectX::SimpleMath::Color	m_routeColor		 = DirectX::SimpleMath::Color(0.0f, 1.0f, 0.0f, 1.0f);
};