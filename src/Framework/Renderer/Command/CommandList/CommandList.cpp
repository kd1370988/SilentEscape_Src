// ==========================
// Includes
// ==========================
#include "CommandList.h"
#include "../../FrameResource/FrameResource.h"

CommandList::CommandList()
	: m_pCmdList(nullptr)
{
}

CommandList::~CommandList()
{
	Term();
}

bool CommandList::Init(ID3D12Device* pDevice, D3D12_COMMAND_LIST_TYPE type)
{
	if (pDevice == nullptr)
	{
		return false;
	}
	
	// コマンドリスト生成用に使い捨てアロケータを作成
	ComPtr<ID3D12CommandAllocator> tempAllocator;
	auto hr = pDevice->CreateCommandAllocator(
		type,
		IID_PPV_ARGS(tempAllocator.GetAddressOf()));
	if (FAILED(hr))
	{
		return false;
	}

	hr = pDevice->CreateCommandList(
		0,
		type,
		tempAllocator.Get(),
		nullptr,
		IID_PPV_ARGS(m_pCmdList.GetAddressOf()));
	if (FAILED(hr))
	{
		return false;
	}

	// 一度閉じておく
	m_pCmdList->Close();

	return true;
}

void CommandList::Term()
{
	m_pCmdList.Reset();
}

ID3D12GraphicsCommandList6* CommandList::Reset(FrameResource* pCurrentFrameResource)
{
	if (!pCurrentFrameResource || !m_pCmdList)
	{
		return nullptr;
	}

	pCurrentFrameResource->ResetAlloc();

	m_pCmdList->Reset(pCurrentFrameResource->GetAlloc(), nullptr);

	return m_pCmdList.Get();
}

