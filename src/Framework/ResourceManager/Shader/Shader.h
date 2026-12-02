#pragma once

// =========================
// Includes
// =========================

// =========================
// Shader class
// =========================
class Shader
{
public:

	enum class Type
	{
		Vertex,
		Pixel,
		Raytracing,
		Mesh,
		Amplification,
		Compute
	};

	Shader()  = default;
	~Shader() = default;

	bool Load(const std::filesystem::path& filepath,Type type);

	D3D12_SHADER_BYTECODE GetBytecode() const;

	uint32_t GetID() const
	{
		return m_id;
	}

	void SetID(uint32_t id)
	{
		m_id = id;
	}

	Type GetType() const
	{
		return m_type;
	}

private:

	std::vector<uint8_t> m_bytecode;
	uint32_t			 m_id = 0;
	Type				 m_type;
};