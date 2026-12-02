#pragma once

// ==========================
// NavigationNode
// ==========================
class NavigationNode : public GameObject
{
public:

	GENERATE_CLASS_TYPE(NavigationNode)

	NavigationNode() {};
	~NavigationNode() {};

	uint32_t GetId() const
	{
		return m_id;
	}

	void SetId(uint32_t id)
	{
		m_id = id;
	}

	const std::vector<NavigationNode*>& GetNeighbors() const
	{
		return m_neighbors;
	}

	void AddNeighbor(NavigationNode* node)
	{
		if (!node || node == this) return;

		if (std::find(m_neighbors.begin(), m_neighbors.end(), node) != m_neighbors.end()) return;

		m_neighbors.push_back(node);
	}

	void RemoveNeighbor(NavigationNode* node)
	{
		m_neighbors.erase(std::remove(m_neighbors.begin(), m_neighbors.end(), node), m_neighbors.end());
	}

	void ClearNeighbors()
	{
		m_neighbors.clear();
	}

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;
	void InitAfterLoad() override;

	GameObject::ObjectType GetObjectType() const override
	{
		return GameObject::ObjectType::NavigationNode;
	}

private:

	uint32_t m_id = 0;

	std::vector<NavigationNode*> m_neighbors;

	std::vector<Engine::Util::Guid> m_neighborGuids;
};