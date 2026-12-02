#include "AudioSource.h"

AudioSource::~AudioSource()
{
	Term();
}

bool AudioSource::Init(const std::filesystem::path& filepath)
{
	// オーディオエンジンを取得
	auto pXAudio2 = App::GetInstance().GetAudioEngine().GetXAudio2();

	if (!pXAudio2)
	{
		return false;
	}

	Term();

	m_spSound = App::GetInstance().GetResourceManager().GetSoundManager().LoadSound(filepath);

	if (!m_spSound)
	{
		return false;
	}

	auto hr = pXAudio2->CreateSourceVoice(&m_pSourceVoice, m_spSound->GetFormat(),XAUDIO2_VOICE_USEFILTER);
	if (FAILED(hr))
	{
		return false;
	}

	// 3Dオーディオ
	m_inputChannels = m_spSound->GetFormat()->nChannels;

	// チャンネル数を調べる
	auto pMasterVoice = App::GetInstance().GetAudioEngine().GetMasterVoice();
	if (pMasterVoice)
	{
		XAUDIO2_VOICE_DETAILS details;
		pMasterVoice->GetVoiceDetails(&details);
		m_outputChannels = details.InputChannels;
	}
	else
	{
		m_outputChannels = 2;	// 出力はステレオ固定
	}

	m_outputMatrix.resize(m_inputChannels * m_outputChannels);

	return true;
}

void AudioSource::Term()
{
	if (m_pSourceVoice)
	{
		m_pSourceVoice->Stop(0);
		m_pSourceVoice->DestroyVoice();
		m_pSourceVoice = nullptr;
	}

	m_spSound.reset();
}

void AudioSource::Play(bool isLoop, SoundType soundType)
{
	if (!m_pSourceVoice || !m_spSound) return;

	// 再生中の場合は一度止めてたまってる波形データをクリア
	m_pSourceVoice->Stop(0);
	m_pSourceVoice->FlushSourceBuffers();

	// 流し込む波形データの設定
	XAUDIO2_BUFFER buffer = {};
	buffer.pAudioData = m_spSound->GetAudioData();
	buffer.AudioBytes = m_spSound->GetAudioBytes();
	buffer.Flags = XAUDIO2_END_OF_STREAM;

	if (isLoop)
	{
		buffer.LoopCount = XAUDIO2_LOOP_INFINITE;
	}

	// ボイスにバッファを送信して再生開始
	m_pSourceVoice->SubmitSourceBuffer(&buffer);
	m_pSourceVoice->Start(0);

	m_soundEventTimer = 0.0f;

	m_soundType = soundType;

	EmitSoundEvent();
}

void AudioSource::Stop()
{
	if (m_pSourceVoice)
	{
		// 停止
		m_pSourceVoice->Stop(0);
	}

	m_soundEventTimer = 0.0f;
}

void AudioSource::SetVolume(float volume, float hearingVolume)
{
	m_volume		= volume;
	m_hearingVolume = hearingVolume;
	if (!m_pSourceVoice) return;
	
	// 0.0f：無音 1.0f：元の音量 1.0～：増幅 
	m_pSourceVoice->SetVolume(m_isDirectSoundBlocked ? 0.0f :  m_volume);
}

void AudioSource::SetPitch(float ratio)
{
	if (m_pSourceVoice)
	{
		// 0.5：１オクターブ下（半分の速度） 1.0：元のピッチ（等倍） 2.0：１オクターブ上（２倍速）
		m_pSourceVoice->SetFrequencyRatio(ratio);
	}
}

void AudioSource::Update3D
(
	const DirectX::SimpleMath::Vector3& position,
	const DirectX::SimpleMath::Vector3& direction,
	float angleDeg
)
{
	if (!m_pSourceVoice || !m_spSound) return;

	m_position	= position;
	m_direction = direction;
	m_coneAngle = angleDeg;

	m_soundEventTimer += Engine::Core::Time::GetInstance().GetDeltaTime();

	if (m_soundEventTimer >= SOUND_EVENT_INTERVAL)
	{
		m_soundEventTimer = 0.0f;
		EmitSoundEvent();
	}

	// エンジンから3D計算に必要な情報を取得
	auto& audioEngine = App::GetInstance().GetAudioEngine();
	const X3DAUDIO_HANDLE&   x3dInstance = audioEngine.GetX3DInstance();
	const X3DAUDIO_LISTENER& listener	 = audioEngine.GetListener();

	const DirectX::SimpleMath::Vector3 listenerPos = { listener.Position.x,listener.Position.y, listener.Position.z };

	m_isDirectSoundBlocked = audioEngine.IsDirectSoundBlocked(m_position, listenerPos);

	const float directVolume = m_isDirectSoundBlocked ? 0.0f : m_volume;

	m_pSourceVoice->SetVolume(directVolume);

	// エミッター設定
	X3DAUDIO_EMITTER emitter = {};
	emitter.ChannelCount		= m_inputChannels;
	emitter.CurveDistanceScaler = 1.0f;
	emitter.Position			= position;

	X3DAUDIO_CONE cone = {};

	if (angleDeg < 360.0f && direction != DirectX::SimpleMath::Vector3::Zero)
	{

		float angleRad = DirectX::XMConvertToRadians(angleDeg);

		cone.InnerAngle = angleRad * 0.5f;
		cone.OuterAngle = angleRad;

		cone.OuterVolume = 0.2f;
		cone.OuterLPF	 = 0.5f;

		cone.InnerVolume = 1.0f;
		cone.InnerLPF	 = 1.0f;
		cone.InnerReverb = 1.0f;

		cone.OuterReverb = 1.0f;

		DirectX::SimpleMath::Vector3 front = direction;
		front.Normalize();

		emitter.OrientFront = front;
		emitter.pCone		= &cone;

		DirectX::SimpleMath::Vector3	up = DirectX::SimpleMath::Vector3::Up;
		if (fabs(front.Dot(up)) > 0.99f)up = DirectX::SimpleMath::Vector3::Forward;

		DirectX::SimpleMath::Vector3 right		= up.Cross(front);
		DirectX::SimpleMath::Vector3 actualUp	= front.Cross(right);
		actualUp.Normalize();
		emitter.OrientTop = actualUp;
	}
	else
	{
		emitter.OrientFront = { 0.0f,0.0f,1.0f };
		emitter.OrientTop	= { 0.0f,1.0f,0.0f };
		emitter.pCone		= nullptr;
	}

	emitter.Velocity = { 0.0f,0.0f,0.0f };

	float azimuths[2] = { X3DAUDIO_2PI - X3DAUDIO_PI / 6.0f,X3DAUDIO_PI / 6.0f };
	if (m_inputChannels == 2)
	{
		emitter.pChannelAzimuths = azimuths;
	}
	else
	{
		emitter.pChannelAzimuths = nullptr;
	}

	// 計算結果を受け取る構造体の設定
	X3DAUDIO_DSP_SETTINGS dspSettings = {};
	dspSettings.SrcChannelCount		= m_inputChannels;
	dspSettings.DstChannelCount		= m_outputChannels;
	dspSettings.pMatrixCoefficients = m_outputMatrix.data();
	dspSettings.pDelayTimes			= nullptr;

	DWORD flags = X3DAUDIO_CALCULATE_MATRIX | X3DAUDIO_CALCULATE_LPF_DIRECT;

	// X3DAudio を使って3D空間計算
	X3DAudioCalculate(x3dInstance, &listener, &emitter, flags, &dspSettings);

	// 計算結果をXAudio2のボイスに適用
	m_pSourceVoice->SetOutputMatrix(
		nullptr,
		m_inputChannels,
		m_outputChannels,
		dspSettings.pMatrixCoefficients);

	float lpfDirectCoeff = dspSettings.LPFDirectCoefficient;
	float xaudio2Freq	 = 2.0f * sinf((X3DAUDIO_PI / 6.0f) * lpfDirectCoeff);

	XAUDIO2_FILTER_PARAMETERS filter = {};
	filter.Type		 = LowPassFilter;
	filter.Frequency = xaudio2Freq;
	filter.OneOverQ  = 1.0f;

	m_pSourceVoice->SetFilterParameters(&filter);
}

void AudioSource::Disable3D()
{
	if (!m_pSourceVoice) return;

	m_pSourceVoice->SetOutputMatrix(
		nullptr,
		m_inputChannels,
		m_outputChannels,
		nullptr);

	m_pSourceVoice->SetFrequencyRatio(1.0f);

	XAUDIO2_FILTER_PARAMETERS defaultFilter = { LowPassFilter,1.0f,1.0f };
	m_pSourceVoice->SetFilterParameters(&defaultFilter);
}

void AudioSource::EmitSoundEvent()
{
	switch (m_soundType)
	{
	case SoundType::Footstep:
	case SoundType::StunGrenade:
	{
		App::GetInstance().GetResourceManager().GetSoundManager().AddSoundEvent(m_position, m_hearingVolume, m_direction, m_coneAngle, m_soundType,m_spSound);
		break;
	}

	default:
		break;
	}
}
