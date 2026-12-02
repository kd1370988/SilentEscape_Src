#include "Sprite.h"
#include "../../../../Framework/Renderer/RenderPass/RenderPassManager/RenderPassManager.h"
#include "../../../../Framework/Renderer/RenderPass/Sprite3DPass/Sprite3DPass.h"

REGISTER_GAMEOBJECT(Sprite)

Sprite::Sprite()
{
	m_textureColor = { 1.0f,1.0f,1.0f,1.0f };
}

Sprite::~Sprite()
{}

void Sprite::CollectResources(ResourceCollector& collector)
{
	collector.AddTexture(m_textureFilePath);
}

void Sprite::Init()
{
	m_queueType = Render::QueueType::UI;
}

void Sprite::PreUpdate()
{}

void Sprite::Update()
{}

void Sprite::PostUpdate()
{}

void Sprite::Submit()
{
	if (!m_isActive) return;
	if (!m_spTexture)return;
	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();

	switch (m_spriteMode)
	{
	case Sprite::SpriteMode::Screen2D:
		m_spTexture->SubmitTexture(&renderer, m_transform.Pos.x, m_transform.Pos.y, m_transform.Scale.x,m_transform.Scale.y,m_textureColor);
		break;
	case Sprite::SpriteMode::World3D:
	{
		auto* sprite3DPass = renderer.GetRenderPassManager()->GetSprite3DPass();

		if (!sprite3DPass) return;

		const auto worldMatrix = GetWorldMatrix();
		const auto worldPos    = worldMatrix.Translation();

		sprite3DPass->AddSprite(worldPos, { m_transform.Scale.x,m_transform.Scale.y }, m_textureColor, m_spTexture->GetDescriptorIndex());
		break;
	}
	default:
		break;
	}
}

void Sprite::Finalize()
{}

void Sprite::DrawImGui()
{
	GameObject::DrawImGui();

	// Sprite Mode
	{
		static const char* modeItems[] =
		{
			"Screen 2D",
			"World 3D"
		};

		int currentMode = static_cast<int>(m_spriteMode);

		if (ImGui::Combo("Sprite Mode", &currentMode, modeItems, IM_ARRAYSIZE(modeItems)))
		{
			m_spriteMode = static_cast<SpriteMode>(currentMode);
		}
	}

	ImGui::ColorEdit4("TextureColor", &m_textureColor.x);

	ImGui::Text(m_textureFilePath.c_str());

	if (ImGui::Button("Select Texture File..."))
	{
		std::string targetPath = m_textureFilePath;

		if (Window::OpenFileDialog(targetPath, "Open Texture For Collider", Engine::Config::Filter::Texture))
		{
			m_textureFilePath = targetPath;
			m_spTexture		  = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture(m_textureFilePath, false);
		}
	}
}

void Sprite::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("TextureFilePath"))
	{
		m_textureFilePath	= jsonObj["TextureFilePath"].get<std::string>();
		m_spTexture = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture(m_textureFilePath, false);
	}
	if (jsonObj.contains("TextureColor"))
	{
		auto c = jsonObj["TextureColor"];
		m_textureColor = DirectX::SimpleMath::Color(c[0], c[1], c[2], c[3]);
	}
	if (jsonObj.contains("SpriteMode"))
	{
		m_spriteMode = static_cast<SpriteMode>(jsonObj["SpriteMode"].get<int>());
	}
}

void Sprite::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["TextureFilePath"]	= m_textureFilePath;
	outJson["TextureColor"]		= { m_textureColor.x,m_textureColor.y,m_textureColor.z,m_textureColor.w };
	outJson["SpriteMode"]		= static_cast<int>(m_spriteMode); 

}

void Sprite::SetTexture(const std::string& path)
{
	m_textureFilePath = path;
	m_spTexture = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture(m_textureFilePath, false);
}
