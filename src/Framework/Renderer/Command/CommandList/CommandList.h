#pragma once

// ==========================
// Includes
// ==========================

// =================================
// Forward Declarations
// =================================
class FrameResource;

// ==================================
// CommandList class
// ==================================
class CommandList
{
public:

	CommandList();
	~CommandList();

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="pDevice">デバイス</param>
	/// <param name="type">コマンドリストタイプ</param>
	/// <returns>true:初期化成功  false:初期化失敗</returns>
	bool Init(ID3D12Device* pDevice, D3D12_COMMAND_LIST_TYPE type);

	/// <summary>
	/// 終了処理
	/// </summary>
	void Term();

	/// <summary>
	/// リセット処理を行ったコマンドリストを取得
	/// </summary>
	/// <returns>リセット処理を行ったコマンドリスト</returns>
	ID3D12GraphicsCommandList6* Reset(FrameResource* pCurrentFrameResource);

	ID3D12GraphicsCommandList6* GetList() const
	{
		return m_pCmdList.Get();
	}

private:

	// コマンドリスト
	ComPtr<ID3D12GraphicsCommandList6> m_pCmdList;	

private:
	CommandList		(const CommandList&) = delete;
	void operator = (const CommandList&) = delete;
};