// ==========================
// Includes
// ==========================
#include "CommandQueue.h"

CommandQueue::CommandQueue()
	: m_pQueue(nullptr)
{
}

CommandQueue::~CommandQueue()
{
	Term();
}

bool CommandQueue::Init(ID3D12Device* pDevice, D3D12_COMMAND_LIST_TYPE type)
{
	if (!pDevice)
	{
		return false;
	}

	D3D12_COMMAND_QUEUE_DESC desc = {};
	desc.Type  = type;
	desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

	auto hr = pDevice->CreateCommandQueue(&desc, IID_PPV_ARGS(m_pQueue.GetAddressOf()));
	if (FAILED(hr))
	{
		return false;
	}

	if (!m_fence.Init(pDevice))
	{
		return false;
	}

	// ³íI—¹
	return true;
}

void CommandQueue::Term()
{
	m_fence.Term();

	m_pQueue.Reset();
}

void CommandQueue::Execute(ID3D12GraphicsCommandList6* pCmdList)
{
	if (!pCmdList)
	{
		return;
	}

	ID3D12CommandList* lists[] = { pCmdList };
	m_pQueue->ExecuteCommandLists(1, lists);
}

uint64_t CommandQueue::ExecuteAndSignal(ID3D12GraphicsCommandList6* pCmdList)
{
	Execute(pCmdList);
	return Signal();
}

uint64_t CommandQueue::Signal()
{
	return m_fence.Signal(m_pQueue.Get());
}

void CommandQueue::WaitCPU(uint64_t fenceValue)
{
	m_fence.Wait(fenceValue);
}

void CommandQueue::WaitGPU(ID3D12Fence* pFence, uint64_t fenceValue)
{
	m_pQueue->Wait(pFence, fenceValue);
}

void CommandQueue::Sync()
{
	auto value = Signal();

	WaitCPU(value);
}
