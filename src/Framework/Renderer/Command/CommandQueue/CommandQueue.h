#pragma once

// ==========================
// Includes
// ==========================
#include "../Fence/Fence.h"

// ==========================
// Forward Declarations
// ==========================

// ==========================
// CommandQueue class
// ==========================
class CommandQueue
{
public:
	CommandQueue();
	~CommandQueue();

	bool Init(ID3D12Device* pDevice, D3D12_COMMAND_LIST_TYPE type);

	void Term();

	void Execute(ID3D12GraphicsCommandList6* pCmdList);

	uint64_t ExecuteAndSignal(ID3D12GraphicsCommandList6* pCmdList);

	uint64_t Signal();
	void WaitCPU(uint64_t fenceValue);
	void WaitGPU(ID3D12Fence* pFence, uint64_t fenceValue);
	void Sync();

	ID3D12CommandQueue* GetQueue() const
	{
		return m_pQueue.Get();
	}

	uint64_t GetCompletedFenceValue()
	{
		return m_fence.GetCompletedValue();
	}

private:

	ComPtr<ID3D12CommandQueue>	m_pQueue;	// コマンドキュー
	Fence						m_fence;	// フェンス

private:
	CommandQueue  (const CommandQueue&) = delete;
	void operator=(const CommandQueue&) = delete;
};