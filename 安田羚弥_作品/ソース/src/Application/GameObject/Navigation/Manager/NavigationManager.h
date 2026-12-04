#pragma once

class NavigationNode;

// ==========================
// NavigationManager class
// ==========================
class NavigationManager : public GameObject
{
public:

	GENERATE_CLASS_TYPE(NavigationManager)

	NavigationManager();
	~NavigationManager();

	ObjectType GetObjectType() const override
	{
		return ObjectType::NavigationManager; 
	}

	// Node Management
	NavigationNode* AddNode();
	void RemoveNode(NavigationNode* node);

	NavigationNode* GetNode(int index);
	const std::vector<NavigationNode*>& GetNodes() const;

	// Connection
	void ConnectNodes(NavigationNode* a, NavigationNode* b);
	void DisconnectNodes(NavigationNode* a, NavigationNode* b);

	// Path Finding
	std::vector<NavigationNode*> FindPathAster(NavigationNode* start, NavigationNode* goal);

	NavigationNode* FindNearestNode(const DirectX::SimpleMath::Vector3& position);

	// Debug/Editor
	void DrawImGui() override;
	void Submit() override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;
	void InitAfterLoad() override;

private:

	bool IsPathClear(const DirectX::SimpleMath::Vector3& start, const DirectX::SimpleMath::Vector3& end);

	struct AsterNode
	{
		NavigationNode* node = nullptr;

		float gConst = FLT_MAX;
		float hConst = 0.0f;

		NavigationNode* parent = nullptr;
	};

	std::vector<NavigationNode*> m_nodes;
	uint32_t					 m_nextNodeId = 0;

	NavigationNode* m_selectedNode = nullptr;
	NavigationNode* m_connectTarget = nullptr;
	bool			m_isShowDebug = false;

	std::vector<Engine::Util::Guid> m_neighborGuids;
};