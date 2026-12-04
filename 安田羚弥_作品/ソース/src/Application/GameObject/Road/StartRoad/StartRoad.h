#pragma once

// ==========================
// StartRoad Class
// ==========================
class StartRoad : public GameObject
{
public:

	GENERATE_CLASS_TYPE(StartRoad);

	StartRoad();
	~StartRoad();

	void CollectResources(ResourceCollector& collector) override;
	void Init() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;
	void Submit() override;
	void Finalize() override;

	void DrawImGui() override;

	void OnTriggerEnter(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override;

private:

	std::shared_ptr<Model> m_spModel = nullptr;
};