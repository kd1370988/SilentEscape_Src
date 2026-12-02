#pragma once

// ==========================
// CrossRoad Class
// ==========================
class CrossRoad : public GameObject
{
public:

	GENERATE_CLASS_TYPE(CrossRoad);

	CrossRoad();
	~CrossRoad();

	void CollectResources(ResourceCollector& collector) override;
	void Init() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;
	void Submit() override;
	void Finalize() override;

	void DrawImGui() override;

private:

	std::shared_ptr<Model> m_spModel = nullptr;
};