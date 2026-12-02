#pragma once
#include "RootSignature.h"
#include "RootSignatureDesc/RootSignatureDesc.h"


namespace Engine::RootSignature
{
	class RootSigManager
	{
	public:
		RootSigManager() = default;
		~RootSigManager();

		bool Init(ID3D12Device* pDevice);

		void Term();

		RootSignature* GetOrCreate(
			const std::string& name,
			const RootSignatureDesc& desc);

	 	RootSignature* Create(
			const std::string& name,
			const RootSignatureDesc& desc);

		RootSignature* Find(
			const std::string& name);

	private:

		ID3D12Device* m_pDevice = nullptr;

		std::unordered_map<std::string, std::unique_ptr<RootSignature>> m_rootSignatures;

	};
}