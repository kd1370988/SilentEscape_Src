#pragma once
#include <xaudio2.h>

// ==========================
// Sound class
// ==========================
class Sound
{
public:

	Sound() = default;
	~Sound() = default;

	bool LoadSound(const std::filesystem::path& filepath);

	const WAVEFORMATEX* GetFormat()		const { return &m_wfx; }
	const uint8_t*		GetAudioData()	const { return m_audioData.data(); }
	uint32_t			GetAudioBytes() const { return static_cast<uint32_t>(m_audioData.size()); }

private:

	bool LoadWAV(const std::filesystem::path& filepath);
	bool LoadMP3(const std::filesystem::path& filepath);
	bool LoadOGG(const std::filesystem::path& filepath);

	WAVEFORMATEX m_wfx{};
	std::vector<uint8_t> m_audioData;
};