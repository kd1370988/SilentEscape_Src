#pragma once
#include "Sound.h"
#include "../../Audio/AudioSource/AudioSource.h"

// ==========================
// SoundManager class
// ==========================
class SoundManager
{
public:

	struct SoundEvent
	{
		DirectX::SimpleMath::Vector3 Position;
		DirectX::SimpleMath::Vector3 Direction;

		float Volume	= 1.0f;
		float ConeAngle = 360.0f;

		AudioSource::SoundType Type  = AudioSource::SoundType::None;
		std::shared_ptr<Sound> Sound = nullptr;
	};

	SoundManager() = default;
	~SoundManager()
	{
		Term();
	}

	std::shared_ptr<Sound> LoadSound(const std::filesystem::path& filepath);

	void SetSound(const std::filesystem::path& filepath, std::shared_ptr<Sound> sound);

	std::shared_ptr<Sound> GetSound(const std::filesystem::path& filepath);

	void Term();

	size_t GetSoundSize()
	{
		return m_soundCache.size();
	}

	void AddSoundEvent(const DirectX::SimpleMath::Vector3& position, float volume, const DirectX::SimpleMath::Vector3& direction, float coneAngle, AudioSource::SoundType type, const std::shared_ptr<Sound>& sound)
	{
		m_soundEvents.push_back({ position,direction,volume*100.0f,coneAngle,type,sound });
	}

	void Update();

private:

	std::unordered_map<std::filesystem::path, std::shared_ptr<Sound>> m_soundCache;

	std::vector<SoundEvent> m_soundEvents;

};
