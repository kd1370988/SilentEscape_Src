#pragma once

// ==========================
// SoundUI Class
// ==========================
class SoundUI :public GameObject
{
public:

	GENERATE_CLASS_TYPE(SoundUI);

	SoundUI();
	~SoundUI();

	void Init() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;
	void Submit() override;
	void Finalize() override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

	ObjectType GetObjectType() const override
	{
		return ObjectType::SoundUI;
	}

	void SetSoundVolume(float volume)
	{
		m_soundVolume = std::clamp(volume, 0.0f, 1.0f);
	}

private:

	static constexpr int BARCOUNT = 30;

	float m_soundVolume = 0.0f;

	std::array<float, BARCOUNT> m_barHeights{};

	float m_barPhase[BARCOUNT]{};

	std::shared_ptr<Engine::GraphicResource::Texture> m_spBarTexture   = nullptr;

	// バーのサイズ
	float m_barWidth   = 0.0f;
	float m_barSpacing = 0.0f;
	float m_maxHeight  = 0.0f;

	DirectX::SimpleMath::Color m_barColor;
	DirectX::SimpleMath::Color m_lowColor;
	DirectX::SimpleMath::Color m_midColor;
	DirectX::SimpleMath::Color m_highColor;

	DirectX::SimpleMath::Color m_frontTexColor;

	float m_time = 0.0f;
};