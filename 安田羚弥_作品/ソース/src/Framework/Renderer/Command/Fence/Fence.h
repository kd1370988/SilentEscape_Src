#pragma once

// ==========================
// Includes
// ==========================

// =================================
// Fence class
// =================================
class Fence
{
public:

	Fence();
	~Fence();

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="pDevice">デバイス</param>
	/// <returns>true:初期化成功  false:初期化失敗</returns>
	bool Init(ID3D12Device* pDevice);

	/// <summary>
	/// 終了処理
	/// </summary>
	void Term();

	uint64_t Signal(ID3D12CommandQueue* pQueue);

	void Wait(uint64_t fenceValue);

	uint64_t GetCompletedValue() const;

private:

	ComPtr<ID3D12Fence> m_pFence;	// フェンス
	HANDLE				m_event;	// イベント
	uint64_t			m_counter;	// 現在のカウンター

private:
	Fence			(const Fence&) = delete;    // アクセス禁止
	void operator = (const Fence&) = delete;    // アクセス禁止
};