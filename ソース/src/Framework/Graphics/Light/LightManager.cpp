#include "LightManager.h"
#include "../../Renderer/FrameResource/FrameResource.h"

namespace
{
	void ExtractFrustumPlanes(const DirectX::SimpleMath::Matrix& vp, DirectX::SimpleMath::Vector4 planes[6])
	{
		// Left,Right,Bottom,Top
		planes[0] = { vp._14 + vp._11,vp._24 + vp._21,vp._34 + vp._31,vp._44 + vp._41 };
		planes[1] = { vp._14 - vp._11,vp._24 + vp._21,vp._34 - vp._31,vp._44 - vp._41 };
		planes[2] = { vp._14 + vp._12,vp._24 + vp._22,vp._34 + vp._32,vp._44 + vp._42 };
		planes[3] = { vp._14 - vp._12,vp._24 - vp._22,vp._34 - vp._32,vp._44 - vp._42 };

		// Near,Far
		planes[4] = { vp._13,vp._23,vp._33,vp._43 };
		planes[5] = { vp._14 - vp._13,vp._24 - vp._23,vp._34 - vp._33,vp._44 - vp._43 };

		// 各平面を正規化
		for (int p = 0; p < 6; ++p)
		{
			float len = std::sqrt(planes[p].x * planes[p].x + planes[p].y * planes[p].y + planes[p].z * planes[p].z);
			if (len > 0.0001f)
			{
				planes[p].x /= len;
				planes[p].y /= len;
				planes[p].z /= len;
				planes[p].w /= len;
			}
		}
	}
};

Engine::Light::LightManager::LightManager()
{
	m_ambientData.AmbientColor	= { 0.2f,0.2f,0.2f,1.0f };
	m_ambientData.FogColor		= { 0.0f,0.0f,0.0f,0.0f };
	m_dirLightData.LightDir		= { 1.0f, -1.0f, -1.0f };
	m_dirLightData.Intensity	= 1.0f;
	m_dirLightData.LightColor	= { 1.0f,1.0f,1.0f };

	for (int i = 0; i < Engine::Config::FrameCount; ++i)
	{
		m_isAmbientDirty[i]		 = true;
		m_isDirLightDirty[i]	 = true;
	}

	m_dirLightData.LightDir.Normalize();

	ClearLight(m_pointLights);
	ClearLight(m_spotLights);
	ClearLight(m_capsuleLights);
}

Engine::Light::LightManager::~LightManager()
{
}

void Engine::Light::LightManager::Term()
{
	// 複数ライトをクリア
	ClearLight(m_pointLights);
	ClearLight(m_spotLights);
	ClearLight(m_capsuleLights);

	// アンビエントライトを初期化
	m_ambientData.AmbientColor = { 0.2f,0.2f,0.2f,1.0f };
	m_ambientData.FogColor = { 0.0f,0.0f,0.0f,0.0f };
	for (bool& dirty : m_isAmbientDirty)
	{
		dirty = true;
	}

	// ディレクショナルライトを初期化
	m_dirLightData.LightDir = { 1.0f, -1.0f, -1.0f };
	m_dirLightData.Intensity = 1.0f;
	m_dirLightData.LightColor = { 1.0f,1.0f,1.0f };
	for (bool& dirty : m_isDirLightDirty)
	{
		dirty = true;
	}
}

void Engine::Light::LightManager::SetFogParameters
(
	const DirectX::SimpleMath::Vector3& color
)
{
	m_ambientData.FogColor	= color;
	for (int i = 0; i < Engine::Config::FrameCount; ++i)
	{
		m_isAmbientDirty[i] = true;
	}
}

void Engine::Light::LightManager::SetAmbientColor
(
	const DirectX::SimpleMath::Vector3& color
)
{
	m_ambientData.AmbientColor	= color;
	for (int i = 0; i < Engine::Config::FrameCount; ++i)
	{
		m_isAmbientDirty[i] = true;
	}
}

void Engine::Light::LightManager::SetIBLIntensity(float Intensity)
{
	m_ambientData.IBLIntensity = Intensity;
	for (int i = 0; i < Engine::Config::FrameCount; ++i)
	{
		m_isAmbientDirty[i] = true;
	}
}

void Engine::Light::LightManager::SetDirLightParameters
(
	const DirectX::SimpleMath::Vector3& dir,
	float intensity,
	const DirectX::SimpleMath::Vector3& color
)
{
	m_dirLightData.LightDir		= dir;
	m_dirLightData.Intensity	= intensity;
	m_dirLightData.LightColor	= color;
	for (int i = 0; i < Engine::Config::FrameCount; ++i)
	{
		m_isDirLightDirty[i] = true;
	}
}

uint32_t Engine::Light::LightManager::AddPointLight(const Engine::RenderConstants::PointLight& light)
{
	return AddLight(m_pointLights, light);
}

void Engine::Light::LightManager::RemovePointLight(uint32_t id)
{
	RemoveLight(m_pointLights, id);
}

void Engine::Light::LightManager::SetPointLight(uint32_t id, const Engine::RenderConstants::PointLight& light)
{
	SetLight(m_pointLights, id, light);
}

uint32_t Engine::Light::LightManager::AddSpotLight(const Engine::RenderConstants::SpotLight& light)
{
	return AddLight(m_spotLights, light);
}

void Engine::Light::LightManager::RemoveSpotLight(uint32_t id)
{
	RemoveLight(m_spotLights, id);
}

void Engine::Light::LightManager::SetSpotLight(uint32_t id, const Engine::RenderConstants::SpotLight& light)
{
	SetLight(m_spotLights, id, light);
}

uint32_t Engine::Light::LightManager::AddCapsuleLight(const Engine::RenderConstants::CapsuleLight& light)
{
	return AddLight(m_capsuleLights, light);
}

void Engine::Light::LightManager::RemoveCapsuleLight(uint32_t id)
{
	RemoveLight(m_capsuleLights, id);
}

void Engine::Light::LightManager::SetCapsuleLight(uint32_t id, const Engine::RenderConstants::CapsuleLight& light)
{
	SetLight(m_capsuleLights, id, light);
}

void Engine::Light::LightManager::UpdateBuffer(FrameResource* pCurrFrameResource)
{
	// 現在のフレームインデックスを取得
	auto frameIndex = pCurrFrameResource->GetFrameIndex();

	// 変更があった場合だけバッファ更新
	if (m_isAmbientDirty[frameIndex])
	{
		// バッファデータ更新
		pCurrFrameResource->GetAmbientCB().UpdateBuffer(0, m_ambientData);
		m_isAmbientDirty[frameIndex] = false;
	}
	if (m_isDirLightDirty[frameIndex])
	{
		pCurrFrameResource->GetDirLightCB().UpdateBuffer(0, m_dirLightData);
		m_isDirLightDirty[frameIndex] = false;

		// 静的オブジェクトの影生成のイベントを呼ぶ
		App::GetInstance().GetSceneManager().GetCurrentScene()->GetEventManager().Publish(Engine::Core::Event::EventType::LightDirectionChanged);
	}

	UpdateLightBuffer(m_pointLights,	pCurrFrameResource->GetPointLightsCB(),   frameIndex);
	UpdateLightBuffer(m_spotLights,		pCurrFrameResource->GetSpotLightsCB(),	  frameIndex);
	UpdateLightBuffer(m_capsuleLights,	pCurrFrameResource->GetCapsuleLightsCB(), frameIndex);
}

void Engine::Light::LightManager::DrawImGui()
{
	ImGui::Begin("Environment Settings");
	{
		// ディレクショナルライト
		if (ImGui::CollapsingHeader("Directional Light", ImGuiTreeNodeFlags_DefaultOpen))
		{
			bool isDirLightChanged = false;

			if (ImGui::SliderFloat("Yaw",&m_dirLightYaw,-180.0f,180.0f) | 
				ImGui::SliderFloat("Pitch",&m_dirLightPitch,-89.0f,89.0f))
			{
				float yaw = DirectX::XMConvertToRadians(m_dirLightYaw);
				float pitch = DirectX::XMConvertToRadians(m_dirLightPitch);

				m_dirLightData.LightDir = {
					cosf(pitch) * sinf(yaw),
					-sinf(pitch),
					cosf(pitch) * cosf(yaw) };
				isDirLightChanged = true;
			}
			if (ImGui::ColorEdit3("Color", &m_dirLightData.LightColor.x))
			{
				isDirLightChanged = true;
			}
			if (ImGui::DragFloat("Intensity", &m_dirLightData.Intensity, 0.05f, 0.0f, 20.0f))
			{
				isDirLightChanged = true;
			}

			// 変更があった場合フラグを立てる
			if (isDirLightChanged)
			{
				for (int i = 0; i < Engine::Config::FrameCount; ++i)
				{
					m_isDirLightDirty[i] = true;
				}
			}
		}

		// 環境光とフォグ
		if (ImGui::CollapsingHeader("Ambient & Fog", ImGuiTreeNodeFlags_DefaultOpen))
		{
			bool isAmbientChanged = false;

			if (ImGui::ColorEdit3("Ambient Color", &m_ambientData.AmbientColor.x))
			{
				isAmbientChanged = true;
			}
			if (ImGui::ColorEdit3("Fog Color", &m_ambientData.FogColor.x))
			{
				isAmbientChanged = true;
			}
			if (ImGui::DragFloat("Fog Intensity", &m_ambientData.FogIntensity))
			{
				isAmbientChanged = true;
			}
			if (ImGui::DragFloat("Fog Start", &m_ambientData.FogStart))
			{
				isAmbientChanged = true;
			}
			if (ImGui::DragFloat("Fog End", &m_ambientData.FogEnd))
			{
				isAmbientChanged = true;
			}

			if (isAmbientChanged)
			{
				for (int i = 0; i < Engine::Config::FrameCount; ++i)
				{
					m_isAmbientDirty[i] = true;
				}
			}
		}
	}
	ImGui::End();
}

void Engine::Light::LightManager::Serialize(nlohmann::json& outJson) const
{
	// ディレクショナルライト
	outJson["DirLight"] = {
		{"Direction", {m_dirLightData.LightDir.x,m_dirLightData.LightDir.y,m_dirLightData.LightDir.z}},
		{"Color",	  {m_dirLightData.LightColor.x,m_dirLightData.LightColor.y,m_dirLightData.LightColor.z}},
		{"Intensity",  m_dirLightData.Intensity}
	};

	// アンビエント
	outJson["Ambient"] = {
		{"AmbientColor",{m_ambientData.AmbientColor.x,m_ambientData.AmbientColor.y,m_ambientData.AmbientColor.z}},
		{"FogColor",	{m_ambientData.FogColor.x,m_ambientData.FogColor.y,m_ambientData.FogColor.z}},
		{"IBLIntensity", m_ambientData.IBLIntensity},
		{"FogStart",	 m_ambientData.FogStart},
		{"FogEnd",		 m_ambientData.FogEnd},
		{"FogIntensity", m_ambientData.FogIntensity}
	};
}

void Engine::Light::LightManager::Deserialize(const nlohmann::json& jsonData)
{
	// ディレクショナルライト
	if (jsonData.contains("DirLight"))
	{
		const auto& dirJson	= jsonData["DirLight"];
		if (dirJson.contains("Direction"))	m_dirLightData.LightDir		= { dirJson["Direction"][0],dirJson["Direction"][1] ,dirJson["Direction"][2] };
		if (dirJson.contains("Color"))		m_dirLightData.LightColor	= { dirJson["Color"][0],dirJson["Color"][1],dirJson["Color"][2] };
		if (dirJson.contains("Intensity"))	m_dirLightData.Intensity	= dirJson["Intensity"];
	}

	// アンビエント
	if (jsonData.contains("Ambient"))
	{
		const auto& ambJson			= jsonData["Ambient"];
		if (ambJson.contains("AmbientColor")) m_ambientData.AmbientColor	= {ambJson["AmbientColor"][0],ambJson["AmbientColor"][1] ,ambJson["AmbientColor"][2]};
		if (ambJson.contains("FogColor"))	  m_ambientData.FogColor		= { ambJson["FogColor"][0],ambJson["FogColor"][1] ,ambJson["FogColor"][2] };
		if (ambJson.contains("IBLIntensity")) m_ambientData.IBLIntensity	= ambJson["IBLIntensity"];
		if (ambJson.contains("FogStart"))	  m_ambientData.FogStart		= ambJson["FogStart"];
		if (ambJson.contains("FogEnd"))		  m_ambientData.FogEnd			= ambJson["FogEnd"];
		if (ambJson.contains("FogIntensity")) m_ambientData.FogIntensity	= ambJson["FogIntensity"];
	}

	for (int i = 0; i < Engine::Config::FrameCount; ++i)
	{
		m_isDirLightDirty[i]	= true;
		m_isAmbientDirty[i]		= true;
	}
}

Engine::RenderConstants::CbCascadeShadow Engine::Light::LightManager::CalcCascadeShadowCB(const DirectX::SimpleMath::Vector3& camPos)
{
	Engine::RenderConstants::CbCascadeShadow cbCS;
	auto lightDir = m_dirLightData.LightDir;

	for (int i = 0; i < Engine::RenderConstants::NUM_CASCADES; ++i)
	{
		// 前に作った「超シンプル版」の計算ロジックをここでインライン展開、または関数呼び出し
		DirectX::SimpleMath::Vector3 lightUp = DirectX::SimpleMath::Vector3::Up;
		if (std::abs(lightDir.Dot(lightUp)) > 0.99f) { lightUp = DirectX::SimpleMath::Vector3::Forward; }

		// 箱の中心からライトの逆方向に少し離した位置に仮想シャドウカメラを配置
		float boxSize = Engine::RenderConstants::CASCADE_SIZES[i];

		float zRange = 2000.0f;

		DirectX::SimpleMath::Vector3 lightPos = camPos - (lightDir * (zRange * 0.5f));

		auto lightView = DirectX::SimpleMath::Matrix::CreateLookAt(lightPos, camPos, lightUp);
		auto lightProj = DirectX::SimpleMath::Matrix::CreateOrthographic(boxSize, boxSize, 1.0f, zRange);

		cbCS.LightViewProj[i] = (lightView * lightProj);

		ExtractFrustumPlanes(cbCS.LightViewProj[i], cbCS.FrustumPlanes[i]);
	}
	return cbCS;
}

Engine::RenderConstants::CbStaticShadow Engine::Light::LightManager::CalcStaticShadowCB()
{
	Engine::RenderConstants::CbStaticShadow cbStaticShadow;
	auto lightDir = m_dirLightData.LightDir;

	DirectX::SimpleMath::Vector3 stageCenter = DirectX::SimpleMath::Vector3::Zero;
	float stageSize		= 1000.0f;
	float staticZRange	= 2000.0f;

	DirectX::SimpleMath::Vector3 staticLightUp = DirectX::SimpleMath::Vector3::Up;
	if (std::abs(lightDir.Dot(staticLightUp)) > 0.99f) { staticLightUp = DirectX::SimpleMath::Vector3::Forward; }

	DirectX::SimpleMath::Vector3 staticLightPos = stageCenter - (lightDir * (staticZRange * 0.5f));
	auto staticLightView = DirectX::SimpleMath::Matrix::CreateLookAt(staticLightPos, stageCenter, staticLightUp);
	auto staticLightProj = DirectX::SimpleMath::Matrix::CreateOrthographic(stageSize, stageSize, 1.0f, staticZRange);

	cbStaticShadow.StaticLightViewProj = (staticLightView * staticLightProj);

	ExtractFrustumPlanes(cbStaticShadow.StaticLightViewProj, cbStaticShadow.FrustumPlanes);

	return cbStaticShadow;
}