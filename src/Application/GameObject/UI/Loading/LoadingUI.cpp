#include "LoadingUI.h"
#include "../Sprite/Sprite.h"
#include "../Text/Text.h"

LoadingUI::LoadingUI()
{
	m_queueType = Render::QueueType::UI;
}

LoadingUI::~LoadingUI()
{}

void LoadingUI::CollectResources(ResourceCollector& collector)
{}

void LoadingUI::Init()
{
	// バーの設定
	m_spBarBackground = std::make_shared<Sprite>();
	m_spBarBackground->SetTexture("Assets/Textures/Load/LoadingBarBack.dds");
	m_spBarBackground->SetPos(m_barPos);
	m_spBarBackground->SetScale({ 1.0f,1.0f,1.0f });
	m_spBarBackground->Init();

	m_spBarFill = std::make_shared<Sprite>();
	m_spBarFill->SetTexture("Assets/Textures/Load/LoadingBar.dds");
	m_spBarFill->SetPos(m_barPos);
	m_spBarFill->SetScale({ 0.0f,1.0f,1.0f });
	m_spBarFill->Init();

	// ロードテキスト
	m_spLoadingText = std::make_shared<Text>();
	m_spLoadingText->SetText("Loading");
	m_spLoadingText->SetFontSize(100.0f);
	m_spLoadingText->SetPos({ 430,320,0 });
	m_spLoadingText->Init();

	m_spProgressText = std::make_shared<Text>();
	m_spProgressText->SetText("0%");
	m_spProgressText->SetFontSize(50.0f);
	m_spProgressText->SetPos({ 1050,600,0 });
	m_spProgressText->Init();

	UpdateProgressUI();
	UpdateLoadingText();
}

void LoadingUI::PreUpdate()
{}

void LoadingUI::Update()
{
	const float target = GetProgress();

	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	const float t = 1.0f - std::exp(-5.0f * deltaTime);

	m_displayedProgress += (target - m_displayedProgress) * t;

	if (target >= 1.0f && std::abs(1.0f - m_displayedProgress) < 0.001f)
	{
		m_displayedProgress = 1.0f;
	}

	UpdateProgressUI();

	UpdateLoadingText();
}

void LoadingUI::PostUpdate()
{}

void LoadingUI::Submit()
{
	if (!m_isActive) return;

	GameObject::Submit();

	if (m_spBarBackground)
	{
		m_spBarBackground->Submit();
	}
	if (m_spBarFill)
	{
		m_spBarFill->Submit();
	}
	if (m_spLoadingText)
	{
		m_spLoadingText->Submit();
	}
	if (m_spProgressText)
	{
		m_spProgressText->Submit();
	}
}

void LoadingUI::Finalize()
{
	if (m_spBarBackground)
	{
		m_spBarBackground->Finalize();
	}
	if (m_spBarFill)
	{
		m_spBarFill->Finalize();
	}
	if (m_spLoadingText)
	{
		m_spLoadingText->Finalize();
	}
	if (m_spProgressText)
	{
		m_spProgressText->Finalize();
	}

	m_spBarBackground.reset();
	m_spBarFill.reset();
	m_spLoadingText.reset();
	m_spProgressText.reset();
}

void LoadingUI::SetProgress(float progress)
{
	m_progress.store(progress, std::memory_order_relaxed);
}

void LoadingUI::UpdateProgressUI()
{
	if (!m_spBarFill || !m_spProgressText) return;

	const float progress = std::clamp(m_displayedProgress, 0.0f, 1.0f);

	m_spBarFill->SetScale({ progress,1.0f,1.0f });

	// 進捗度
	const int percentage = static_cast<int>(progress * 100.0f);

	m_spProgressText->SetText(std::to_string(percentage) + "%");
}

void LoadingUI::UpdateLoadingText()
{
	m_dotTimer += Engine::Core::Time::GetInstance().GetDeltaTime();

	if (m_dotTimer >= DOT_INTERVAL)
	{
		m_dotTimer -= DOT_INTERVAL;
		m_dotCount = (m_dotCount + 1) % 4;
	}

	std::string loadingText = "Loading";
	loadingText.append(m_dotCount, '.');

	if (m_spLoadingText)
	{
		m_spLoadingText->SetText(loadingText);
	}
}
