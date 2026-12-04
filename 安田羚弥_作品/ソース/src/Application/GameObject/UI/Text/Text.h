#pragma once

class Text : public GameObject
{
public:

	GENERATE_CLASS_TYPE(Text);

	Text();
	~Text() override = default;

	void Init() override {}
	void Update() override {}
	void Submit() override;

	void Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager);
	void Serialize(nlohmann::json& outJson) const;

	void DrawImGui() override;

	GameObject::ObjectType GetObjectType() const override
	{
		return GameObject::ObjectType::Text;
	}

	void SetText(const std::string& text)
	{
		m_text = text;
	}

	const std::string& GetText() const
	{
		return m_text;
	}

	void SetFontSize(float size)
	{
		m_fontSize = size;
	}

	float GetFontSize() const
	{
		return m_fontSize;
	}

private:

	std::string					m_text		= "";
	float						m_fontSize	= 24.0f;
	DirectX::SimpleMath::Color	m_fontColor = { 1,1,1,1 };

};