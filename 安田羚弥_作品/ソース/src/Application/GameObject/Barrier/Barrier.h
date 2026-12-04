#pragma once

// ==========================
// Barrier Class
// ==========================
class Barrier : public GameObject
{
public:

	GENERATE_CLASS_TYPE(Barrier);

	Barrier();
	~Barrier();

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

	std::shared_ptr<Model> m_spModel = nullptr;

	std::string m_modelFilePath = "Assets/Models/Room/Room1.glb";
};