#pragma once

class Text;

// ==========================
// ItemUI Class
// ==========================
class ItemUI :public GameObject
{
public:

	GENERATE_CLASS_TYPE(ItemUI);

	ItemUI();
	~ItemUI();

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
		return ObjectType::ItemUI;
	}

	void SetGrenadeCount(uint32_t count);

private:

	uint32_t m_grenadeCount = 0;

	std::shared_ptr<Engine::GraphicResource::Texture> m_spGrenadeTexture = nullptr;
	Text* m_pGrenadeCountText = nullptr;

	DirectX::SimpleMath::Color m_texColor = {1.0f,1.0f,1.0f,1.0f};

};