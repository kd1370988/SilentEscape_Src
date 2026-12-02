#include "AudioEngine.h"

AudioEngine::~AudioEngine()
{
	Term();
}

bool AudioEngine::Init()
{
	// COMライブラリ初期化
	auto hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (FAILED(hr))
	{
		assert(false &&"Failed to initialize COM libraty");
		return false;
	}

	// XAudio2エンジン作成
	hr = XAudio2Create(&m_pXAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR);
	if (FAILED(hr))
	{
		assert(false && "Failed to create XAudio2 engine");
		CoUninitialize();
		return false;
	}

	// マスターボイス（最終出力）作成
	hr = m_pXAudio2->CreateMasteringVoice(&m_pMasterVoice);
	if (FAILED(hr))
	{
		assert(false && "Failed to create mastering voice");
		m_pXAudio2.Reset();
		CoUninitialize();
		return false;
	}

	// ======================
	// 3Dオーディオ
	// ======================
	DWORD channelMask;
	m_pMasterVoice->GetChannelMask(&channelMask);

	// マスターボイスの構成をもとに３Dオーディオを初期化
	hr = X3DAudioInitialize(channelMask, X3DAUDIO_SPEED_OF_SOUND, m_x3dInstance);
	if(FAILED(hr))
	{
		assert(false && "Faild to create X3DAudio");
		m_pXAudio2.Reset();
		CoUninitialize();
		return false;
	}

	// リスナーの初期パラメータ
	m_listener.OrientFront	= { 0.0f, 0.0f, 1.0f };
	m_listener.OrientTop	= { 0.0f, 1.0f, 0.0f };
	m_listener.Position		= { 0.0f, 0.0f, 0.0f };
	m_listener.Velocity		= { 0.0f, 0.0f, 0.0f };

	return true;
}

void AudioEngine::Term()
{
	if (m_pMasterVoice)
	{
		m_pMasterVoice->DestroyVoice();
		m_pMasterVoice = nullptr;
	}

	if (m_pXAudio2)
	{
		m_pXAudio2.Reset();
	}

	// COMライブラリ終了
	CoUninitialize();
}

void AudioEngine::SetListenerPosition(const DirectX::SimpleMath::Vector3& pos)
{
	m_listener.Position = pos;
}

void AudioEngine::SetListenerOrientation(const DirectX::SimpleMath::Quaternion& rot)
{
	// クォータニオンを使って回転
	DirectX::SimpleMath::Vector3 rotatedFront = DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::UnitZ, rot);
	DirectX::SimpleMath::Vector3 rotatedTop   = DirectX::SimpleMath::Vector3::Transform(DirectX::SimpleMath::Vector3::UnitY, rot);

	// 計算結果を設定
	m_listener.OrientFront	= rotatedFront;
	m_listener.OrientTop	= rotatedTop;
}

bool AudioEngine::IsDirectSoundBlocked(const DirectX::SimpleMath::Vector3& sourcePos, const DirectX::SimpleMath::Vector3& listenerPos)
{
	DirectX::SimpleMath::Vector3 dir = listenerPos - sourcePos;

	float distance = dir.Length();

	if (distance <= 0.001f) return false;

	dir.Normalize();

	auto hit = App::GetInstance().GetSceneManager().GetCollisionManager().Raycast(sourcePos, dir, distance, Engine::Collision::Layer::Ground);

	return hit.IsHit;
}

void AudioEngine::PlayerReflectionSound(const std::shared_ptr<Sound>& sound, float volume, float delay, const DirectX::SimpleMath::Vector3& pos)
{
	if (!m_pXAudio2 || !sound) return;

	if (volume <= 0.0f) return;

	// 完了済みのVoiceを掃除
	for (auto it = m_reflectionVoices.begin(); it != m_reflectionVoices.end();)
	{
		XAUDIO2_VOICE_STATE state{};

		if (it->pVoice)
		{
			it->pVoice->GetState(&state);

			if (!it->pending && state.BuffersQueued == 0)
			{
				DestroyReflectionVoice(*it);
				it = m_reflectionVoices.erase(it);
				continue;
			}
		}

		it++;
	}

	// 最大数
	if (m_reflectionVoices.size() >= MAX_REFLECTION_VOICES) return;

	ReflectionVoice reflection;

	auto* format = sound->GetFormat();

	if (!format) return;

	auto hr = m_pXAudio2->CreateSourceVoice(
		&reflection.pVoice,
		format,
		XAUDIO2_VOICE_USEFILTER);
	if (FAILED(hr)) return;

	reflection.sound	= sound;
	reflection.pos		= pos;
	reflection.volume	= volume * 0.35f;
	reflection.delay	= std::max(0.0f, delay);
	reflection.pending	= true;

	reflection.inputChannels = format->nChannels;

	if (m_pMasterVoice)
	{
		XAUDIO2_VOICE_DETAILS details{};
		m_pMasterVoice->GetVoiceDetails(&details);

		reflection.outputChannels = details.InputChannels;
	}
	else
	{
		reflection.outputChannels = 2;
	}

	reflection.outputMatrix.resize(reflection.inputChannels * reflection.outputChannels);

	// PCMデータ
	XAUDIO2_BUFFER buffer{};

	buffer.pAudioData	= sound->GetAudioData();
	buffer.AudioBytes	= sound->GetAudioBytes();
	buffer.Flags		= XAUDIO2_END_OF_STREAM;

	hr = reflection.pVoice->SubmitSourceBuffer(&buffer);

	if (FAILED(hr))
	{
		DestroyReflectionVoice(reflection);
		return;
	}

	m_reflectionVoices.push_back(std::move(reflection));
}

void AudioEngine::StopAllReflectionSounds()
{
	for (auto& reflection : m_reflectionVoices)
	{
		DestroyReflectionVoice(reflection);
	}
	m_reflectionVoices.clear();
}

void AudioEngine::Update()
{
	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	for (auto it = m_reflectionVoices.begin(); it != m_reflectionVoices.end();)
	{
		auto& reflection = *it;

		// 遅延中
		if (reflection.pending)
		{
			reflection.delay -= deltaTime;

			if (reflection.delay <= 0.0f)
			{
				reflection.pVoice->Start(0);
				reflection.pending = false;
			}
		}

		// 3D位置更新
		UpdateReflectionVoice3D(reflection);

		// 再生終了確認
		XAUDIO2_VOICE_STATE state{};
		reflection.pVoice->GetState(&state);

		if (!reflection.pending && state.BuffersQueued == 0)
		{
			DestroyReflectionVoice(reflection);

			it = m_reflectionVoices.erase(it);
			continue;
		}

		++it;
	}
}

void AudioEngine::UpdateReflectionVoice3D(ReflectionVoice& reflection)
{
	if (!reflection.pVoice) return;

	const X3DAUDIO_LISTENER& listener = m_listener;

	X3DAUDIO_EMITTER emitter{};

	emitter.ChannelCount		= reflection.inputChannels;
	emitter.CurveDistanceScaler = 1.0f;
	emitter.Position.x			= reflection.pos.x;
	emitter.Position.y			= reflection.pos.y;
	emitter.Position.z			= reflection.pos.z;
	emitter.OrientFront			= { 0.0f,0.0f,1.0f };
	emitter.OrientTop			= { 0.0f,1.0f,0.0f };
	emitter.Velocity			= { 0.0f,0.0f,0.0f };

	float azimuths[2] =
	{
		X3DAUDIO_2PI - X3DAUDIO_PI / 6.0f,
		X3DAUDIO_PI / 6.0f
	};

	if (reflection.inputChannels == 2)
	{
		emitter.pChannelAzimuths = azimuths;
	}
	else
	{
		emitter.pChannelAzimuths = nullptr;
	}

	X3DAUDIO_DSP_SETTINGS dspSettings{};
	dspSettings.SrcChannelCount		= reflection.inputChannels;
	dspSettings.DstChannelCount		= reflection.outputChannels;
	dspSettings.pMatrixCoefficients = reflection.outputMatrix.data();
	dspSettings.pDelayTimes			= nullptr;

	DWORD flags = X3DAUDIO_CALCULATE_MATRIX | X3DAUDIO_CALCULATE_LPF_DIRECT;

	X3DAudioCalculate(
		m_x3dInstance,
		&listener,
		&emitter,
		flags,
		&dspSettings);

	reflection.pVoice->SetOutputMatrix(
		nullptr,
		reflection.inputChannels,
		reflection.outputChannels,
		dspSettings.pMatrixCoefficients);

	float lpfDirectCoeff = dspSettings.LPFDirectCoefficient;

	float xaudio2Freq = 2.0f * sinf((X3DAUDIO_PI / 6.0f) * lpfDirectCoeff);

	XAUDIO2_FILTER_PARAMETERS filter{};

	filter.Type			= LowPassFilter;
	filter.Frequency	= xaudio2Freq;
	filter.OneOverQ		= 1.0f;

	reflection.pVoice->SetFilterParameters(&filter);

	reflection.pVoice->SetVolume(reflection.volume);
}

void AudioEngine::DestroyReflectionVoice(ReflectionVoice & reflection)
{
	if (reflection.pVoice)
	{
		reflection.pVoice->Stop(0);
		reflection.pVoice->FlushSourceBuffers();
		reflection.pVoice->DestroyVoice();

		reflection.pVoice = nullptr;
	}

	reflection.sound.reset();
	reflection.outputMatrix.clear();
}
