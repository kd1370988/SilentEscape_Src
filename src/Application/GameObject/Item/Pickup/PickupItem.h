#pragma once

class Player;

// ==========================
// PickupItem class
// ==========================
class PickupItem : public GameObject
{
public:

	PickupItem();
	virtual ~PickupItem() override;

	virtual void Init() override {}
	virtual void InitAfterLoad() override {}
	virtual void Update() override {}
	virtual void Submit() override;
	virtual void Finalize() override {}
	virtual void DrawImGui()override;

	virtual std::string GetType() const override { return "PickupItem"; }
	ObjectType GetObjectType() const override { return ObjectType::PickupItem; }

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

	virtual void OnPickup(Player* player);

protected:

	std::shared_ptr<Model> m_spModel = nullptr;

};