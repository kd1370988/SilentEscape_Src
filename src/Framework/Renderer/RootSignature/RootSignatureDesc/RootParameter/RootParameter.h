#pragma once

namespace Engine::RootSignature
{
	enum ShaderStage
	{
		ALL = 0,	// 全ステージ
		VS = 1,		// 頂点シェーダー
		HS = 2,		// ハルシェーダー
		DS = 3,		// ドメインシェーダー
		GS = 4,		// ジオメトリシェーダー
		PS = 5,		// ピクセルシェーダー
		AS = 6,		// 増幅シェーダー
		MS = 7,		// メッシュシェーダー
		COUNT = 8,	// ステージ数
	};

	class DescriptorTable;

	class RootParameter
	{
	public:

		RootParameter() = default;
		~RootParameter() = default;

		static RootParameter Constants(
			uint32_t shaderRegister,
			uint32_t num32BitValues,
			ShaderStage visibility = Engine::RootSignature::ShaderStage::ALL,
			uint32_t registerSpace = 0);

		static RootParameter CBV(
			uint32_t shaderRegister,
			ShaderStage visibility = Engine::RootSignature::ShaderStage::ALL,
			uint32_t registerSpace = 0);

		static RootParameter SRV(
			uint32_t shaderRegister,
			ShaderStage visibility = Engine::RootSignature::ShaderStage::ALL,
			uint32_t registerSpace = 0);

		static RootParameter UAV(
			uint32_t shaderRegister,
			ShaderStage visibility = Engine::RootSignature::ShaderStage::ALL,
			uint32_t registerSpace = 0);

		static RootParameter Table(
			const DescriptorTable& table,
			ShaderStage visibility = Engine::RootSignature::ShaderStage::ALL);

		const D3D12_ROOT_PARAMETER& Get();

	private:

		static D3D12_SHADER_VISIBILITY ToNativeVisibility(ShaderStage stage);

		D3D12_ROOT_PARAMETER m_param{};

		// Table lifetime保持用
		std::vector<D3D12_DESCRIPTOR_RANGE> m_ranges;
	};
}