#include "EnemyBase.h"
#include "../State/Base/EnemyStateBase.h"
#include "../State/Stun/EnemyStunState.h"
#include "../../../PatrolRoute/PatrolRoute.h"
#include "../../../Navigation/Manager/NavigationManager.h"

EnemyBase::EnemyBase()
{}

EnemyBase::~EnemyBase()
{}

void EnemyBase::Init()
{
	
}

void EnemyBase::InitAfterLoad()
{
	auto scene = m_pOwnerScene;

	if (!scene) return;

	if (m_hasPatrolRoute)
	{
		auto* object = scene->FindObjectByGuid(m_patrolRouteGUID);

		if (object && object->GetObjectType() == GameObject::ObjectType::PatrolRoute)
		{
			m_pPatrolRoute = static_cast<PatrolRoute*>(object);
			auto points = m_pPatrolRoute->GetPatrolPoints();
			m_transform.Pos = points[0];
		}
	}

	auto* obj = scene->FindObjectByType(GameObject::ObjectType::NavigationManager);

	if (obj)
	{
		m_pNavigationManager = static_cast<NavigationManager*>(obj);
	}
}

void EnemyBase::PreUpdate()
{
}

void EnemyBase::Update()
{
	if (m_currentState)
	{
		m_currentState->Update(this);
	}

	if(m_spModel)
	{
		m_animator.Update(m_spModel.get());
		m_animator.CalculateGlobalMatrices(m_spModel.get(), m_nodeGlobalMatrices);
	}
}

void EnemyBase::PostUpdate()
{
	m_isHeard = false;
}

void EnemyBase::Submit()
{
	if (!m_isActive) return;

	GameObject::Submit();
	
	auto& renderer = App::GetInstance().GetRenderer();
	if(m_spModel)
	{
		m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid, &m_nodeGlobalMatrices);
	}
	
	if (m_currentState)
	{
		m_currentState->DebugDraw(this);
	}

	if (m_isDebug && m_hasHearingSound)
	{
		const DirectX::SimpleMath::Color pathColor(
			0.0f, 1.0f, 1.0f, 1.0f); // 水色

		const DirectX::SimpleMath::Color heardColor(
			1.0f, 0.0f, 1.0f, 1.0f); // 紫色

		const auto& sound = m_lastHearingSound;

		// 音源から最初の反射点まで
		renderer.AddLine(
			sound.SoundPos,
			sound.SoundPath[0],
			pathColor);

		// 反射点同士を接続
		for (uint32_t i = 0; i + 1 < sound.PathCount; ++i)
		{
			renderer.AddLine(
				sound.SoundPath[i],
				sound.SoundPath[i + 1],
				pathColor);
		}

		// 最後の経路点から敵が音を認識した位置まで
		renderer.AddLine(
			sound.SoundPath[sound.PathCount - 1],
			sound.HeardPos,
			heardColor);
	}

	// 音を聞く対象として登録
	renderer.AddSoundListener(this, m_hearingRadius);
}

void EnemyBase::DrawImGui()
{
	GameObject::DrawImGui();

	ImGui::Spacing();

	// エネミーの状態に関する情報を表示
	ImGui::Text("Enemy State: %s", m_currentState->GetName().c_str());

	auto scene = App::GetInstance().GetSceneManager().GetCurrentScene();

	ImGui::Checkbox("Debug", &m_isDebug);

	// パトロールルートの設定
	ImGui::Spacing();
	ImGui::TextColored(
		ImVec4(0.4f, 0.8f, 1.0f, 1.0f),
		"[ Patrol Settings ]"
	);
	ImGui::Separator();

	std::string patrolRouteName = "None";

	if (m_hasPatrolRoute)
	{
		auto patrolRoute = scene->FindObjectByGuid(m_patrolRouteGUID);

		if (patrolRoute)
		{
			patrolRouteName = patrolRoute->GetName();
		}
		else
		{
			m_hasPatrolRoute = false;
		}
	}

	ImGui::Text("Patrol Route : ");
	ImGui::SameLine();

	ImGui::Button(patrolRouteName.c_str(), ImVec2(-FLT_MIN, 0));

	if(ImGui::BeginDragDropTarget())
	{
		if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_GUID"))
		{
			IM_ASSERT(payload->DataSize == sizeof(Engine::Util::Guid));
			
			Engine::Util::Guid droppedGuid = *(const Engine::Util::Guid*)payload->Data;

			auto* object = scene->FindObjectByGuid(droppedGuid);

			if (object && object->GetObjectType() == GameObject::ObjectType::PatrolRoute)
			{
				m_patrolRouteGUID = droppedGuid;
				m_pPatrolRoute	  = static_cast<PatrolRoute*>(object);
				m_hasPatrolRoute  = true;
			}
		}
		ImGui::EndDragDropTarget();
	}

	if (m_hasPatrolRoute)
	{
		if (ImGui::Button("Clear Patrol Route"))
		{
			m_hasPatrolRoute	= false;
			m_pPatrolRoute		= nullptr;
			m_patrolRouteGUID	= {};
		}
	}

	ImGui::Spacing();
	ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "[ Hearing Debug]");
	ImGui::Separator();

	if (ImGui::CollapsingHeader("Last Hearing Result"))
	{
		if (m_hasHearingSound)
		{
			const auto& sound = m_lastHearingSound;

			ImGui::Text("Type : %s", sound.Type == HearingSoundType::Direct ? "Direct" : "Reflection");

			ImGui::Text("Perceived Volume : %.4f", sound.PerceivedVolume);

			ImGui::Text("Sound Pos : (%.2f,%.2f,%.2f)", sound.SoundPos.x, sound.SoundPos.y, sound.SoundPos.z);
			ImGui::Text("Heard Pos : (%.2f,%.2f,%.2f)", sound.HeardPos.x, sound.HeardPos.y, sound.HeardPos.z);

			ImGui::Text("Path Count: %u", sound.PathCount);

			for (uint32_t i = 0; i < sound.PathCount && i < 8; ++i)
			{
				ImGui::Text("Path[%u] : (%.2f,%.2f,%.2f)", i, sound.SoundPath[i].x, sound.SoundPath[i].y, sound.SoundPath[i].z);
			}
		}
		else
		{
			ImGui::TextDisabled("No hearing result received.");
		}
	}
}

void EnemyBase::OnHearingSound(const HearingSound& sound)
{
	m_lastHearingSound = sound;
	m_hasHearingSound = true;

	SetAlertPos(sound.SoundPos);
	m_isHeard = true;
}

void EnemyBase::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	m_hasPatrolRoute = false;
	m_pPatrolRoute	 = nullptr;

	if (jsonObj.contains("HasPatrolRoute")) m_hasPatrolRoute = jsonObj["HasPatrolRoute"];

	if (jsonObj.contains("PatrolRouteGUID"))
	{
		std::string strGuid = jsonObj["PatrolRouteGUID"].get<std::string>();
		m_patrolRouteGUID.FromString(strGuid);
	}
}

void EnemyBase::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["HasPatrolRoute"]	= m_hasPatrolRoute;
	outJson["PatrolRouteGUID"]  = m_patrolRouteGUID.ToString();
}

void EnemyBase::Stun(float stunTime)
{
	ChangeState(std::make_unique<EnemyStunState>(stunTime));
}

void EnemyBase::ChangeState(std::unique_ptr<EnemyStateBase> newState)
{
	if (m_currentState == newState) return;

	if (m_currentState)
	{
		m_currentState->Exit(this);
	}

	m_currentState = std::move(newState);

	if (m_currentState)
	{
		m_currentState->Enter(this);
	}
}

bool EnemyBase::CheckHearingStimulus()
{
	return m_isHeard;
}

void EnemyBase::Move(const DirectX::SimpleMath::Vector3 & moveDelta)
{
	m_transform.Pos += moveDelta;
}

void EnemyBase::RotateTo(const DirectX::SimpleMath::Vector3 & moveDir)
{
	if (moveDir.LengthSquared() < 0.001f) return;

	const float targetYaw = std::atan2(moveDir.x, moveDir.z);
	const auto  targetRot = DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(DirectX::SimpleMath::Vector3::Up, targetYaw);

	m_transform.Rotate = DirectX::SimpleMath::Quaternion::Slerp(m_transform.Rotate, targetRot, ROTATION_SPEED * Engine::Core::Time::GetInstance().GetDeltaTime());
}