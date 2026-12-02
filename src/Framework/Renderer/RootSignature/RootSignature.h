#pragma once

namespace Engine::RootSignature
{
	class RootSignatureDesc;

	class RootSignature
	{
	public:

		RootSignature() = default;
		~RootSignature();

		bool Init(
			ID3D12Device* device,
			const RootSignatureDesc& desc);

		void Term();

		ID3D12RootSignature* Get() const;

	private:

		ComPtr<ID3D12RootSignature> m_rootSig;
	};
}