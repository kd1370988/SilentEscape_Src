#pragma once

#include <xaudio2.h>
#include <x3daudio.h>

#pragma comment(lib,"xaudio2.lib")

class Sound;

// ==========================
// AudioEngine class
// ==========================
class AudioEngine
{
public:

	AudioEngine() = default;
	~AudioEngine();

	// 初期化
	bool Init();

	// 終了
	void Term();

	// XAudio2取得
	IXAudio2* GetXAudio2() const { return m_pXAudio2.Get(); }

	// マスターボイス取得
	IXAudio2MasteringVoice* GetMasterVoice() const
	{
		return m_pMasterVoice;
	}

	// ======================
	// 3Dオーディオ
	// ======================

	// インスタンスとリスナー
	const X3DAUDIO_HANDLE& GetX3DInstance() const { return m_x3dInstance; }
	const X3DAUDIO_LISTENER& GetListener()  const { return m_listener; }

	// リスナーの座標を更新
	void SetListenerPosition(const DirectX::SimpleMath::Vector3& pos);

	// リスナーの向きを更新
	void SetListenerOrientation(const DirectX::SimpleMath::Quaternion& rot);

	// 直接音が遮られているかどうか
	bool IsDirectSoundBlocked(const DirectX::SimpleMath::Vector3& sourcePos, const DirectX::SimpleMath::Vector3& listenerPos);

	// 反射音
	void PlayerReflectionSound(const std::shared_ptr<Sound>& sound, float volume, float delay, const DirectX::SimpleMath::Vector3& pos);
	void StopAllReflectionSounds();

	// 更新
	void Update();

private:

	struct ReflectionVoice
	{
		IXAudio2SourceVoice* pVoice = nullptr;
		std::shared_ptr<Sound> sound;

		DirectX::SimpleMath::Vector3 pos = DirectX::SimpleMath::Vector3::Zero;

		std::vector<FLOAT32> outputMatrix;

		uint32_t inputChannels  = 1;
		uint32_t outputChannels = 2;

		float volume = 0.0f;
		float delay  = 0.0f;

		bool pending = false;
	};

	void UpdateReflectionVoice3D(ReflectionVoice& reflection);
	void DestroyReflectionVoice(ReflectionVoice& reflection);

	static constexpr uint32_t MAX_REFLECTION_VOICES = 16;

	// XAudio2本体
	ComPtr<IXAudio2> m_pXAudio2;

	// マスターボイス：最終出力先・全体の音量
	IXAudio2MasteringVoice* m_pMasterVoice = nullptr;

	// X3DAudioシステム本体
	X3DAUDIO_HANDLE m_x3dInstance{};

	// リスナー
	X3DAUDIO_LISTENER m_listener{};

	std::vector<ReflectionVoice> m_reflectionVoices;
};