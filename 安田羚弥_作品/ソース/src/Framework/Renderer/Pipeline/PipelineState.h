#pragma once

// =========================
// Includes
// =========================

// =========================
// PipelineState class
// =========================
class PipelineState
{
public:

	PipelineState()  = default;
	~PipelineState() = default;

	bool CreatePSO(
		ID3D12Device* pDevice,
		D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc);

	bool CreatePSOStream(
		ID3D12Device8* pDevice,
		const D3D12_PIPELINE_STATE_STREAM_DESC& desc);

	bool CreateComputePSO(
		ID3D12Device* pDevice,
		const D3D12_COMPUTE_PIPELINE_STATE_DESC& desc);

	ID3D12PipelineState* GetPSO() const
	{
		return m_pso.Get();
	}

private:

	ComPtr<ID3D12PipelineState> m_pso;

};