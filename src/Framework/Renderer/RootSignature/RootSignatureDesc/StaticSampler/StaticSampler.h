#pragma once

#include "../RootParameter/RootParameter.h"

namespace Engine::RootSignature
{
	enum class SamplerState
	{
		PointWrap,
		PointClamp,

		LinearWrap,
		LinearClamp,

		AnisotropicWrap,
		AnisotropicClamp
	};

	class StaticSampler
	{
	public:

		StaticSampler() = default;

		StaticSampler(
			SamplerState state,
			uint32_t shaderRegister,
			Engine::RootSignature::ShaderStage visibility = Engine::RootSignature::ShaderStage::ALL,
			uint32_t registerSpace = 0);

		const D3D12_STATIC_SAMPLER_DESC& Get() const;

	private:

		static D3D12_FILTER GetFilter(SamplerState state);

		static D3D12_TEXTURE_ADDRESS_MODE GetAddressMode(SamplerState state);

		static D3D12_SHADER_VISIBILITY GetVisibility(Engine::RootSignature::ShaderStage stage);

	private:

		D3D12_STATIC_SAMPLER_DESC m_desc{};
	};
}