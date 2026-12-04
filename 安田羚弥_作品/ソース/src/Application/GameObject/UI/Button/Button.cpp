#include "Button.h"

REGISTER_GAMEOBJECT(Button);

Button::Button()
{}

Button::~Button()
{}

void Button::CollectResources(ResourceCollector& collector)
{
	collector.AddTexture(m_defaultTextureFilePath);
	collector.AddTexture(m_hoveredTextureFilePath);
}

void Button::Init()
{
	m_queueType = Render::QueueType::UI;
	m_spDefaultTexture = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture(m_defaultTextureFilePath, false);
	m_spHoveredTexture = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture(m_hoveredTextureFilePath, false);
}

void Button::PreUpdate()
{}

void Button::Update()
{
	UpdateButton();

	if (m_isClicked && !m_isFlashPlaying && !m_pendingClick)
	{
		StartClickFlash();
		m_pendingClick = true;
	}

	if (m_isFlashPlaying)
	{
		m_clickFlashTimer += Engine::Core::Time::GetInstance().GetDeltaTime();

		const float t = std::clamp(m_clickFlashTimer / m_clickFlashDuration, 0.0f, 1.0f);

		m_clickFlashStrength = (1.0f - t) * (0.5f + 0.5f * std::sin(t * DirectX::XM_2PI * 2.0f));

		if (t >= 1.0f)
		{
			m_isFlashPlaying = false;
			m_clickFlashStrength = 0.0f;
		}
	}

	if (m_pendingClick && !m_isFlashPlaying)
	{
		m_pendingClick = false;

		switch (m_buttonType)
		{
		case Button::ButtonType::None:
			break;
		case Button::ButtonType::Start:
			App::GetInstance().GetSceneManager().StartLoadingScene(SceneManager::SceneType::Game);
			break;
		case Button::ButtonType::Quit:
			PostQuitMessage(0);
			break;
		case Button::ButtonType::Retry:
			App::GetInstance().GetSceneManager().StartLoadingScene(SceneManager::SceneType::Game);
			break;
		case Button::ButtonType::Title:
			App::GetInstance().GetSceneManager().StartLoadingScene(SceneManager::SceneType::Title);
			break;
		case Button::ButtonType::Continue:
			break;
		default:
			break;
		}
	}
}

void Button::PostUpdate()
{}

void Button::Submit()
{
	if (!m_isActive) return;
	GameObject::Submit();

	if (!m_spDefaultTexture || !m_spHoveredTexture) return;

	auto& renderer = App::GetInstance().GetRenderer();

	auto spTexture = m_isHovered ? m_spHoveredTexture : m_spDefaultTexture;

	DirectX::SimpleMath::Color color = m_isHovered ? m_hoveredTextureColor : m_defaultTextureColor;

	if (!spTexture) return;

	const DirectX::SimpleMath::Color flashColor(
		0.0f, 0.0f, 0.0f, color.w);

	color = DirectX::SimpleMath::Color::Lerp(
		color,
		flashColor,
		m_clickFlashStrength
	);

	spTexture->SubmitTexture(&renderer, m_transform.Pos.x, m_transform.Pos.y, m_transform.Scale.x, m_transform.Scale.y, color);
}

void Button::Finalize()
{}

void Button::DrawImGui()
{
	GameObject::DrawImGui();

	const char* buttonTypes[] =
	{
		"None",
		"Start",
		"Quit",
		"Retry",
		"Title",
		"Continue"
	};

	int currentType = static_cast<int>(m_buttonType);

	if (ImGui::Combo("Button Type",&currentType,buttonTypes,IM_ARRAYSIZE(buttonTypes)))
	{
		m_buttonType = static_cast<ButtonType>(currentType);
	}

	ImGui::DragFloat2("Collision Size", &m_collSize.x, 1.0f);

	ImGui::Separator();

	ImGui::ColorEdit4("DefaultTextureColor", &m_defaultTextureColor.x);

	ImGui::Text(m_defaultTextureFilePath.c_str());

	if (ImGui::Button("Select Default Texture File..."))
	{
		std::string targetPath = m_defaultTextureFilePath;

		if (Window::OpenFileDialog(targetPath, "Open Texture", Engine::Config::Filter::Texture))
		{
			m_defaultTextureFilePath = targetPath;
			m_spDefaultTexture = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture(m_defaultTextureFilePath, false);
		}
	}

	ImGui::Separator();

	ImGui::ColorEdit4("HoveredTextureColor", &m_hoveredTextureColor.x);

	ImGui::Text(m_hoveredTextureFilePath.c_str());

	if (ImGui::Button("Select Hovered Texture File..."))
	{
		std::string targetPath = m_hoveredTextureFilePath;

		if (Window::OpenFileDialog(targetPath, "Open Texture", Engine::Config::Filter::Texture))
		{
			m_hoveredTextureFilePath = targetPath;
			m_spHoveredTexture = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture(m_hoveredTextureFilePath, false);
		}
	}
}

void Button::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("ButtonType")) m_buttonType = jsonObj["ButtonType"];

	if (jsonObj.contains("CollSize"))
	{
		auto col = jsonObj["CollSize"];
		m_collSize = { col[0], col[1] };
	}

	if (jsonObj.contains("DefaultTextureFilePath"))
	{
		m_defaultTextureFilePath = jsonObj["DefaultTextureFilePath"].get<std::string>();
	}
	if (jsonObj.contains("DefaultTextureColor"))
	{
		auto c = jsonObj["DefaultTextureColor"];
		m_defaultTextureColor = DirectX::SimpleMath::Color(c[0], c[1], c[2], c[3]);
	}

	if (jsonObj.contains("HoveredTextureFilePath"))
	{
		m_hoveredTextureFilePath = jsonObj["HoveredTextureFilePath"].get<std::string>();
	}
	if (jsonObj.contains("HoveredTextureColor"))
	{
		auto c = jsonObj["HoveredTextureColor"];
		m_hoveredTextureColor = DirectX::SimpleMath::Color(c[0], c[1], c[2], c[3]);
	}
}

void Button::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["DefaultTextureFilePath"]	= m_defaultTextureFilePath;
	outJson["DefaultTextureColor"]		= { m_defaultTextureColor.x,m_defaultTextureColor.y,m_defaultTextureColor.z,m_defaultTextureColor.w };
	outJson["HoveredTextureFilePath"]  = m_hoveredTextureFilePath;
	outJson["HoveredTextureColor"]		= { m_hoveredTextureColor.x,m_hoveredTextureColor.y,m_hoveredTextureColor.z,m_hoveredTextureColor.w };

	outJson["ButtonType"] = m_buttonType;
	outJson["CollSize"] = { m_collSize.x,m_collSize.y };
}

void Button::UpdateButton()
{
	auto& mouseTracker = Engine::Core::InputManager::GetInstance().GetMouseTracker();
	auto& mouseState   = Engine::Core::InputManager::GetInstance().GetMouseState();

	float mousePosX = static_cast<float>(mouseState.x);
	float mousePosY = static_cast<float>(mouseState.y);

	const auto& pos = GetPos();

	const float left	= pos.x;
	const float right	= pos.x + m_collSize.x;
	const float top		= pos.y;
	const float bottom	= pos.y + m_collSize.y;

	m_isHovered = (mousePosX >= left && mousePosX <= right && mousePosY >= top && mousePosY <= bottom);

	m_isPressed = m_isHovered && mouseState.leftButton;

	m_isClicked = m_isHovered && mouseTracker.leftButton == DirectX::Mouse::ButtonStateTracker::PRESSED;
}

void Button::StartClickFlash()
{
	m_clickFlashTimer = 0.0f;
	m_clickFlashStrength = 0.0f;
	m_isFlashPlaying = true;
}
