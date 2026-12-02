#pragma once

enum class HearingSoundType
{
	Direct,
	Reflection
};

struct HearingSound
{
	std::shared_ptr<Sound> SourceSound;

	HearingSoundType Type = HearingSoundType::Direct;

	float PerceivedVolume = 0.0f;

	DirectX::SimpleMath::Vector3 SoundPos = {};
	DirectX::SimpleMath::Vector3 HeardPos = {};

	uint32_t PathCount = 0;
	DirectX::SimpleMath::Vector3 SoundPath[8] = {};
};