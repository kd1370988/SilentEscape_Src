#pragma once

#include "../PickupItem.h"

// ==========================
// Medicine Class
// ==========================
class Medicine : public PickupItem
{
public:

	GENERATE_CLASS_TYPE(Medicine);

	Medicine();
	~Medicine() override;

	void CollectResources(ResourceCollector& collector) override;
	void Init() override;
	void InitAfterLoad() override;
	void Update() override;
	void Submit() override;
	void Finalize() override;
	void DrawImGui()override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

	void OnPickup(Player* player) override;

private:

	void SetBeforePickup();
	void SetAfterPickup();

};