#include "Effect.h"

bool Effect::LoadEffect(Effekseer::ManagerRef manager,const std::filesystem::path& path)
{
	auto path16 = path.u16string();

	m_effect = Effekseer::Effect::Create(manager, reinterpret_cast<const char16_t*>(path16.c_str()));

	if(m_effect == nullptr)
	{
		return false;
	}

	m_path = path;
	return true;
}
