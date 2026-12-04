#pragma once

class Sprite;
class Text;

// ==========================
// LoadingUI Class
// ==========================
class LoadingUI :public GameObject
{
public:

	GENERATE_CLASS_TYPE(LoadingUI);

	LoadingUI();
	~LoadingUI();

	void CollectResources(ResourceCollector& collector) override;
	void Init() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;
	void Submit() override;
	void Finalize() override;

	void SetProgress(float progress);
	float GetProgress() const
	{
		return m_progress.load(std::memory_order_relaxed);
	}

private:

	void UpdateProgressUI();
	void UpdateLoadingText();

	std::shared_ptr<Sprite> m_spBarBackground;
	std::shared_ptr<Sprite> m_spBarFill;
	DirectX::SimpleMath::Vector3 m_barPos = { 240.0f,600.0f,0.0f };

	std::shared_ptr<Text> m_spLoadingText;
	std::shared_ptr<Text> m_spProgressText;
	float m_dotTimer = 0.0f;
	int m_dotCount = 0;

	static constexpr float DOT_INTERVAL = 0.3f;


	std::atomic<float> m_progress{ 0.0f };

	float m_displayedProgress = 0.0f;

};