// ==========================
// Includes
// ==========================
#include "Shader.h"
#include <dxcapi.h>

bool Shader::Load(const std::filesystem::path& filepath,Type type)
{
	m_type = type;

	std::ifstream file(filepath, std::ios::binary);
	if (!file)
	{
		assert(false && "not fined shader file");
		return false;
	}

	file.seekg(0, std::ios::end);
	auto pos = file.tellg();
	if (pos <= 0)
	{
		assert(false && "shader file size error");
		return false;
	}
	auto size = static_cast<size_t>(pos);
	file.seekg(0, std::ios::beg);

	m_bytecode.resize(size);
	if (!file.read(reinterpret_cast<char*>(m_bytecode.data()), size))
	{
		assert(false && "シェーダーを読み込めませんでした");
		return false;
	}

	return true;
}

D3D12_SHADER_BYTECODE Shader::GetBytecode() const
{
	if (m_bytecode.empty())
	{
		return {};
	}

	D3D12_SHADER_BYTECODE bytecode = {};
	bytecode.pShaderBytecode = m_bytecode.data();
	bytecode.BytecodeLength  = m_bytecode.size();

	return bytecode;
}