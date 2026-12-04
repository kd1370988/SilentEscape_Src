#include "DemoAudioObj.h"

REGISTER_GAMEOBJECT(DemoAudio);

DemoAudio::DemoAudio()
{
}

DemoAudio::~DemoAudio()
{
}

void DemoAudio::CollectResources(ResourceCollector& collector)
{
	collector.AddModel("Assets/Models/SoundObj/SoundObj.glb");
}

void DemoAudio::Init()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/SoundObj/SoundObj.glb");
}

void DemoAudio::PreUpdate()
{
}

void DemoAudio::Update()
{
	AudioObjectBase::Update();
}

void DemoAudio::PostUpdate()
{
}

void DemoAudio::Submit()
{
	auto& renderer = App::GetInstance().GetRenderer();
	if (!m_spModel)return;
	m_spModel->SubmitModel(m_worldMatrix, Render::QueueType::Opaque,m_mobility, &renderer,m_guid);
	AudioObjectBase::Submit();
}

void DemoAudio::Finalize()
{
}

void DemoAudio::DrawImGui()
{
	AudioObjectBase::DrawImGui();
}
