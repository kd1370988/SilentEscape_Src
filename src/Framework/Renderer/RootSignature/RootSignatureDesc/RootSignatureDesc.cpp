#include "RootSignatureDesc.h"

Engine::RootSignature::RootSignatureDesc::RootSignatureDesc()
{
	m_desc.NumParameters = 0;
	m_desc.pParameters	 = nullptr;

	m_desc.NumStaticSamplers = 0;
	m_desc.pStaticSamplers	 = nullptr;

	m_desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
}

Engine::RootSignature::RootSignatureDesc& 
Engine::RootSignature::RootSignatureDesc::AddParameter
(const RootParameter& param)
{
	m_params.push_back(param);

	UpdateDesc();

	return *this;
}

Engine::RootSignature::RootSignatureDesc& 
Engine::RootSignature::RootSignatureDesc::AddStaticSampler
(const StaticSampler& sampler)
{
	m_samplers.push_back(sampler.Get());

	UpdateDesc();

	return *this;
}

Engine::RootSignature::RootSignatureDesc& 
Engine::RootSignature::RootSignatureDesc::SetFlags
(D3D12_ROOT_SIGNATURE_FLAGS flags)
{
	m_desc.Flags = flags;

	return *this;
}

Engine::RootSignature::RootSignatureDesc& 
Engine::RootSignature::RootSignatureDesc::AddFlags
(D3D12_ROOT_SIGNATURE_FLAGS flags)
{
	m_desc.Flags |= flags;

	return *this;
}

void Engine::RootSignature::RootSignatureDesc::UpdateDesc()
{
	// ネイティブパラメータの配列を更新
	m_nativeParams.clear();

	for (auto& param : m_params)
	{
		m_nativeParams.push_back(param.Get());
	}

	// Desc更新
	m_desc.NumParameters	 = (UINT)m_nativeParams.size();
	m_desc.pParameters		 = m_nativeParams.data();
	m_desc.NumStaticSamplers = (UINT)m_samplers.size();
	m_desc.pStaticSamplers	 = m_samplers.data();
}
