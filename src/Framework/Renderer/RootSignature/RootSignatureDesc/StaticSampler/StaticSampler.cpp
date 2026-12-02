#include "StaticSampler.h"

Engine::RootSignature::StaticSampler::StaticSampler
(
	SamplerState state,
	uint32_t shaderRegister,
	Engine::RootSignature::ShaderStage visibility,
	uint32_t registerSpace
)
{
	m_desc.Filter = GetFilter(state);

	auto address = GetAddressMode(state);

	m_desc.AddressU = address;
	m_desc.AddressV = address;
	m_desc.AddressW = address;

	m_desc.ShaderRegister	= shaderRegister;
	m_desc.RegisterSpace	= registerSpace;
	m_desc.ShaderVisibility = GetVisibility(visibility);
	m_desc.MinLOD			= 0.0f;
	m_desc.MaxLOD			= D3D12_FLOAT32_MAX;
	m_desc.MaxAnisotropy	= 16;
	m_desc.ComparisonFunc	= D3D12_COMPARISON_FUNC_ALWAYS;
}

const D3D12_STATIC_SAMPLER_DESC& 
Engine::RootSignature::StaticSampler::Get() const
{
	return m_desc;
}

D3D12_FILTER Engine::RootSignature::StaticSampler::GetFilter(SamplerState state)
{
	switch (state)
	{
	case Engine::RootSignature::SamplerState::PointWrap:
	case Engine::RootSignature::SamplerState::PointClamp:
		return D3D12_FILTER_MIN_MAG_MIP_POINT;

	case Engine::RootSignature::SamplerState::LinearWrap:
	case Engine::RootSignature::SamplerState::LinearClamp:
		return D3D12_FILTER_MIN_MAG_MIP_LINEAR;

	case Engine::RootSignature::SamplerState::AnisotropicWrap:
	case Engine::RootSignature::SamplerState::AnisotropicClamp:
		return D3D12_FILTER_ANISOTROPIC;
	}
	return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
}

D3D12_TEXTURE_ADDRESS_MODE Engine::RootSignature::StaticSampler::GetAddressMode(SamplerState state)
{
	switch (state)
	{
	case Engine::RootSignature::SamplerState::PointWrap:
	case Engine::RootSignature::SamplerState::LinearWrap:
	case Engine::RootSignature::SamplerState::AnisotropicWrap:
		return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	default:
		return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	}
}

D3D12_SHADER_VISIBILITY Engine::RootSignature::StaticSampler::GetVisibility(Engine::RootSignature::ShaderStage stage)
{
	switch (stage)
	{
	case Engine::RootSignature::VS:
		return D3D12_SHADER_VISIBILITY_VERTEX;
	case Engine::RootSignature::PS:
		return D3D12_SHADER_VISIBILITY_PIXEL;
	default:
		return D3D12_SHADER_VISIBILITY_ALL;
	}
}
