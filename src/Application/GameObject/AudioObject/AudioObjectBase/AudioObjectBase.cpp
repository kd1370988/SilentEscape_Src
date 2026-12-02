#include "AudioObjectBase.h"
#include "../../../../Framework/Audio/AudioSource/AudioSource.h"

AudioObjectBase::AudioObjectBase()
{
}

AudioObjectBase::~AudioObjectBase()
{
	m_audioParamsMap.clear();
	m_audioPlayers.clear();
}

void AudioObjectBase::Init()
{
}

void AudioObjectBase::PreUpdate()
{
}

void AudioObjectBase::Update()
{
	if (m_audioPlayers.empty() || !m_isActive)
	{
		return;
	}

	for (auto& [name, source] : m_audioPlayers)
	{
		if (source)
		{
			if (m_audioParamsMap[name].Is3D)
			{
				auto params = m_audioParamsMap[name];
				DirectX::SimpleMath::Vector3 worldDirection = DirectX::SimpleMath::Vector3::TransformNormal(params.Direction, m_worldMatrix);
				worldDirection.Normalize();
				source->Update3D(m_transform.Pos + m_audioPosOffset, worldDirection,params.Angle);
			}
		}
	}
}

void AudioObjectBase::PostUpdate()
{
}

void AudioObjectBase::Submit()
{
	if (!m_isActive) return;

	GameObject::Submit();

	if(m_isDrawRay)
	{
		auto params = m_audioParamsMap[m_selectedKey];

		auto it = m_audioPlayers.find(m_selectedKey);
		if (it == m_audioPlayers.end()) return;

		auto& audioSource = it->second;
		if (!audioSource) return;

		auto sound = audioSource->GetSound();
		if (!sound) return;

		App::GetInstance().GetRenderer().SubmitAudioObject(m_transform.Pos + m_audioPosOffset, params.Volume * 100, params.Direction, params.Angle, params.Color,sound);
	}
}

void AudioObjectBase::Finalize()
{
	for (auto& [name, player] : m_audioPlayers)
	{
		if (player)
		{
			player->Stop();
		}
	}

	// マップのクリア
	m_audioPlayers.clear();
	m_audioParamsMap.clear();
}

void AudioObjectBase::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("AudioParamsMap") && jsonObj["AudioParamsMap"].is_object())
	{
		m_audioPlayers.clear();
		m_audioParamsMap.clear();

		const auto& audioMapJson = jsonObj["AudioParamsMap"];

		for (auto it = audioMapJson.begin(); it != audioMapJson.end(); ++it)
		{
			std::string soundName = it.key();
			const auto& paramJson = it.value();

			AudioParams params = {};

			if (paramJson.contains("Filepath"))		params.Filepath		= paramJson["Filepath"];
			if (paramJson.contains("Volume"))		params.Volume		= paramJson["Volume"];
			if (paramJson.contains("Pitch"))		params.Pitch		= paramJson["Pitch"];
			if (paramJson.contains("IsLooping"))	params.IsLooping	= paramJson["IsLooping"];
			if (paramJson.contains("Is3D"))			params.Is3D			= paramJson["Is3D"];
			if (paramJson.contains("PlayOnAwake"))	params.PlayOnAwake	= paramJson["PlayOnAwake"];

			if (paramJson.contains("Direction"))
			{
				params.Direction = { paramJson["Direction"][0], paramJson["Direction"][1], paramJson["Direction"][2] };
			}
			if (paramJson.contains("Angle")) params.Angle = paramJson["Angle"];
			if (paramJson.contains("Color"))
			{
				params.Color = { paramJson["Color"][0], paramJson["Color"][1], paramJson["Color"][2], paramJson["Color"][3] };
			}

			if (!params.Filepath.empty())
			{
				auto newPlayer = std::make_unique<AudioSource>();
				if (newPlayer->Init(params.Filepath))
				{
					m_audioPlayers[soundName] = std::move(newPlayer);
					m_audioParamsMap[soundName] = params;
				}
			}
		}
	}

	// 自動再生のサウンドを鳴らす
	for (const auto& [soundName, params] : m_audioParamsMap)
	{
		if (params.PlayOnAwake)
		{
			Play(soundName);
		}
	}
}

void AudioObjectBase::Serialize(nlohmann::json& outJson) const
{
	GameObject::Serialize(outJson);

	nlohmann::json audioMapJson = nlohmann::json::object();

	for (const auto& [soundName, params] : m_audioParamsMap)
	{
		nlohmann::json paramJson;
		paramJson["Filepath"]	 = params.Filepath;
		paramJson["Volume"]		 = params.Volume;
		paramJson["Pitch"]		 = params.Pitch;
		paramJson["IsLooping"]	 = params.IsLooping;
		paramJson["Is3D"]		 = params.Is3D;
		paramJson["PlayOnAwake"] = params.PlayOnAwake;

		paramJson["Direction"]	= { params.Direction.x,params.Direction.y,params.Direction.z };
		paramJson["Angle"]		= params.Angle;
		paramJson["Color"]		= { params.Color[0],params.Color[1],params.Color[2],params.Color[3] };

		audioMapJson[soundName] = paramJson;
	}

	outJson["AudioParamsMap"] = audioMapJson;
}

void AudioObjectBase::DrawImGui()
{
	GameObject::DrawImGui();

	ImGui::Spacing();
	ImGui::TextColored(ImVec4(0.3f, 0.75f, 1.0f, 1.0f), "--- Audio Source ---");

	// 新しいサウンドを読み込む
	ImGui::Text("Add New Sound");

	// サウンド名とファイルパスを指定
	ImGui::InputText("Sound Key Name", m_newSoundName, IM_ARRAYSIZE(m_newSoundName));
	ImGui::InputText("File Path", m_newFilePath, IM_ARRAYSIZE(m_newFilePath));

	// ファイルパスをダイアログから選択して取得
	if (ImGui::Button("Select Sound File..."))
	{
		std::string targetPath = m_newFilePath;

		// ダイアログを開く
		if (Window::OpenFileDialog(targetPath, "Open Audio File", Engine::Config::Filter::Audio))
		{
			strncpy_s(m_newFilePath, targetPath.c_str(), _TRUNCATE);

			if (strlen(m_newSoundName) == 0)
			{
				std::filesystem::path p(targetPath);
				std::string stem = p.stem().string();
				strncpy_s(m_newSoundName, stem.c_str(), _TRUNCATE);
			}
		}
	}

	// サウンドをマップに登録
	if (ImGui::Button("Add Sound Asset"))
	{
		if (strlen(m_newSoundName) > 0 && strlen(m_newFilePath) > 0)
		{
			if (!m_audioParamsMap.contains(m_newSoundName))
			{
				AddSound(m_newSoundName, m_newFilePath);

				memset(m_newSoundName, 0, sizeof(m_newSoundName));
			}
		}
	}

	// マップが空の場合テキストを表示
	if (m_audioParamsMap.empty())
	{
		ImGui::Text("No sounds registered.");
		return;
	}

	// 選択中のサウンド名を保持
	if(m_selectedKey.empty() || !m_audioParamsMap.contains(m_selectedKey))
	{
		m_selectedKey = m_audioParamsMap.begin()->first;
	}

	// いじるサウンドデータを選択
	if (ImGui::BeginCombo("Select Sound", m_selectedKey.c_str()))
	{
		for (const auto& [name, params] : m_audioParamsMap)
		{
			bool isSelected = (m_selectedKey == name);
			if(ImGui::Selectable(name.c_str(),isSelected))
			{
				m_selectedKey = name;
			}

			if (isSelected)
			{
				ImGui::SetItemDefaultFocus();
			}
		}
		ImGui::EndCombo();
	}

	ImGui::Separator();

	// サウンドの内部の設定
	auto& currentParams = m_audioParamsMap[m_selectedKey];

	const char* soundTypes[] =
	{
		"None",		// タイプなし
		"BGM",		// BGM
		"UI",			// UI用
		"Footstep",	// 足音
	};

	int currentType = static_cast<int>(currentParams.SoundType);

	if (ImGui::Combo("Sound Type", &currentType, soundTypes, IM_ARRAYSIZE(soundTypes)))
	{
		currentParams.SoundType = static_cast<AudioSource::SoundType>(currentType);
	}

	if (ImGui::Button("Play"))
	{
		Play(m_selectedKey);
	}
	ImGui::SameLine();
	if (ImGui::Button("Stop"))
	{
		Stop(m_selectedKey);
	}

	ImGui::SliderFloat("Volume",	&currentParams.Volume, 0.0f, 1.0f, "%.2f");
	ImGui::DragFloat("Pitch",		&currentParams.Pitch, 0.05f, 0.0f, 4.0f, "%.2f");
	ImGui::Checkbox("Looping",		&currentParams.IsLooping);
	ImGui::Checkbox("Is 3D Sound",	&currentParams.Is3D);
	ImGui::Checkbox("PlayOnAwake",	&currentParams.PlayOnAwake);

	ImGui::Separator();

	ImGui::Checkbox("Draw Ray", &m_isDrawRay);
	if(m_isDrawRay)
	{
		ImGui::DragFloat3("AudioPosition",	&m_audioPosOffset.x, 0.1f);
		ImGui::DragFloat3("Direction",		&currentParams.Direction.x, 0.05f, -1.0f, 1.0f);
		ImGui::SliderFloat("Angle",			&currentParams.Angle, 0.0f, 360.0f, "%.1f");
		ImGui::ColorEdit3("Ray Color",		&currentParams.Color.x);
	}
}

void AudioObjectBase::Play(const std::string& soundName)
{
	if (m_audioPlayers.contains(soundName))
	{
		auto& source = m_audioPlayers[soundName];
		auto& params = m_audioParamsMap[soundName];

		// 音量とピッチをパラメータから適応
		source->SetVolume(params.Volume);
		source->SetPitch(params.Pitch);

		if (params.Is3D)
		{
			source->Update3D(m_transform.Pos + m_audioPosOffset,params.Direction,params.Angle);
		}
		else
		{
			source->Disable3D();
		}

		bool isLoop = params.IsLooping;
		source->Play(isLoop,params.SoundType);
	}
}

void AudioObjectBase::Stop(const std::string& soundName)
{
	if (m_audioParamsMap.contains(soundName))
	{
		m_audioPlayers[soundName]->Stop();
	}
}

void AudioObjectBase::AddSound(const std::string& soundName, const std::string& filepath, bool isLoop, bool is3D, bool playOnAwake ,AudioSource::SoundType soundType)
{
	if (m_audioParamsMap.contains(soundName))return;

	auto newPlayer = std::make_unique<AudioSource>();
	if (!newPlayer->Init(filepath))
	{
		return;
	}

	m_audioPlayers[soundName] = std::move(newPlayer);

	AudioParams param = {};
	param.Filepath	= filepath;
	param.Volume	= 1.0f;
	param.Pitch		= 1.0f;
	param.IsLooping = isLoop;
	param.Is3D		= is3D;
	param.SoundType = soundType;

	m_audioParamsMap[soundName] = param;
}

void AudioObjectBase::SetVolume(const std::string& soundName, float volume)
{
	if (m_audioPlayers.contains(soundName))
	{
		auto& params = m_audioParamsMap[soundName];
		params.Volume = volume;
	}
}

void AudioObjectBase::SetPitch(const std::string& soundName, float pitch)
{
	if (m_audioPlayers.contains(soundName))
	{
		auto& params = m_audioParamsMap[soundName];
		params.Pitch = pitch;
	}
}
