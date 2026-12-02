#pragma once

// ==========================
// InteractionUI Class
// ==========================
class InteractionUI : public GameObject
{
public:

	GENERATE_CLASS_TYPE(InteractionUI);

	InteractionUI() = default;
	~InteractionUI() override = default;

	void Init() override;
	void InitAfterLoad() override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager);
	void Serialize(nlohmann::json& outJson) const;

	void DrawImGui() override;

	GameObject::ObjectType GetObjectType() const override
	{
		return GameObject::ObjectType::InteractionUI;
	}

	void Show();
	void Hide();

private:

	GameObject*		   m_text	  = nullptr;
	Engine::Util::Guid m_textGuid = {};

};