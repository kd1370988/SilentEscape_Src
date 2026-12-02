#include "RootParameter.h"
#include "DescriptorTable/DescriptorTable.h"

Engine::RootSignature::RootParameter 
Engine::RootSignature::RootParameter::Constants
(
	uint32_t shaderRegister,
	uint32_t num32BitValues,
	ShaderStage visibility,
	uint32_t registerSpace
)
{
	// パラメータを設定
	RootParameter param;
	param.m_param.ParameterType				= D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
	param.m_param.Constants.ShaderRegister	= shaderRegister;
	param.m_param.Constants.RegisterSpace	= registerSpace;
	param.m_param.Constants.Num32BitValues	= num32BitValues;
	param.m_param.ShaderVisibility			= ToNativeVisibility(visibility);

	return param;
}

Engine::RootSignature::RootParameter
Engine::RootSignature::RootParameter::CBV
(
	uint32_t shaderRegister,
	ShaderStage visibility,
	uint32_t registerSpace
)
{
	// パラメータを設定
	RootParameter param;
	param.m_param.ParameterType				= D3D12_ROOT_PARAMETER_TYPE_CBV;
	param.m_param.Descriptor.ShaderRegister = shaderRegister;
	param.m_param.Descriptor.RegisterSpace	= registerSpace;
	param.m_param.ShaderVisibility			= ToNativeVisibility(visibility);

	return param;
}

Engine::RootSignature::RootParameter
Engine::RootSignature::RootParameter::SRV
(
	uint32_t shaderRegister,
	ShaderStage visibility,
	uint32_t registerSpace
)
{
	// パラメータを設定
	RootParameter param;
	param.m_param.ParameterType				= D3D12_ROOT_PARAMETER_TYPE_SRV;
	param.m_param.Descriptor.ShaderRegister = shaderRegister;
	param.m_param.Descriptor.RegisterSpace	= registerSpace;
	param.m_param.ShaderVisibility			= ToNativeVisibility(visibility);

	return param;
}

Engine::RootSignature::RootParameter
Engine::RootSignature::RootParameter::UAV
(
	uint32_t shaderRegister,
	ShaderStage visibility,
	uint32_t registerSpace
)
{
	// パラメータを設定
	RootParameter param;
	param.m_param.ParameterType				= D3D12_ROOT_PARAMETER_TYPE_UAV;
	param.m_param.Descriptor.ShaderRegister = shaderRegister;
	param.m_param.Descriptor.RegisterSpace	= registerSpace;
	param.m_param.ShaderVisibility			= ToNativeVisibility(visibility);

	return param;
}

Engine::RootSignature::RootParameter
Engine::RootSignature::RootParameter::Table
(
	const DescriptorTable& table,
	ShaderStage visibility
)
{
	RootParameter param;

	// Rangeコピー
	param.m_ranges										= table.GetRanges();
	param.m_param.ParameterType							= D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	param.m_param.DescriptorTable.NumDescriptorRanges	= (UINT)param.m_ranges.size();
	param.m_param.DescriptorTable.pDescriptorRanges		= param.m_ranges.data();
	param.m_param.ShaderVisibility						= ToNativeVisibility(visibility);

	return param;
}

const D3D12_ROOT_PARAMETER& Engine::RootSignature::RootParameter::Get()
{
	if (m_param.ParameterType == D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE)
	{
		m_param.DescriptorTable.pDescriptorRanges = m_ranges.data();
	}

	return m_param;
}

D3D12_SHADER_VISIBILITY Engine::RootSignature::RootParameter::ToNativeVisibility
(
	ShaderStage stage
)
{
	switch (stage)
	{
	case Engine::RootSignature::VS:
		return D3D12_SHADER_VISIBILITY_VERTEX;
	case Engine::RootSignature::HS:
		return D3D12_SHADER_VISIBILITY_HULL;
	case Engine::RootSignature::DS:
		return D3D12_SHADER_VISIBILITY_DOMAIN;
	case Engine::RootSignature::GS:
		return D3D12_SHADER_VISIBILITY_GEOMETRY;
	case Engine::RootSignature::PS:
		return D3D12_SHADER_VISIBILITY_PIXEL;
	default:
		return D3D12_SHADER_VISIBILITY_ALL;
	}
}

