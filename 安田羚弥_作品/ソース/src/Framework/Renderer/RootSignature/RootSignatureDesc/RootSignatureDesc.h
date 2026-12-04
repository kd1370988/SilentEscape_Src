#pragma once
#include "RootParameter/RootParameter.h"
#include "StaticSampler/StaticSampler.h"

namespace Engine::RootSignature
{

	class RootSignatureDesc
	{
	public:

		RootSignatureDesc();
		~RootSignatureDesc() = default;

		RootSignatureDesc& AddParameter(const RootParameter& param);

		RootSignatureDesc& AddStaticSampler(const StaticSampler& sampler);

		RootSignatureDesc& SetFlags(D3D12_ROOT_SIGNATURE_FLAGS flags);

		RootSignatureDesc& AddFlags(D3D12_ROOT_SIGNATURE_FLAGS flags);

		const D3D12_ROOT_SIGNATURE_DESC& GetDesc() const
		{
			return m_desc;
		}

	private:

		void UpdateDesc();

		std::vector<RootParameter> m_params;

		std::vector<D3D12_ROOT_PARAMETER> m_nativeParams;

		std::vector<D3D12_STATIC_SAMPLER_DESC> m_samplers;

		D3D12_ROOT_SIGNATURE_DESC m_desc{};
	};
}