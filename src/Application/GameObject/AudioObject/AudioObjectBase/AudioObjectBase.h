#pragma once

// ==========================
// AudioObjectBase Class
// ==========================
class AudioObjectBase : public GameObject
{
public:

	AudioObjectBase();
	virtual ~AudioObjectBase();

	virtual void Init() override;
	virtual void PreUpdate() override;
	virtual void Update() override;
	virtual void PostUpdate() override;
	virtual void Submit() override;
	virtual void Finalize() override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager) override;
	void Serialize(nlohmann::json& outJson) const override;

	virtual void DrawImGui() override;

	void Play(const std::string& soundName);
	void Stop(const std::string& soundName);

	void AddSound(const std::string& soundName, const std::string& filepath, bool isLoop = false, bool is3D = true, bool playOnAwake = false, AudioSource::SoundType soundType = AudioSource::SoundType::None);

	void SetVolume(const std::string& soundName,float volume);
	void SetPitch(const std::string& soundName, float pitch);

protected:

	struct AudioParams
	{
		std::string Filepath = "";
		float Volume		 = 0.0f;
		float Pitch			 = 1.0f;
		bool  IsLooping		 = false;
		bool  Is3D			 = true;
		bool  PlayOnAwake	 = false;

		DirectX::SimpleMath::Vector3 Direction = DirectX::SimpleMath::Vector3::Up;
		float Angle = 180.0f;

		DirectX::SimpleMath::Color Color = {0.0f,0.8f,0.0f};

		AudioSource::SoundType SoundType = AudioSource::SoundType::None;
	};

	std::unordered_map<std::string, AudioParams>				  m_audioParamsMap;
	std::unordered_map<std::string, std::unique_ptr<AudioSource>> m_audioPlayers;

	DirectX::SimpleMath::Vector3 m_audioPosOffset;
	bool						 m_isDrawRay = false;

	std::shared_ptr<Model> m_spModel = nullptr;

	std::string m_selectedKey		= "";
	char		m_newSoundName[64]	= "";
	char		m_newFilePath[256]	= "Assets/Sound/";
};