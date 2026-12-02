#include "RootSigManager.h"

Engine::RootSignature::RootSigManager::~RootSigManager()
{
	Term();
}

bool Engine::RootSignature::RootSigManager::Init(ID3D12Device* pDevice)
{
	if (!pDevice) return false;

	m_pDevice = pDevice;

	return true;
}

void Engine::RootSignature::RootSigManager::Term()
{
	m_rootSignatures.clear();

	m_pDevice = nullptr;
}

Engine::RootSignature::RootSignature* 
Engine::RootSignature::RootSigManager::GetOrCreate
(
	const std::string& name, 
	const RootSignatureDesc& desc
)
{
	auto rs = Find(name);

	if (rs)
	{
		return rs;
	}

	return Create(name, desc);
}

Engine::RootSignature::RootSignature* 
Engine::RootSignature::RootSigManager::Create
(
	const std::string& name,
	const RootSignatureDesc& desc
)
{
	auto it = m_rootSignatures.find(name);

	if (it != m_rootSignatures.end())
	{
		return it->second.get();
	}

	auto rootSig = std::make_unique<RootSignature>();

	if (!rootSig->Init(m_pDevice, desc))
	{
		return nullptr;
	}

	RootSignature* ptr = rootSig.get();

	m_rootSignatures[name] = std::move(rootSig);

	return ptr;
}

Engine::RootSignature::RootSignature* 
Engine::RootSignature::RootSigManager::Find
(
	const std::string& name
)
{
	auto it = m_rootSignatures.find(name);

	if (it == m_rootSignatures.end())
	{
		return nullptr;
	}

	return it->second.get();
}
