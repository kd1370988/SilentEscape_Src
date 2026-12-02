#include "NavigationNode.h"

REGISTER_GAMEOBJECT(NavigationNode)

void NavigationNode::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("NavigationNode"))
	{
		const auto& nodeJson = jsonObj["NavigationNode"];

		if (nodeJson.contains("Id"))
		{
			m_id = nodeJson["Id"].get<uint32_t>();
		}

		if (nodeJson.contains("Neighbors"))
		{
			for (const auto& guidJson : nodeJson["Neighbors"])
			{
				Engine::Util::Guid guid;
				std::string strGuid = guidJson.get<std::string>();
				guid.FromString(strGuid);
				m_neighborGuids.push_back(guid);
			}
		}
	}
}

void NavigationNode::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["NavigationNode"]["Id"] = m_id;

	outJson["NavigationNode"]["Neighbors"] = nlohmann::json::array();

	for (auto* neighbor : m_neighbors)
	{
		if (!neighbor) continue;

		outJson["NavigationNode"]["Neighbors"].push_back(neighbor->GetGuid().ToString());
	}
}

void NavigationNode::InitAfterLoad()
{
	GameObject::InitAfterLoad();

	m_neighbors.clear();

	for (const auto& guid : m_neighborGuids)
	{
		GameObject* obj = m_pOwnerScene->FindObjectByGuid(guid);

		if (!obj) continue;

		auto* node = dynamic_cast<NavigationNode*>(obj);

		if (node)
		{
			AddNeighbor(node);
		}
	}

	m_neighborGuids.clear();
}
