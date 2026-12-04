#pragma once

class Text;

// ==========================
// ObjectiveManager Class
// ==========================
class ObjectiveManager : public GameObject
{
public:

	GENERATE_CLASS_TYPE(ObjectiveManager);

	ObjectiveManager();
	~ObjectiveManager() override = default;

	void Init() override;
	void InitAfterLoad() override;
	void Update() override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

private:

	void OnMedicineAcquired();
	void OnEscapeCompleted();

	Engine::Util::Guid m_getMedicineTextGUID;
	Engine::Util::Guid m_escapeTextGUID;

	bool m_hasMedicineTextGUID = false;
	bool m_hasEscapeTextGUID   = false;

	Text* m_getMedicineText = nullptr;
	Text* m_escapeText		= nullptr;
};