// ==========================
// Includes
// ==========================
#include "Fence.h"

Fence::Fence()
	:m_pFence(nullptr)
	, m_event(nullptr)
	, m_counter(0)
{
}

Fence::~Fence()
{
	Term();
}

bool Fence::Init(ID3D12Device* pDevice)
{
	if (pDevice == nullptr)
	{
		return false;
	}

	// イベントを発生
	m_event = CreateEventEx(nullptr, FALSE, FALSE, EVENT_ALL_ACCESS);
	if (m_event == nullptr)
	{
		return false;
	}

	// フェンス生成
	auto hr = pDevice->CreateFence(
		0,
		D3D12_FENCE_FLAG_NONE,
		IID_PPV_ARGS(m_pFence.GetAddressOf()));
	if (FAILED(hr))
	{
		return false;
	}

	// カウンタ設定
	m_counter = 1;

	// 正常終了
	return true;
}

void Fence::Term()
{
	// ハンドルを閉じる
	if (m_event != nullptr)
	{
		CloseHandle(m_event);
		m_event = nullptr;
	}

	// フェンスオブジェクトを破棄
	m_pFence.Reset();

	// カウンターリセット
	m_counter = 0;
}

uint64_t Fence::Signal(ID3D12CommandQueue* pQueue)
{
	const uint64_t fenceValue = m_counter;

	// シグナル処理
	auto hr = pQueue->Signal(m_pFence.Get(), fenceValue);
	assert(SUCCEEDED(hr));

	// カウンターを増やす
	m_counter++;

	return fenceValue;
}

void Fence::Wait(uint64_t fenceValue)
{
	// 次のフレームの描画準備がまだであれば待機する
	const auto completed = m_pFence->GetCompletedValue();
	if (completed < fenceValue)
	{
		// 完了時にイベントを設定
		if (FAILED(m_pFence->SetEventOnCompletion(fenceValue, m_event)))
		{
			return;
		}
		// 待機処理
		WaitForSingleObject(m_event, INFINITE);
	}
}

uint64_t Fence::GetCompletedValue() const
{
	return m_pFence->GetCompletedValue();
}
