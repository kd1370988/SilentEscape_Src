#pragma once


// ==========================
// Cursor Class
// ==========================
class Cursor :public GameObject
{
public:

	GENERATE_CLASS_TYPE(Cursor);

	Cursor();
	~Cursor();

	void CollectResources(ResourceCollector& collector) override;
	void Init() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;
	void Submit() override;
	void Finalize() override;

private:

	std::shared_ptr<Engine::GraphicResource::Texture> m_spTexture = nullptr;

};