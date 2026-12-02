#pragma once

// =========================
// Includes
// ========================
#include "Shader.h"

// =========================
// Forward Declarations
// ========================

// =========================
// ShaderManager class
// =========================
class ShaderManager
{
public:

	ShaderManager();
	~ShaderManager() = default;

	using ShaderID = uint32_t;

	ShaderID LoadShader(const std::string& name,Shader::Type type);

	const Shader* GetShader(ShaderID id) const;

	void Term();

private:

	std::unordered_map<ShaderID, std::shared_ptr<Shader>> m_shaders;
	std::unordered_map<std::string, ShaderID>			  m_nameToID;

	ShaderID m_nextID = 1;

	static constexpr ShaderID m_invalidID = 0;
};