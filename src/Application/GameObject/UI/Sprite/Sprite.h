#pragma once

// ==========================
// Sprite
// ==========================
class Sprite :public GameObject
{
public:

	enum class SpriteMode
	{
		Screen2D,
		World3D
	};

	GENERATE_CLASS_TYPE(Sprite);

	Sprite();
	~Sprite();

	void CollectResources(ResourceCollector& collector) override;
	void Init() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;
	void Submit() override;
	void Finalize() override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

	void SetSpriteMode(SpriteMode mode)
	{
		m_spriteMode = mode;
	}

	void SetTexture(const std::string& path);
	void SetTextureColor(const DirectX::SimpleMath::Color& color)
	{
		m_textureColor = color;
	}

private:

	std::shared_ptr<Engine::GraphicResource::Texture>	m_spTexture		  = nullptr;
	std::string											m_textureFilePath = "Assets/Texture/";
	DirectX::SimpleMath::Color							m_textureColor;

	SpriteMode m_spriteMode = SpriteMode::Screen2D;
};