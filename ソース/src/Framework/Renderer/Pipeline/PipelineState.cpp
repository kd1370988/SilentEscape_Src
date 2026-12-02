#include "PipelineState.h"

bool PipelineState::CreatePSO(ID3D12Device* pDevice, D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc)
{
	auto hr = pDevice->CreateGraphicsPipelineState(
		&desc,
		IID_PPV_ARGS(&m_pso));
	if (FAILED(hr))
	{
		assert(false && "パイプラインステートの生成に失敗");
		return false;
	}

	return true;
}

bool PipelineState::CreatePSOStream(ID3D12Device8* pDevice, const D3D12_PIPELINE_STATE_STREAM_DESC& desc)
{
	auto hr = pDevice->CreatePipelineState(&desc, IID_PPV_ARGS(&m_pso));
	if (FAILED(hr))
	{
		assert(false && "パイプラインステートの生成に失敗");
		return false;
	}

	return true;
}

bool PipelineState::CreateComputePSO(ID3D12Device* pDevice, const D3D12_COMPUTE_PIPELINE_STATE_DESC& desc)
{
	auto hr = pDevice->CreateComputePipelineState(&desc, IID_PPV_ARGS(m_pso.ReleaseAndGetAddressOf()));
	if (FAILED(hr))
	{
		assert(false && "パイプラインステートの生成に失敗");
		return false;
	}

	return true;
}