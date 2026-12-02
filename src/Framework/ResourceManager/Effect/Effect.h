#pragma once

#include <Effekseer/Effekseer.h>

class Effect
{
public:

	Effect()  = default;
	~Effect() = default;

	bool LoadEffect(Effekseer::ManagerRef manager,const std::filesystem::path& path);

	Effekseer::EffectRef GetNative() const { return m_effect; }

private:

	std::filesystem::path m_path;
	Effekseer::EffectRef m_effect;

};