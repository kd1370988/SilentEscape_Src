#pragma once

// =========================
// Includes
// =========================
#include "../RootSignature/RootSignature.h"

// =================================
// Forward Declarations
// =================================
class PipelineState;

// =========================
// PipelineManager class
// =========================
class PipelineManager
{
public:

	struct PipelineKey
	{
		uint64_t Hash;

		bool operator==(const PipelineKey& other) const
		{
			return Hash == other.Hash;
		}
	};

	struct PipelineKeyHash
	{
		size_t operator()(const PipelineKey& key) const
		{
			return std::hash<uint64_t>()(key.Hash);
		}
	};

	struct PipelineDesc
	{
		uint32_t VSID = 0;
		uint32_t ASID = 0;
		uint32_t MSID = 0;
		uint32_t PSID = 0;

		enum class BlendMode
		{
			Opaque,
			Alpha,
		}Blend = BlendMode::Opaque;

		enum class DepthMode
		{
			Enable,
			ReadOnly,
			Disable,
		}Depth = DepthMode::Enable;

		enum class RasterMode
		{
			Solid,
			Wireframe,
		}Raster = RasterMode::Solid;

		enum class CullMode
		{
			None,
			Back,
			Front,
		}Cull = CullMode::Back;

		// デフォルトは三角形で作る
		enum class TopologyType
		{
			Triangle,
			Line,
			Point
		}Topology = TopologyType::Triangle;

		D3D12_INPUT_LAYOUT_DESC				  InputLayout = {};
		Engine::RootSignature::RootSignature* RootSig	  = nullptr;

		DXGI_FORMAT RTVFormats[8] = { DXGI_FORMAT_UNKNOWN };
		DXGI_FORMAT DSVFormat	  = DXGI_FORMAT_UNKNOWN;

		UINT NumRenderTargets = 1;
	};

	struct ComputePipelineDesc
	{
		uint32_t CSID = 0;
		Engine::RootSignature::RootSignature* RootSig = nullptr;
	};

	PipelineManager(ID3D12Device8* pDevice);
	~PipelineManager();

	PipelineState* GetPSO(const PipelineDesc& desc);
	PipelineKey RegisterPipeline(const PipelineDesc& desc);

	PipelineState* GetComputePSO(const ComputePipelineDesc& desc);
	PipelineKey RegisterComputePipeline(const ComputePipelineDesc& desc);

	void ClearCache();

private:

	void CreatePSO(PipelineState& pso, const PipelineDesc& desc);

	void CreateComputePSO(PipelineState& pso, const ComputePipelineDesc& desc);

	uint64_t Hash(const PipelineDesc& desc);

	uint64_t Hash(const ComputePipelineDesc& desc);

	ID3D12Device8* const															 m_pDevice;
	std::unordered_map<PipelineKey, std::unique_ptr<PipelineState>, PipelineKeyHash> m_pipelineStates;
	std::unordered_map<PipelineKey, PipelineDesc, PipelineKeyHash>					 m_pipelineDescs;

	std::unordered_map<PipelineKey, std::unique_ptr<PipelineState>, PipelineKeyHash> m_computePipelineStates;
	std::unordered_map<PipelineKey, ComputePipelineDesc, PipelineKeyHash>			 m_computePipelineDescs;
};