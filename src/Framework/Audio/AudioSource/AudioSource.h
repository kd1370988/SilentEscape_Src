#pragma once
#include <xaudio2.h>
#include <x3daudio.h>

// ==========================
// AudioSource class
// ==========================
class AudioSource
{
public:

	enum class SoundType
	{
		None,		// タイプなし
		BGM,		// BGM
		UI,			// UI用
		Footstep,	// 足音
		StunGrenade,// スタングレネード
	};

	AudioSource() = default;
	~AudioSource();

	// 初期化
	bool Init(const std::filesystem::path& filepath);

	// 終了
	void Term();

	// 再生・終了
	void Play(bool isLoop = false, SoundType soundType = SoundType::None);
	void Stop();

	// 音量
	void SetVolume(float volume,float hearingVolume = 1.0f);

	// ピッチ
	void SetPitch(float ratio);

	// 3Dオーディオの更新
	void Update3D(const DirectX::SimpleMath::Vector3& position,const DirectX::SimpleMath::Vector3& direction = DirectX::SimpleMath::Vector3::Up,float angleDeg = 180.0f);

	// 3D計算解除
	void Disable3D();

	const std::shared_ptr<Sound>& GetSound() const
	{
		return m_spSound;
	}

private:

	void EmitSoundEvent();

	// サウンドイベント用インターバル
	static constexpr float SOUND_EVENT_INTERVAL = 0.3f;

	IXAudio2SourceVoice* m_pSourceVoice = nullptr;

	std::shared_ptr<Sound>	m_spSound	= nullptr;
	SoundType				m_soundType = SoundType::None;

	// 3Dオーディオ計算用
	std::vector<FLOAT32> m_outputMatrix;
	uint32_t m_inputChannels  = 1;
	uint32_t m_outputChannels = 2;

	// 3Dオーディオ用データ
	DirectX::SimpleMath::Vector3 m_position  = DirectX::SimpleMath::Vector3::Zero;
	DirectX::SimpleMath::Vector3 m_direction = DirectX::SimpleMath::Vector3::Zero;
	float						 m_volume	 = 1.0f;
	float						 m_hearingVolume = 1.0f;
	float						 m_coneAngle = 360.0f;
	bool						 m_isDirectSoundBlocked = false;

	// サウンドイベント用
	float m_soundEventTimer = 0.0f;

};