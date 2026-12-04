#include "ObjectTrackingCamera.h"

REGISTER_GAMEOBJECT(ObjectTrackingCamera)

ObjectTrackingCamera::ObjectTrackingCamera()
{
	m_spCamera = std::make_shared<Camera>();
}

void ObjectTrackingCamera::Update()
{
	if (!m_hasTarget) return;

	auto scene = App::GetInstance().GetSceneManager().GetCurrentScene();

	auto* target = scene->FindObjectByGuid(m_targetGUID);

	if (!target) return;

	auto& mouseState = Engine::Core::InputManager::GetInstance().GetMouseState();

	// マウスの移動量を取得
	float mouseDX = static_cast<float>(mouseState.x);
	float mouseDY = static_cast<float>(mouseState.y);

	// 回転量加算
	m_yaw += mouseDX * MOUSE_ROTATION_SPEED;
	m_pitch += mouseDY * MOUSE_ROTATION_SPEED;

	// 回転量制限
	m_yaw = std::fmod(m_yaw, DirectX::XM_2PI);
	m_pitch = std::clamp(m_pitch, -1.5f, 1.5f);

	DirectX::SimpleMath::Vector3 targetPos = target->GetPos();

	DirectX::SimpleMath::Vector3 centerPos = targetPos;
	centerPos.y += m_height;

	// 回転計算
	m_transform.Rotate = DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(m_yaw, m_pitch, 0.0f);

	DirectX::SimpleMath::Vector3 offset(0.0f, 0.0f, -m_distance);

	if (m_isADSMode)
	{
		offset.x = 0.7f;
		offset.y = 1.0f;
		offset.z = -1.5f;
	}

	offset = DirectX::SimpleMath::Vector3::Transform(offset, m_transform.Rotate);

	m_transform.Pos = centerPos + offset;

	DirectX::SimpleMath::Vector3 lokkAtPos = centerPos;

	if (m_isADSMode)
	{
		DirectX::SimpleMath::Vector3 right = DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::Right, m_transform.Rotate);

		lokkAtPos += right * 0.25f;
	}

	DirectX::SimpleMath::Matrix view = DirectX::XMMatrixLookAtLH(m_transform.Pos, lokkAtPos, DirectX::SimpleMath::Vector3::Up);

	m_spCamera->SetWorldMatrix(view.Invert());
}

void ObjectTrackingCamera::PostUpdate()
{
	if (!m_hasTarget) return;

	// レイのスタート地点
	DirectX::SimpleMath::Vector3 rayOrigin;

	auto  scene  = App::GetInstance().GetSceneManager().GetCurrentScene();
	auto* target = scene->FindObjectByGuid(m_targetGUID);
	if (!target)return;
	
	rayOrigin = target->GetPos();
	rayOrigin.y += m_height;
	
	DirectX::SimpleMath::Vector3 desiredCameraPos = m_transform.Pos;

	DirectX::SimpleMath::Vector3 rayDir = desiredCameraPos - rayOrigin;
	float currentDistance = rayDir.Length();

	if (currentDistance > 0.0f)
	{
		rayDir.Normalize();

		auto collisionLayer = Engine::Collision::Layer::Ground;

		auto hit = App::GetInstance().GetSceneManager().GetCollisionManager().Raycast(rayOrigin,rayDir,currentDistance,collisionLayer);

		if (hit.IsHit)
		{
			m_transform.Pos = hit.HitPoint - (rayDir * 0.2f);

			DirectX::SimpleMath::Vector3 lookAt;

			lookAt = rayOrigin;

			DirectX::SimpleMath::Matrix view = DirectX::XMMatrixLookAtLH(m_transform.Pos, lookAt, DirectX::SimpleMath::Vector3::Up);
			m_spCamera->SetWorldMatrix(view.Invert());
		}
	}

	DirectX::SimpleMath::Vector3	pos, scale;
	DirectX::SimpleMath::Quaternion rot;
	auto mat = m_spCamera->GetWorldMatrix();
	mat.Decompose(scale, rot, pos);
	App::GetInstance().GetAudioEngine().SetListenerPosition(pos);
	App::GetInstance().GetAudioEngine().SetListenerOrientation(rot);
	UpdateMatrix();
}

void ObjectTrackingCamera::Submit()
{
	if (!m_hasTarget) return;
	auto  scene  = App::GetInstance().GetSceneManager().GetCurrentScene();
	auto* target = scene->FindObjectByGuid(m_targetGUID);
	if (!target)return;

	auto& renderer = App::GetInstance().GetRenderer();
	// 音を聞く対象として登録
	renderer.AddSoundListener(target, 1.0f);
}

void ObjectTrackingCamera::DrawImGui()
{
	GameObject::DrawImGui();

	ImGui::Spacing();
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "[ Tracking Camera Settings ]");
	ImGui::Separator();

	auto scene = App::GetInstance().GetSceneManager().GetCurrentScene();

	std::string currentTargetName = "None";
	if (m_hasTarget)
	{
		auto target = scene->FindObjectByGuid(m_targetGUID);
		if (target)
		{
			currentTargetName = target->GetName();
		}
		else
		{
			m_hasTarget = false;
		}
	}

	ImGui::Text("Target Object : ");
	ImGui::SameLine();

	ImGui::Button(currentTargetName.c_str(), ImVec2(-FLT_MIN, 0));

	if (ImGui::BeginDragDropTarget())
	{
		if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_GUID"))
		{
			IM_ASSERT(payload->DataSize == sizeof(Engine::Util::Guid));

			Engine::Util::Guid droppedGuid = *(const Engine::Util::Guid*)payload->Data;
			SetTargetGUID(droppedGuid);
		}
		ImGui::EndDragDropTarget();
	}

	if (m_hasTarget)
	{
		if (ImGui::Button("Clear Target"))
		{
			ClearTarget();
		}
	}

	ImGui::Spacing();
	ImGui::SliderFloat("Distance", &m_distance, 1.0f, 20.0f);
	ImGui::SliderFloat("Height",   &m_height,  -5.0f, 10.0f);

	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Spacing();

	auto currentScene = App::GetInstance().GetSceneManager().GetCurrentScene();

	m_isMainCamera = (currentScene && currentScene->GetMainGameCamera() == m_spCamera);

	if (ImGui::Checkbox("IsMain Game Camera", &m_isMainCamera))
	{
		if (currentScene)
		{
			if (m_isMainCamera)
			{
				currentScene->SetMainCamera(this);
			}
			else
			{
				currentScene->SetMainCamera(nullptr);
			}
		}
	}
}

void ObjectTrackingCamera::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("HasTarget"))	  m_hasTarget	 = jsonObj["HasTarget"];
	if (jsonObj.contains("Distance"))	  m_distance	 = jsonObj["Distance"];
	if (jsonObj.contains("Height"))		  m_height		 = jsonObj["Height"];
	if (jsonObj.contains("IsMainCamera")) m_isMainCamera = jsonObj["IsMainCamera"];

	if (m_isMainCamera)
	{
		m_pOwnerScene->SetMainCamera(this);
	}

	if (jsonObj.contains("TargetGUID"))
	{
		std::string strGuid = jsonObj["TargetGUID"].get<std::string>();
		m_targetGUID.FromString(strGuid);
	}
}

void ObjectTrackingCamera::Serialize(nlohmann::json& outJson) const
{
	GameObject::Serialize(outJson);

	outJson["HasTarget"]	= m_hasTarget;
	outJson["Distance"]		= m_distance;
	outJson["Height"]		= m_height;
	outJson["IsMainCamera"] = m_isMainCamera;
	outJson["TargetGUID"]	= m_targetGUID.ToString();
}

void ObjectTrackingCamera::OnHearingSound(const HearingSound& sound)
{
	
}