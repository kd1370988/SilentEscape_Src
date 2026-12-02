#include "NavigationManager.h"
#include "../Node/NavigationNode.h"

REGISTER_GAMEOBJECT(NavigationManager)

NavigationManager::NavigationManager()
{}

NavigationManager::~NavigationManager()
{}

NavigationNode* NavigationManager::AddNode()
{
	auto node = std::make_unique<NavigationNode>();

	// IDをセット
	node->SetId(m_nextNodeId);

	// 名前を設定
	char label[64];
	sprintf_s(label, "Node %u", node->GetId());
	node->SetName(label);

	NavigationNode* pNode = node.get();

	// マネージャーの子とする
	AddChild(pNode);

	if (m_selectedNode)
	{
		ConnectNodes(m_selectedNode, pNode);

		// 自身の位置をコピー
		node->SetPos(m_selectedNode->GetPos());
	}

	m_nodes.push_back(pNode);
	m_pOwnerScene->AddObject(std::move(node));

	++m_nextNodeId;

	return pNode;
}

void NavigationManager::RemoveNode(NavigationNode * node)
{
	if (!node) return;

	// 全Nodeから接続を削除
	for (auto& other : m_nodes)
	{
		if (other == node) continue;

		other->RemoveNeighbor(node);
	}

	// 自身の接続を削除
	node->ClearNeighbors();

	// 所有してるNodeを削除
	auto it = std::find_if(m_nodes.begin(), m_nodes.end(), [node](NavigationNode* other)
		{
			return other == node;
		});

	if (it != m_nodes.end())
	{
		m_nodes.erase(it);
	}

	node->SetParent(nullptr);

	node->Destroy();
}

void NavigationManager::DrawImGui()
{
	ImGui::Checkbox("IsDebug", &m_isShowDebug);

	if (ImGui::Button("Add Node"))
	{
		AddNode();
	}

	ImGui::SameLine();

	if (ImGui::Button("Remove Node"))
	{
		if (m_selectedNode)
		{
			RemoveNode(m_selectedNode);
			m_selectedNode = nullptr;
		}
	}

	ImGui::Separator();

	for (auto& node : m_nodes)
	{
		if (!node) continue;

		char label[64];
		sprintf_s(label, "Node %u", node->GetId());

		bool selected = (m_selectedNode == node);

		if (ImGui::Selectable(label, selected))
		{
			m_selectedNode = node;
		}
	}

	ImGui::Separator();
	ImGui::Text("Connection");

	if (!m_selectedNode)
	{
		ImGui::TextDisabled("Select a node first.");
		return;
	}

	ImGui::Text("Selected : Node %u", m_selectedNode->GetId());

	// 接続先を選択
	std::string targetLabel = "Select Target";

	if (m_connectTarget)
	{
		targetLabel = "Node" + std::to_string(m_connectTarget->GetId());
	}

	if (ImGui::BeginCombo("Target", targetLabel.c_str()))
	{
		for (auto& node : m_nodes)
		{
			if (!node) continue;

			if (node == m_selectedNode) continue;

			bool isSelected = (m_connectTarget == node);

			char label[64];
			sprintf_s(label, "Node %u", node->GetId());

			if (ImGui::Selectable(label, isSelected))
			{
				m_connectTarget = node;
			}

			if (isSelected)
			{
				ImGui::SetItemDefaultFocus();
			}
		}

		ImGui::EndCombo();
	}

	if (m_connectTarget)
	{
		if (ImGui::Button("Connect"))
		{
			ConnectNodes(m_selectedNode, m_connectTarget);

			m_connectTarget = nullptr;
		}
	}

	ImGui::Separator();

	ImGui::Text("Neighbors of Node %u", m_selectedNode->GetId());

	std::vector<NavigationNode*> neighbors(m_selectedNode->GetNeighbors().begin(), m_selectedNode->GetNeighbors().end());

	for (auto* neighbor : neighbors)
	{
		if (!neighbor) continue;

		ImGui::PushID(neighbor->GetId());

		ImGui::BulletText("Node %u", neighbor->GetId());

		ImGui::SameLine();

		if (ImGui::SmallButton("Disconnect"))
		{
			DisconnectNodes(m_selectedNode, neighbor);

			if (m_connectTarget == neighbor)
			{
				m_connectTarget = nullptr;
			}
		}

		ImGui::PopID();
	}
}

void NavigationManager::Submit()
{
	if (!m_isShowDebug)return;

	for (const auto& node : m_nodes)
	{
		if (!node) continue;

		const auto& pos = node->GetPos();

		auto& renderer = App::GetInstance().GetRenderer();

		// ノード表示
		renderer.AddLine(pos + DirectX::SimpleMath::Vector3(-0.2f, 0.0f, 0.0f), pos + DirectX::SimpleMath::Vector3(0.2f, 0.0f, 0.0f), DirectX::SimpleMath::Color(1, 0, 0, 1));
		renderer.AddLine(pos + DirectX::SimpleMath::Vector3(0.0f, -0.2f, 0.0f), pos + DirectX::SimpleMath::Vector3(0.0f, 0.2f, 0.0f), DirectX::SimpleMath::Color(1, 0, 0, 1));

		// 接続線
		for (auto* neighbor : node->GetNeighbors())
		{
			if (!neighbor) continue;

			if (node->GetId() >= neighbor->GetId()) continue;

			renderer.AddLine(pos, neighbor->GetPos(), DirectX::SimpleMath::Color(0, 0, 1, 1));
		}
	}
}

void NavigationManager::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("NextNodeId")) m_nextNodeId = jsonObj["NextNodeId"].get<uint32_t>();

	for (const auto& guidJson : jsonObj["Node"])
	{
		Engine::Util::Guid guid;
		std::string strGuid = guidJson.get<std::string>();
		guid.FromString(strGuid);
		m_neighborGuids.push_back(guid);
	}
}

void NavigationManager::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["NextNodeId"] = m_nextNodeId;

	outJson["Node"] = nlohmann::json::array();

	for (auto* node : m_nodes)
	{
		if (!node) continue;

		outJson["Node"].push_back(node->GetGuid().ToString());
	}
}

void NavigationManager::InitAfterLoad()
{
	GameObject::InitAfterLoad();

	m_nodes.clear();

	for (const auto& guid : m_neighborGuids)
	{
		GameObject* obj = m_pOwnerScene->FindObjectByGuid(guid);

		if (!obj) continue;

		if(obj->GetObjectType() == GameObject::ObjectType::NavigationNode)
		{
			auto* node = static_cast<NavigationNode*>(obj);

			if (node)
			{
				m_nodes.push_back(node);
			}
		}
	}

	m_neighborGuids.clear();
}

bool NavigationManager::IsPathClear(const DirectX::SimpleMath::Vector3& start, const DirectX::SimpleMath::Vector3& end)
{
	DirectX::SimpleMath::Vector3 rayOrigin = start;
	rayOrigin.y += 0.4f;

	DirectX::SimpleMath::Vector3 targetPos = end;
	targetPos.y += 0.4f;

	DirectX::SimpleMath::Vector3 toTarget = targetPos - rayOrigin;

	float distance = toTarget.Length();

	if (distance <= 0.001f) return true;

	DirectX::SimpleMath::Vector3 rayDir = toTarget / distance;

	auto collisionLayer = Engine::Collision::Layer::Ground;

	auto hit = App::GetInstance().GetSceneManager().GetCollisionManager().Raycast(rayOrigin, rayDir, distance, collisionLayer);

	if (hit.IsHit)
	{
		return false;
	}

	return true;
}

NavigationNode* NavigationManager::GetNode(int index)
{
	if (index < 0 || index >= static_cast<int>(m_nodes.size())) return nullptr;

	return m_nodes[index];
}

const std::vector<NavigationNode*>& NavigationManager::GetNodes() const
{
	return m_nodes;
}

void NavigationManager::ConnectNodes(NavigationNode* a, NavigationNode* b)
{
	if (!a || !b || a == b) return;

	a->AddNeighbor(b);
	b->AddNeighbor(a);
}

void NavigationManager::DisconnectNodes(NavigationNode * a, NavigationNode * b)
{
	if (!a || !b) return;

	a->RemoveNeighbor(b);
	b->RemoveNeighbor(a);
}

std::vector<NavigationNode*> NavigationManager::FindPathAster(NavigationNode * start, NavigationNode * goal)
{
	if (!start || !goal) return {};

	if (start == goal) return { start };

	// A*探索用データ
	std::unordered_map<NavigationNode*, AsterNode> searchData;

	for (auto* node : m_nodes)
	{
		if (!node) continue;

		AsterNode data;
		data.node   = node;
		data.gConst = FLT_MAX;
		data.hConst = 0.0f;
		data.parent = nullptr;

		searchData[node] = data;
	}

	std::vector<NavigationNode*> openList;
	std::unordered_set<NavigationNode*>closedList;

	// スタート
	searchData[start].gConst = 0.0f;

	searchData[start].hConst = (start->GetPos() - goal->GetPos()).Length();

	openList.push_back(start);

	// A*
	while (!openList.empty())
	{
		// F値が一番小さいNodeを探す
		NavigationNode* current = nullptr;
		float bestF = FLT_MAX;

		for (auto* node : openList)
		{
			if (!node) continue;

			auto it = searchData.find(node);

			if (it == searchData.end()) continue;

			const auto& data = it->second;

			float f = data.gConst + data.hConst;

			if (f < bestF)
			{
				bestF = f;
				current = node;
			}
		}

		if (!current) break;

		// ゴール到着
		if (current == goal)
		{
			std::vector<NavigationNode*> path;

			NavigationNode* node = goal;

			while (node)
			{
				path.push_back(node);

				if (node == start) break;

				node = searchData[node].parent;
			}

			if (path.back() != start) return {};

			// 反転
			std::reverse(path.begin(), path.end());

			return path;
		}

		// Openから削除
		openList.erase(std::remove(openList.begin(), openList.end(), current), openList.end());

		closedList.insert(current);

		// 隣接Nodeを調査
		for (auto* neighbor : current->GetNeighbors())
		{
			if (!neighbor) continue;

			auto neighborIt = searchData.find(neighbor);

			if (neighborIt == searchData.end()) continue;

			// 調査済み
			if (closedList.contains(neighbor)) continue;

			// 現在NodeからNeighborまでの距離
			float moveCost = (current->GetPos() - neighbor->GetPos()).Length();

			float newG = searchData[current].gConst + moveCost;

			// 今までより短い経路なら更新
			if (newG < searchData[neighbor].gConst)
			{
				searchData[neighbor].gConst = newG;

				searchData[neighbor].hConst = (neighbor->GetPos() - goal->GetPos()).Length();

				searchData[neighbor].parent = current;

				// Openに追加
				if (std::find(openList.begin(), openList.end(), neighbor) == openList.end())
				{
					openList.push_back(neighbor);
				}
			}
		}
	}

	// 経路無し
	return {};
}

NavigationNode* NavigationManager::FindNearestNode(const DirectX::SimpleMath::Vector3& position)
{
	NavigationNode* nearest = nullptr;
	float nearestDistanceSq = FLT_MAX;

	for (const auto& node : m_nodes)
	{
		if (!node) continue;

		const auto nodePos = node->GetPos();

		float distanceSq = (nodePos - position).LengthSquared();

		if (distanceSq >= nearestDistanceSq) continue;
		
		if (!IsPathClear(position, nodePos)) continue;

		nearestDistanceSq = distanceSq;
		nearest = node;
		
	}

	return nearest;
}