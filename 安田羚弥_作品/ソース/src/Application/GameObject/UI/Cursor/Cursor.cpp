#include "Cursor.h"

REGISTER_GAMEOBJECT(Cursor)

Cursor::Cursor()
{}

Cursor::~Cursor()
{}

void Cursor::CollectResources(ResourceCollector& collector)
{
	collector.AddTexture("Assets/Textures/UI/Cursor.dds");
}

void Cursor::Init()
{
	m_spTexture = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture("Assets/Textures/UI/Cursor.dds", false);
	m_queueType = Render::QueueType::UI;
}

void Cursor::PreUpdate()
{}

void Cursor::Update()
{}

void Cursor::PostUpdate()
{}

void Cursor::Submit()
{
	if (!m_spTexture || !m_isActive) return;
	GameObject::Submit();
	auto& renderer  = App::GetInstance().GetRenderer();
	float mousePosX = static_cast<float>(Engine::Core::InputManager::GetInstance().GetMouseState().x);
	float mousePosY = static_cast<float>(Engine::Core::InputManager::GetInstance().GetMouseState().y);
	m_spTexture->SubmitTexture(&renderer, mousePosX, mousePosY, 1.0f, 1.0f, { 0.1f,0.8f,0.1f,1 });
}

void Cursor::Finalize()
{}
