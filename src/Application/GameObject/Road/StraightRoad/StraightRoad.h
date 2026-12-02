#pragma once

// ==========================
// StraightRoad Class
// ==========================
class StraightRoad : public GameObject
{
public:

	GENERATE_CLASS_TYPE(StraightRoad);

	StraightRoad();
	~StraightRoad();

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