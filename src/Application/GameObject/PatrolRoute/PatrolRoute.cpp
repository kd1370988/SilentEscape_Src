#include "PatrolRoute.h"

REGISTER_GAMEOBJECT(PatrolRoute)

PatrolRoute::~PatrolRoute()
{}

void PatrolRoute::Init()
{}

void PatrolRoute::Submit()
{
	if (m_patrolPoints.size() < 2) return;
	if (m_isDebugDrawEnabled == false) return;

	// パトロールポイントを結ぶ線を描画
	for (size_t i = 0; i + 1 < m_patrolPoints.size(); ++i)
	{
		auto& renderer = App::GetInstance().GetRenderer();
		renderer.AddLine(m_patrolPoints[i], m_patrolPoints[i + 1], m_routeColor);
	}

	// Loopの場合、最後のポイントと最初のポイントを結ぶ線を描画
	if (m_patrolRouteType == PatrolRouteType::Loop)
	{
		auto& renderer = App::GetInstance().GetRenderer();
		renderer.AddLine(m_patrolPoints.back(), m_patrolPoints.front(), m_routeColor);
	}
}

void PatrolRoute::DrawImGui()
{
	ImGui::Text("GUID : %s", m_guid.ToString().c_str());

	char nameBuffer[256];
	strcpy_s(nameBuffer, m_name.c_str());
	if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer)))
	{
		m_name = nameBuffer;
	}
	ImGui::Separator();

	// パトロールタイプのコンボボックス
	const char* patrolTypes[] =
	{
		"Loop",
		"PingPong"
	};

	int currentType = static_cast<int>(m_patrolRouteType);

	if (ImGui::Combo("Patrol Type", &currentType, patrolTypes, IM_ARRAYSIZE(patrolTypes)))
	{
		m_patrolRouteType = static_cast<PatrolRouteType>(currentType);
	}

	ImGui::Separator();

	// デバッグワイヤの表示切り替え
	ImGui::Checkbox("Show Debug Wire", &m_isDebugDrawEnabled);

	if (m_isDebugDrawEnabled)
	{
		//  デバックラインの色を変更
		ImGui::ColorEdit4("Route Color", reinterpret_cast<float*>(&m_routeColor));
	}

	ImGui::Separator();

	ImGui::Text("Patrol Points");

	ImGui::Separator();

	DirectX::SimpleMath::Vector3 newPoint(0.0f, 0.0f, 0.0f);

	for (size_t i = 0; i < m_patrolPoints.size(); ++i)
	{
		ImGui::PushID(static_cast<int>(i));

		// ポイント番号
		char pointLabel[64];
		sprintf_s(pointLabel, "Point %zu", i);
		const bool isOpen = ImGui::TreeNode(pointLabel);

		// 削除ボタン
		ImGui::SameLine();
		if (ImGui::Button("Remove"))
		{
			RemovePatrolPoint(i);

			ImGui::PopID();
			break;
		}

		if(isOpen)
		{
			// 座標表示と編集
			ImGui::DragFloat3("Position", &m_patrolPoints[i].x, 0.1f);

			ImGui::TreePop();
		}

		ImGui::Separator();

		ImGui::PopID();

		newPoint = m_patrolPoints[i]; // 最後のポイントの座標を新しいポイントの初期値として使用
	}

	// 追加ボタン
	if (ImGui::Button("Add Point"))
	{
		AddPatrolPoint(newPoint);
	}
}

void PatrolRoute::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("PatrolRouteType"))	m_patrolRouteType	 = static_cast<PatrolRouteType>(jsonObj["PatrolRouteType"].get<int>());
	if (jsonObj.contains("IsDebugDrawEnabled")) m_isDebugDrawEnabled = jsonObj["IsDebugDrawEnabled"].get<bool>();

	if (jsonObj.contains("RouteColor"))
	{
		const auto& colorJson = jsonObj["RouteColor"];
		m_routeColor.x = colorJson[0].get<float>();
		m_routeColor.y = colorJson[1].get<float>();
		m_routeColor.z = colorJson[2].get<float>();
		m_routeColor.w = colorJson[3].get<float>();
	}

	if (jsonObj.contains("PatrolPoints"))
	{
		m_patrolPoints.clear();

		for (const auto& pointJson : jsonObj["PatrolPoints"])
		{
			DirectX::SimpleMath::Vector3 point;

			if (pointJson.contains("x") && pointJson.contains("y") && pointJson.contains("z"))
			{
				point.x = pointJson["x"].get<float>();
				point.y = pointJson["y"].get<float>();
				point.z = pointJson["z"].get<float>();
				m_patrolPoints.push_back(point);
			}
		}
	}
}

void PatrolRoute::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["PatrolRouteType"]		= static_cast<int>(m_patrolRouteType);
	outJson["IsDebugDrawEnabled"]	= m_isDebugDrawEnabled;
	outJson["RouteColor"]			= { m_routeColor.x, m_routeColor.y, m_routeColor.z, m_routeColor.w };

	outJson["PatrolPoints"] = nlohmann::json::array();
	for (const auto& point : m_patrolPoints)
	{
		nlohmann::json pointJson;

		pointJson["x"] = point.x;
		pointJson["y"] = point.y;
		pointJson["z"] = point.z;

		outJson["PatrolPoints"].push_back(pointJson);
	}
}

const DirectX::SimpleMath::Vector3& PatrolRoute::GetNextPatrolPoint(size_t& currentIndex, bool& isReverse) const
{
	currentIndex = GetNextPatrolPointIndex(currentIndex, isReverse);

	return m_patrolPoints[currentIndex];
}

void PatrolRoute::AddPatrolPoint(const DirectX::SimpleMath::Vector3 & point)
{
	m_patrolPoints.push_back(point);
}

void PatrolRoute::RemovePatrolPoint(size_t index)
{
	if (index < m_patrolPoints.size())
	{
		m_patrolPoints.erase(m_patrolPoints.begin() + index);
	}
}

size_t PatrolRoute::GetNextPatrolPointIndex(size_t currentIndex, bool& isReverse) const
{
	const size_t pointCount = m_patrolPoints.size();

	if (pointCount == 0) return 0;
	if (pointCount == 1) return 0;

	switch (m_patrolRouteType)
	{
	case PatrolRoute::PatrolRouteType::Loop:
		return (currentIndex + 1) % pointCount;
	case PatrolRoute::PatrolRouteType::PingPong:
		if (!isReverse)
		{
			// 最後のポイントに到着した
			if(currentIndex >= pointCount - 1)
			{
				isReverse = true;
				return pointCount - 2;
			}

			return currentIndex + 1;
		}
		else
		{
			// 最初のポイントに到着した
			if (currentIndex == 0)
			{
				isReverse = false;
				return 1;
			}

			return currentIndex - 1;
		}
	}

	return 0;
}
