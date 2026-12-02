#pragma once

class LightEffectBase;

// ==========================
// LightObject Class
// ==========================
class LightObject : public GameObject
{
public:

	GENERATE_CLASS_TYPE(LightObject);

	enum class LightType
	{
		Point,
		Spot,
		Capsule
	};

	LightObject();
	~LightObject() override;

	void Init() override;
	void InitAfterLoad() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;

	void DrawImGui() override;

	ObjectType GetObjectType() const override
	{
		return ObjectType::LightObject;
	}

	void SetLightEnabled(bool enabled);
	bool IsLightEnabled() const;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

private:

	enum class EffectType
	{
		None,
		Flicker
	};

	void ChangeLightType(LightType newType);

	void ChangeEffectType(EffectType newType);

	void RegisterLight();
	void UnregisterLight();
	void UpdateLight(const DirectX::SimpleMath::Matrix& worldMat);

	void PlayFlickerEffect();

	// ライトのタイプ
	LightType m_lightType = LightType::Point;

	// ポイントライト用
	Engine::RenderConstants::PointLight   m_pointLight;

	// スポットライト用
	Engine::RenderConstants::SpotLight	  m_spotLight;
	DirectX::SimpleMath::Vector3		  m_spotRotation		= DirectX::SimpleMath::Vector3::Zero;

	// カプセルライト用
	Engine::RenderConstants::CapsuleLight m_capsuleLight;
	DirectX::SimpleMath::Vector3		  m_capsuleRotation		= DirectX::SimpleMath::Vector3::Zero;
	float								  m_capsuleHalfLength	= 0.0f;

	// ライトのID
	uint32_t m_lightID = UINT32_MAX;

	// ライトのエフェクト処理
	std::unique_ptr<LightEffectBase> m_lightEffect;
	EffectType						 m_effectType = EffectType::None;

	// エフェクシア再生用
	std::shared_ptr<Effect>			 m_flickerEffect;
	Effekseer::Handle				 m_flickerEffectHandle = 0;
	DirectX::SimpleMath::Vector3	 m_flickerEffectOffset = DirectX::SimpleMath::Vector3::Zero;
};
