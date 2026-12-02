// ==========================
// Includes
// ==========================
#include "PipelineManager.h"
#include "PipelineState.h"
#include "../../ResourceManager/Shader/ShaderManager.h"
#include "../../App.h"
#include <d3dx12.h>

namespace
{
	template<typename T>
	inline void HashCombine(size_t& seed, const T& v)
	{
		std::hash<T> hasher;
		seed ^= hasher(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
	}

	CD3DX12_BLEND_DESC ConvertBlend(PipelineManager::PipelineDesc::BlendMode mode)
	{
		CD3DX12_BLEND_DESC desc = {};
		desc.AlphaToCoverageEnable	= FALSE;
		desc.IndependentBlendEnable = FALSE;

		// 全レンダーターゲットに適用
		for(int i=0;i<8;++i)
		{
			auto& rt = desc.RenderTarget[i];
			rt.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

			switch (mode)
			{
			case PipelineManager::PipelineDesc::BlendMode::Opaque:
				rt.BlendEnable = FALSE;
				break;

			case PipelineManager::PipelineDesc::BlendMode::Alpha:
				rt.BlendEnable	= TRUE;
				rt.SrcBlend		= D3D12_BLEND_SRC_ALPHA;
				rt.DestBlend	= D3D12_BLEND_INV_SRC_ALPHA;
				rt.BlendOp		= D3D12_BLEND_OP_ADD;

				rt.SrcBlendAlpha  = D3D12_BLEND_ONE;
				rt.DestBlendAlpha = D3D12_BLEND_ZERO;
				rt.BlendOpAlpha   = D3D12_BLEND_OP_ADD;
				break;
			default:
				break;
			}
		}

		return desc;
	}

	CD3DX12_DEPTH_STENCIL_DESC ConvertDepth(PipelineManager::PipelineDesc::DepthMode mode)
	{
		CD3DX12_DEPTH_STENCIL_DESC desc = {};
		desc.StencilEnable = FALSE;

		switch (mode)
		{
		case PipelineManager::PipelineDesc::DepthMode::Enable:
			desc.DepthEnable	= TRUE;
			desc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
			desc.DepthFunc		= D3D12_COMPARISON_FUNC_LESS;
			break;

		case PipelineManager::PipelineDesc::DepthMode::ReadOnly:
			desc.DepthEnable	= TRUE;
			desc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
			desc.DepthFunc		= D3D12_COMPARISON_FUNC_LESS_EQUAL;
			break;

		case PipelineManager::PipelineDesc::DepthMode::Disable:
			desc.DepthEnable	= FALSE;
			desc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
			desc.DepthFunc		= D3D12_COMPARISON_FUNC_ALWAYS;
			break;

		default:
			break;
		}

		return desc;
	}

	CD3DX12_RASTERIZER_DESC ConvertRaster(PipelineManager::PipelineDesc::RasterMode mode,PipelineManager::PipelineDesc::CullMode cull)
	{
		CD3DX12_RASTERIZER_DESC desc = {};

		switch (cull)
		{
		case PipelineManager::PipelineDesc::CullMode::None:
			desc.CullMode = D3D12_CULL_MODE_NONE;
			break;
		case PipelineManager::PipelineDesc::CullMode::Back:
			desc.CullMode = D3D12_CULL_MODE_BACK;
			break;
		case PipelineManager::PipelineDesc::CullMode::Front:
			desc.CullMode = D3D12_CULL_MODE_FRONT;
			break;
		default:
			desc.CullMode = D3D12_CULL_MODE_BACK;
			break;
		}

		desc.FrontCounterClockwise	= FALSE;
		desc.DepthClipEnable		= TRUE;

		switch (mode)
		{
		case PipelineManager::PipelineDesc::RasterMode::Solid:
			desc.FillMode = D3D12_FILL_MODE_SOLID;
			break;

		case PipelineManager::PipelineDesc::RasterMode::Wireframe:
			desc.FillMode = D3D12_FILL_MODE_WIREFRAME;
			break;

		default:
			break;
		}
		return desc;
	}

	D3D12_PRIMITIVE_TOPOLOGY_TYPE ConvertTopology(PipelineManager::PipelineDesc::TopologyType type)
	{
		switch (type)
		{
		case PipelineManager::PipelineDesc::TopologyType::Line:
			return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
		case PipelineManager::PipelineDesc::TopologyType::Point:
			return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
		case PipelineManager::PipelineDesc::TopologyType::Triangle:
		default:
			return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		}
	}

	struct MeshShaderPipelineStateStream
	{
		CD3DX12_PIPELINE_STATE_STREAM_ROOT_SIGNATURE        RootSignature;
		CD3DX12_PIPELINE_STATE_STREAM_AS					AS;
		CD3DX12_PIPELINE_STATE_STREAM_MS                    MS;
		CD3DX12_PIPELINE_STATE_STREAM_PS                    PS;
		CD3DX12_PIPELINE_STATE_STREAM_RENDER_TARGET_FORMATS RTVFormats;
		CD3DX12_PIPELINE_STATE_STREAM_DEPTH_STENCIL_FORMAT  DSVFormat;
		CD3DX12_PIPELINE_STATE_STREAM_PRIMITIVE_TOPOLOGY    PrimitiveTopologyType;
		CD3DX12_PIPELINE_STATE_STREAM_RASTERIZER            RasterizerState;
		CD3DX12_PIPELINE_STATE_STREAM_BLEND_DESC            BlendState;
		CD3DX12_PIPELINE_STATE_STREAM_DEPTH_STENCIL         DepthStencilState;
	};
}

PipelineManager::PipelineManager(ID3D12Device8* pDevice)
	: m_pDevice(pDevice)
{
}

PipelineManager::~PipelineManager()
{
}

PipelineState* PipelineManager::GetPSO(const PipelineDesc& desc)
{
	PipelineKey key;
	key.Hash = Hash(desc);

	auto it = m_pipelineStates.find(key);
	if (it != m_pipelineStates.end())
	{
		return it->second.get();
	}

	// PSOの生成
	auto pso = std::make_unique<PipelineState>();
	CreatePSO(*pso, desc);

	auto ptr = pso.get();
	m_pipelineStates[key] = std::move(pso);
	m_pipelineDescs[key] = desc;

	return ptr;
}

PipelineManager::PipelineKey PipelineManager::RegisterPipeline(const PipelineDesc& desc)
{
	PipelineKey key;

	// descからkeyを生成
	key.Hash = Hash(desc);

	m_pipelineDescs[key] = desc;

	return key;
}

PipelineState* PipelineManager::GetComputePSO(const ComputePipelineDesc& desc)
{
	PipelineKey key;
	key.Hash = Hash(desc);

	auto it = m_computePipelineStates.find(key);
	if (it != m_computePipelineStates.end())
	{
		return it->second.get();
	}

	auto pso = std::make_unique<PipelineState>();
	CreateComputePSO(*pso, desc);

	auto ptr = pso.get();

	m_computePipelineStates[key] = std::move(pso);
	m_computePipelineDescs[key] = desc;

	return ptr;
}

PipelineManager::PipelineKey PipelineManager::RegisterComputePipeline(const ComputePipelineDesc& desc)
{
	PipelineKey key;
	
	key.Hash = Hash(desc);

	m_computePipelineDescs[key] = desc;

	return key;
}

void PipelineManager::ClearCache()
{
	m_pipelineStates.clear();
	m_pipelineDescs.clear();

	m_computePipelineStates.clear();
	m_computePipelineDescs.clear();
}

void PipelineManager::CreatePSO(PipelineState& pso, const PipelineDesc& desc)
{
	D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineDesc = {};

	auto& shader = App::GetInstance().GetResourceManager().GetShaderManager();

	auto ps = (desc.PSID != 0) ? shader.GetShader(desc.PSID) : nullptr;
	D3D12_SHADER_BYTECODE psBytecode = ps ? ps->GetBytecode() : D3D12_SHADER_BYTECODE{};

	if (desc.MSID != 0)
	{
		// ======================
		// メッシュシェーダー
		// ======================

		auto ms = shader.GetShader(desc.MSID);
		

		MeshShaderPipelineStateStream stream = {};

		// ASがある場合通しておく
		if (desc.ASID != 0)
		{
			auto as = shader.GetShader(desc.ASID);
			D3D12_SHADER_BYTECODE asBytecode = as ? as->GetBytecode() : D3D12_SHADER_BYTECODE{};
			stream.AS = asBytecode;
		}

		stream.RootSignature		 = desc.RootSig->Get();
		stream.MS					 = ms->GetBytecode();
		stream.PS					 = psBytecode;
		stream.RasterizerState		 = ConvertRaster(desc.Raster,desc.Cull);
		stream.BlendState			 = ConvertBlend(desc.Blend);
		stream.DepthStencilState	 = ConvertDepth(desc.Depth);
		stream.PrimitiveTopologyType = ConvertTopology(desc.Topology);

		D3D12_RT_FORMAT_ARRAY rtvFormats = {};
		rtvFormats.NumRenderTargets = desc.NumRenderTargets;
		for (UINT i = 0; i < desc.NumRenderTargets; ++i)
		{
			rtvFormats.RTFormats[i] = desc.RTVFormats[i];
		}
		stream.RTVFormats = rtvFormats;
		stream.DSVFormat  = desc.DSVFormat;

		D3D12_PIPELINE_STATE_STREAM_DESC streamDesc =
		{
			sizeof(MeshShaderPipelineStateStream),&stream 
		};

		pso.CreatePSOStream(m_pDevice, streamDesc);
	}
	else
	{
		// 頂点シェーダー

		auto vs = shader.GetShader(desc.VSID);
		// keyからPSOの設定を構築
		pipelineDesc.InputLayout			= desc.InputLayout;
		pipelineDesc.pRootSignature			= desc.RootSig->Get();
		pipelineDesc.VS						= vs->GetBytecode();
		pipelineDesc.PS						= psBytecode;
		pipelineDesc.RasterizerState		= ConvertRaster(desc.Raster,desc.Cull);
		pipelineDesc.BlendState				= ConvertBlend(desc.Blend);
		pipelineDesc.DepthStencilState		= ConvertDepth(desc.Depth);
		pipelineDesc.SampleMask				= UINT_MAX;
		pipelineDesc.PrimitiveTopologyType	= ConvertTopology(desc.Topology);

		pipelineDesc.NumRenderTargets		= desc.NumRenderTargets;
		for(UINT i  =0;i<desc.NumRenderTargets;++i)
		{
			pipelineDesc.RTVFormats[i]			= desc.RTVFormats[i];
		}
		pipelineDesc.DSVFormat				= desc.DSVFormat;
		pipelineDesc.SampleDesc.Count		= 1;
		pipelineDesc.SampleDesc.Quality		= 0;

		pso.CreatePSO(m_pDevice, pipelineDesc);
	}
}

void PipelineManager::CreateComputePSO(PipelineState& pso, const ComputePipelineDesc& desc)
{
	D3D12_COMPUTE_PIPELINE_STATE_DESC pipelineDesc = {};

	pipelineDesc.pRootSignature = desc.RootSig->Get();

	auto& shader = App::GetInstance().GetResourceManager().GetShaderManager();
	auto cs = (desc.CSID != 0) ? shader.GetShader(desc.CSID) : nullptr;

	pipelineDesc.CS = cs ? cs->GetBytecode() : D3D12_SHADER_BYTECODE{};

	pipelineDesc.NodeMask	= 0;
	pipelineDesc.Flags		= D3D12_PIPELINE_STATE_FLAG_NONE;

	pso.CreateComputePSO(m_pDevice, pipelineDesc);
}

uint64_t PipelineManager::Hash(const PipelineDesc& desc)
{
	size_t seed = 0;

	HashCombine(seed, desc.VSID);
	HashCombine(seed, desc.MSID);
	HashCombine(seed, desc.PSID);
	HashCombine(seed, (int)desc.Blend);
	HashCombine(seed, (int)desc.Depth);
	HashCombine(seed, (int)desc.Raster);
	HashCombine(seed, (int)desc.Topology);

	HashCombine(seed, desc.NumRenderTargets);
	for (UINT i = 0; i < desc.NumRenderTargets; ++i)
	{
		HashCombine(seed, (int)desc.RTVFormats[i]);
	}
	HashCombine(seed, (int)desc.DSVFormat);

	HashCombine(seed, desc.RootSig);

	return seed;
}

uint64_t PipelineManager::Hash(const ComputePipelineDesc& desc)
{
	// graphic用とかぶるのを防ぐためのシード値
	size_t seed = 0xDEADBEEF;

	HashCombine(seed, desc.CSID);
	HashCombine(seed, desc.RootSig);

	return seed;
}
