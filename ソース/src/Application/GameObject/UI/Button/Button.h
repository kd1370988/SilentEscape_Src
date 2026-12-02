#pragma once

// ==========================
// Button
// ==========================
class Button :public GameObject
{
public:

	GENERATE_CLASS_TYPE(Button);

	enum class ButtonType
	{
		None,

		Start,
		Quit,

		Retry,
		Title,

		Continue,
	};

	Button();
	~Button();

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

private:

	void UpdateButton();

	void StartClickFlash();

	ButtonType m_buttonType = ButtonType::None;

	bool m_isHovered = false;
	bool m_isPressed = false;
	bool m_isClicked = false;

	float m_clickFlashTimer = 0.0f;
	float m_clickFlashDuration = 1.0f;
	float m_clickFlashStrength = 0.0f;
	bool m_isFlashPlaying = false;
	bool m_pendingClick = false;

	DirectX::SimpleMath::Vector2 m_collSize = { 10.0f,10.0f };
	bool m_isDebug = false;

	std::shared_ptr<Engine::GraphicResource::Texture> m_spDefaultTexture	   = nullptr;
	std::string										  m_defaultTextureFilePath = "Assets/Texture/";
	DirectX::SimpleMath::Color						  m_defaultTextureColor;

	std::shared_ptr<Engine::GraphicResource::Texture> m_spHoveredTexture	   = nullptr;
	std::string										  m_hoveredTextureFilePath = "Assets/Texture/";
	DirectX::SimpleMath::Color						  m_hoveredTextureColor;

};