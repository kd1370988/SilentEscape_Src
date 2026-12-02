#include "SoundManager.h"

std::shared_ptr<Sound> SoundManager::LoadSound(const std::filesystem::path& filepath)
{
	auto it = m_soundCache.find(filepath);
	if (it != m_soundCache.end())
	{
		return it->second;
	}

	auto newSound = std::make_shared<Sound>();
	if (newSound->LoadSound(filepath))
	{
		m_soundCache[filepath] = newSound;
		return newSound;
	}

	assert(false && "Failed to load sound");
	return nullptr;
}

void SoundManager::SetSound(const std::filesystem::path& filepath, std::shared_ptr<Sound> sound)
{
	m_soundCache[filepath] = sound;
}

std::shared_ptr<Sound> SoundManager::GetSound(const std::filesystem::path& filepath)
{
	auto it = m_soundCache.find(filepath);
	if (it != m_soundCache.end())
	{
		return it->second;
	}

	return nullptr;
}

void SoundManager::Term()
{
	m_soundCache.clear();
}

void SoundManager::Update()
{
	auto& render = App::GetInstance().GetRenderer();

	for (const auto& event : m_soundEvents)
	{
		// ゲームAIに必要な音だけ
		if (event.Type == AudioSource::SoundType::BGM) continue;
		if (event.Type == AudioSource::SoundType::UI ) continue;

		render.SubmitAudioObject(
			event.Position,
			event.Volume,
			event.Direction,
			event.ConeAngle,
			DirectX::SimpleMath::Color(1, 1, 1, 1),
			event.Sound);
	}

	m_soundEvents.clear();
}
