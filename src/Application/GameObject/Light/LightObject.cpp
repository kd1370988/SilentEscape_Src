#include "LightObject.h"

#include "Effect/Flicker/LightEffectFlicker.h"

REGISTER_GAMEOBJECT(LightObject)

LightObject::LightObject()
{}

LightObject::~LightObject()
{
	UnregisterLight();
}

void LightObject::Init()
{}

void LightObject::InitAfterLoad()
{
	RegisterLight();

	m_flickerEffect = App::GetInstance().GetResourceManager().GetEffectManager().LoadEffect("Assets/Effects/FlickerEffect.efk");
}

void LightObject::PreUpdate()
{}

void LightObject::Update()
{
	if (m_lightEffect)
	{
		m_lightEffect->Update();

		if (m_lightEffect->ConsumeTrigger())
		{
			PlayFlickerEffect();
		}
	}
}

void LightObject::PostUpdate()
{
	// 自身の行列を更新
	UpdateMatrix();

	// ライトを更新
	UpdateLight(GetWorldMatrix());
}

void LightObject::DrawImGui()
{
	// LightType
	const char* lightTypes[] =
	{
		"Point",
		"Spot",
		"Capsule"
	};

	int currentType = static_cast<int>(m_lightType);

	if (ImGui::Combo("Light Type", &currentType, lightTypes, IM_ARRAYSIZE(lightTypes)))
	{
		LightType newType = static_cast<LightType>(currentType);

		ChangeLightType(newType);
	}

	ImGui::Separator();

	// EffectType
	const char* effectTypes[] =
	{
		"None",
		"Flicker"
	};

	int currentEffect = static_cast<int>(m_effectType);

	if (ImGui::Combo("Effect", &currentEffect, effectTypes, IM_ARRAYSIZE(effectTypes)))
	{
		ChangeEffectType(static_cast<EffectType>(currentEffect));
	}

	if (m_lightEffect)
	{
		if (ImGui::TreeNode("Effect Settings"))
		{
			ImGui::DragFloat3("Effect Offset", &m_flickerEffectOffset.x, 0.1f);

			m_lightEffect->DrawImGui();

			ImGui::TreePop();
		}
	}

	ImGui::Separator();

	// ライトの位置
	ImGui::DragFloat3("Pos", &m_transform.Pos.x, 0.1f);

	ImGui::Separator();

	// ライトの設定
	switch (m_lightType)
	{
	case LightObject::LightType::Point:
	{
		bool enabled = m_pointLight.Enabled != 0;

		if (ImGui::Checkbox("Enabled", &enabled ))
		{
			m_pointLight.Enabled = enabled ? 1 : 0;
		}

		ImGui::DragFloat("Range",		&m_pointLight.Range,	 0.1f, 0.0f, FLT_MAX);
		ImGui::DragFloat("Intensity",	&m_pointLight.Intensity, 0.1f, 0.0f, FLT_MAX);
		ImGui::ColorEdit3("Color",		&m_pointLight.Color.x);
		break;
	}
	case LightObject::LightType::Spot:
	{
		bool enabled = m_spotLight.Enabled != 0;

		if (ImGui::Checkbox("Enabled", &enabled))
		{
			m_spotLight.Enabled = enabled ? 1 : 0;
		}

		ImGui::DragFloat("Range", &m_spotLight.Range, 0.1f, 0.0f, FLT_MAX);

		float angleDegrees = DirectX::XMConvertToDegrees(m_spotLight.Angle);
		if (ImGui::DragFloat("Angle", &angleDegrees, 1.0f, 0.0f))
		{
			m_spotLight.Angle = DirectX::XMConvertToRadians(angleDegrees);
		}
		
		DirectX::SimpleMath::Vector3 rotationDegrees =
		{
			DirectX::XMConvertToDegrees(m_spotRotation.x),
			DirectX::XMConvertToDegrees(m_spotRotation.y),
			DirectX::XMConvertToDegrees(m_spotRotation.z)
		};
		if (ImGui::DragFloat3("Light Rotation",	&rotationDegrees.x, 1.0f, -180.0f, 180.0f))
		{
			m_spotRotation.x = DirectX::XMConvertToRadians(rotationDegrees.x);
			m_spotRotation.y = DirectX::XMConvertToRadians(rotationDegrees.y);
			m_spotRotation.z = DirectX::XMConvertToRadians(rotationDegrees.z);
		}
		ImGui::DragFloat("Intensity", &m_spotLight.Intensity, 0.1f, 0.0f, FLT_MAX);
		ImGui::ColorEdit3("Color", &m_spotLight.Color.x);
		break;
	}
	case LightObject::LightType::Capsule:
	{
		bool enabled = m_capsuleLight.Enabled != 0;

		if (ImGui::Checkbox("Enabled", &enabled))
		{
			m_capsuleLight.Enabled = enabled ? 1 : 0;
		}

		ImGui::DragFloat("Range",		&m_capsuleLight.Range, 0.1f, 0.0f, FLT_MAX);
		ImGui::DragFloat("Half Length", &m_capsuleHalfLength,  0.1f, 0.0f, FLT_MAX);
		DirectX::SimpleMath::Vector3 rotationDegrees =
		{
			DirectX::XMConvertToDegrees(m_capsuleRotation.x),
			DirectX::XMConvertToDegrees(m_capsuleRotation.y),
			DirectX::XMConvertToDegrees(m_capsuleRotation.z)
		};
		if (ImGui::DragFloat3(
			"Light Rotation",
			&rotationDegrees.x,
			1.0f, -180.0f, 180.0f))
		{
			m_capsuleRotation.x = DirectX::XMConvertToRadians(rotationDegrees.x);
			m_capsuleRotation.y = DirectX::XMConvertToRadians(rotationDegrees.y);
			m_capsuleRotation.z = DirectX::XMConvertToRadians(rotationDegrees.z);
		}
		ImGui::DragFloat("Radius",		&m_capsuleLight.Radius,		0.1f, 0.0f, FLT_MAX);
		ImGui::DragFloat("Intensity",	&m_capsuleLight.Intensity,	0.1f, 0.0f, FLT_MAX);
		ImGui::ColorEdit3("Color",		&m_capsuleLight.Color.x);
		break;
	}
	default:
		break;
	}
}

void LightObject::SetLightEnabled(bool enabled)
{
	switch (m_lightType)
	{
	case LightObject::LightType::Point:
		m_pointLight.Enabled = enabled ? 1 : 0;
		break;
	case LightObject::LightType::Spot:
		m_spotLight.Enabled = enabled ? 1 : 0;
		break;
	case LightObject::LightType::Capsule:
		m_capsuleLight.Enabled = enabled ? 1 : 0;
		break;
	default:
		break;
	}
}

bool LightObject::IsLightEnabled() const
{
	switch (m_lightType)
	{
	case LightObject::LightType::Point:
		return m_pointLight.Enabled != 0;
	case LightObject::LightType::Spot:
		return m_spotLight.Enabled != 0;
	case LightObject::LightType::Capsule:
		return m_capsuleLight.Enabled != 0;
	default:
		return false;
	}
}

void LightObject::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("LightType"))
	{
		m_lightType = static_cast<LightType>(jsonObj["LightType"].get<int>());
	}

	switch (m_lightType)
	{
	case LightObject::LightType::Point:
	{
		if (jsonObj.contains("PointLight"))
		{
			const auto& data = jsonObj["PointLight"];

			if (data.contains("Color"))
			{
				auto color = data["Color"];
				m_pointLight.Color = { color[0],color[1],color[2] };
			}

			if(data.contains("Range"))		 m_pointLight.Range		= data["Range"];
			if(data.contains("Intensity"))	 m_pointLight.Intensity = data["Intensity"];
			if(data.contains("Enabled"))	 m_pointLight.Enabled	= data["Enabled"];
		}
		break;
	}
	case LightObject::LightType::Spot:
	{
		if (jsonObj.contains("SpotLight"))
		{
			const auto& data = jsonObj["SpotLight"];

			if (data.contains("Color"))
			{
				auto color = data["Color"];
				m_spotLight.Color = { color[0],color[1],color[2] };
			}

			if (data.contains("Rotation"))
			{
				auto rotation = data["Rotation"];
				m_spotRotation = { rotation[0],rotation[1],rotation[2] };
			}

			if(data.contains("Range"))		 m_spotLight.Range		= data["Range"];
			if(data.contains("Intensity"))	 m_spotLight.Intensity	= data["Intensity"];
			if(data.contains("Angle"))		 m_spotLight.Angle		= data["Angle"];
			if(data.contains("Enabled"))	 m_spotLight.Enabled	= data["Enabled"];
		}
		break;
	}
	case LightObject::LightType::Capsule:
	{
		if (jsonObj.contains("CapsuleLight"))
		{
			const auto& data = jsonObj["CapsuleLight"];

			if (data.contains("Color"))
			{
				auto color = data["Color"];
				m_capsuleLight.Color = { color[0],color[1],color[2] };
			}

			if (data.contains("Rotation"))
			{
				auto rotation = data["Rotation"];
				m_capsuleRotation = { rotation[0],rotation[1],rotation[2] };
			}

			if(data.contains("Range"))		m_capsuleLight.Range	 = data["Range"];
			if(data.contains("Intensity"))	m_capsuleLight.Intensity = data["Intensity"];
			if(data.contains("Radius"))		m_capsuleLight.Radius	 = data["Radius"];
			if(data.contains("Enabled"))	m_capsuleLight.Enabled	 = data["Enabled"];
			if(data.contains("HalfLength")) m_capsuleHalfLength		 = data["HalfLength"];
		}
		break;
	}
	default:
		break;
	}

	// Effect
	if (jsonObj.contains("EffectType"))
	{
		m_effectType = static_cast<EffectType>(jsonObj["EffectType"].get<int>());
	}

	m_lightEffect.reset();

	switch (m_effectType)
	{
	case LightObject::EffectType::None:
		break;
	case LightObject::EffectType::Flicker:
		m_lightEffect = std::make_unique<LightEffectFlicker>();
		break;
	default:
		break;
	}

	if (m_lightEffect && jsonObj.contains("EffectSettings"))
	{
		m_lightEffect->Deserialize(jsonObj["EffectSettings"]);

		if (jsonObj.contains("EffectOffset"))
		{
			auto offset = jsonObj["EffectOffset"];
			m_flickerEffectOffset = { offset[0],offset[1],offset[2] };
		}
	}
}

void LightObject::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["LightType"]  = m_lightType;
	outJson["EffectType"] = m_effectType;

	switch (m_lightType)
	{
	case LightObject::LightType::Point:
	{
		auto& pointLight = m_pointLight;
		outJson["PointLight"] = {
			{"Color"	,{pointLight.Color.x,pointLight.Color.y,pointLight.Color.z }},
			{"Range"	, pointLight.Range											},
			{"Intensity", pointLight.Intensity										},
			{"Enabled"	, pointLight.Enabled										} };
		break;
	}
	case LightObject::LightType::Spot:
	{
		auto& spotLight = m_spotLight;
		outJson["SpotLight"] = {
			{"Color"	,{spotLight.Color.x,spotLight.Color.y,spotLight.Color.z	   }},
			{"Rotation"	,{m_spotRotation.x  ,m_spotRotation.y  ,m_spotRotation.z   }},
			{"Range"	, spotLight.Range											},
			{"Intensity", spotLight.Intensity										},
			{"Angle"	, spotLight.Angle											},
			{"Enabled"	, spotLight.Enabled											} };
		break;
	}
	case LightObject::LightType::Capsule:
	{
		auto& capsuleLight = m_capsuleLight;
		outJson["CapsuleLight"] = {
			{"Color"	 ,{capsuleLight.Color.x,capsuleLight.Color.y,capsuleLight.Color.z	}},
			{"Rotation"	 ,{m_capsuleRotation.x  ,m_capsuleRotation.y  ,m_capsuleRotation.z  }},
			{"Range"	 , capsuleLight.Range												 },
			{"Intensity" , capsuleLight.Intensity											 },
			{"Radius"	 , capsuleLight.Radius												 },
			{"Enabled"	 , capsuleLight.Enabled												 },
			{"HalfLength",m_capsuleHalfLength												 } };
		break;
	}
	default:
		break;
	}

	if (m_lightEffect)
	{
		nlohmann::json effectJson;
		m_lightEffect->Serialize(effectJson);

		outJson["EffectSettings"] = effectJson;

		outJson["EffectOffset"] = { m_flickerEffectOffset.x, m_flickerEffectOffset.y, m_flickerEffectOffset.z };
	}
}

void LightObject::ChangeLightType(LightType newType)
{
	// 現在と同じなら変更なし
	if (m_lightType == newType) return;

	// 現在のライトを削除
	if(m_lightID != UINT32_MAX)
	{
		UnregisterLight();
	}

	// タイプを更新
	m_lightType = newType;

	// 新しいライトを登録
	RegisterLight();
}

void LightObject::ChangeEffectType(EffectType newType)
{
	if (m_effectType == newType) return;

	m_lightEffect.reset();

	m_effectType = newType;

	switch (m_effectType)
	{
	case LightObject::EffectType::None:
		break;
	case LightObject::EffectType::Flicker:
		m_lightEffect = std::make_unique<LightEffectFlicker>();
		break;
	default:
		break;
	}
}

void LightObject::RegisterLight()
{
	if (!m_pOwnerScene) return;
	auto& lightManager = m_pOwnerScene->GetLightManager();

	switch (m_lightType)
	{
	case LightObject::LightType::Point:
	{
		m_lightID = lightManager.AddPointLight(m_pointLight);
		break;
	}
	case LightObject::LightType::Spot:
	{
		m_lightID = lightManager.AddSpotLight(m_spotLight);
		break;
	}
	case LightObject::LightType::Capsule:
	{
		m_lightID = lightManager.AddCapsuleLight(m_capsuleLight);
		break;
	}
	default:
		break;
	}
}

void LightObject::UnregisterLight()
{
	if (m_lightID == UINT32_MAX) return;

	auto& lightManager = m_pOwnerScene->GetLightManager();

	switch (m_lightType)
	{
	case LightObject::LightType::Point:
	{
		lightManager.RemovePointLight(m_lightID);
		break;
	}
	case LightObject::LightType::Spot:
	{
		lightManager.RemoveSpotLight(m_lightID);
		break;
	}
	case LightObject::LightType::Capsule:
	{
		lightManager.RemoveCapsuleLight(m_lightID);
		break;
	}
	default:
		break;
	}

	m_lightID = UINT32_MAX;
}

void LightObject::UpdateLight(const DirectX::SimpleMath::Matrix& worldMat)
{
	auto& lightManager = m_pOwnerScene->GetLightManager();

	switch (m_lightType)
	{
	case LightObject::LightType::Point:
	{
		m_pointLight.Pos = worldMat.Translation();

		auto light = m_pointLight;

		if (m_lightEffect)
		{
			light.Intensity *= m_lightEffect->GetIntensityMultiplier();
			light.Color		*= m_lightEffect->GetColor();
		}

		lightManager.SetPointLight(m_lightID, light);
		break;
	}
	case LightObject::LightType::Spot:
	{
		m_spotLight.Pos = worldMat.Translation();

		// ローカル回転行列計算
		DirectX::SimpleMath::Matrix  lightRot = DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_spotRotation.y, m_spotRotation.x, m_spotRotation.z);
		DirectX::SimpleMath::Vector3 localDir = DirectX::SimpleMath::Vector3::Forward;
		localDir = DirectX::SimpleMath::Vector3::TransformNormal(localDir, lightRot);

		// ワールドに変換
		m_spotLight.Dir = DirectX::SimpleMath::Vector3::TransformNormal(localDir, worldMat);
		m_spotLight.Dir.Normalize();

		auto light = m_spotLight;

		if (m_lightEffect)
		{
			light.Intensity *= m_lightEffect->GetIntensityMultiplier();
			light.Color		*= m_lightEffect->GetColor();
		}

		lightManager.SetSpotLight(m_lightID, light);
		break;
	}
	case LightObject::LightType::Capsule:
	{
		// ローカル回転行列
		DirectX::SimpleMath::Matrix  lightRot = DirectX::SimpleMath::Matrix::CreateFromYawPitchRoll(m_capsuleRotation.y, m_capsuleRotation.x, m_capsuleRotation.z);
		DirectX::SimpleMath::Vector3 localStart(0.0f, 0.0f, -m_capsuleHalfLength);
		DirectX::SimpleMath::Vector3 localEnd  (0.0f, 0.0f,  m_capsuleHalfLength);

		// カプセル自身の回転を適応
		localStart = DirectX::SimpleMath::Vector3::Transform(localStart, lightRot);
		localEnd   = DirectX::SimpleMath::Vector3::Transform(localEnd,   lightRot);

		m_capsuleLight.Start = DirectX::SimpleMath::Vector3::Transform(localStart, worldMat);
		m_capsuleLight.End   = DirectX::SimpleMath::Vector3::Transform(localEnd,   worldMat);

		auto light = m_capsuleLight;

		if (m_lightEffect)
		{
			light.Intensity *= m_lightEffect->GetIntensityMultiplier();
			light.Color		*= m_lightEffect->GetColor();
		}

		lightManager.SetCapsuleLight(m_lightID, light);
		break;
	}
	default:
		break;
	}
}

void LightObject::PlayFlickerEffect()
{
	if (!m_flickerEffect) return;

	auto& effectManager = App::GetInstance().GetResourceManager().GetEffectManager();

	// すでに再生中のエフェクトがある場合は停止
	if (effectManager.Exists(m_flickerEffectHandle))
	{
		effectManager.Stop(m_flickerEffectHandle);
	}

	auto worldMat = GetWorldMatrix();

	auto pos = DirectX::SimpleMath::Vector3::Transform(m_flickerEffectOffset, worldMat);;

	m_flickerEffectHandle = effectManager.Play(m_flickerEffect, { pos.x, pos.y, pos.z });
}
