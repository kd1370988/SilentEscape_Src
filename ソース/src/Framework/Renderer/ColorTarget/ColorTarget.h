#pragma once

// ==========================
// Includes
// ==========================
#include <optional>
#include "../../Graphics/DescriptorPool/DescriptorPool.h"

// =================================
// Forward Declarations
// =================================

// =================================
// ColorTarget class
// =================================
class ColorTarget
{
public:

	ColorTarget();
	~ColorTarget();

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="pDevice">デバイス</param>
	/// <param name="pPoolRTV">ディスクリプタプール</param>
	/// <param name="width">横</param>
	/// <param name="height">縦</param>
	/// <param name="format">ピクセルフォーマット</param>
	/// <returns>true:初期化成功  false:初期化失敗</returns>
	bool Init(
		ID3D12Device*	pDevice,
		DescriptorPool* pPoolRTV,
		DescriptorPool* pPoolRES,
		uint32_t		width,
		uint32_t		height,
		DXGI_FORMAT		format,
		float			clearValue[4],
		bool			isSRGB,
		bool			createUAV = false);

	/// <summary>
	/// バックバッファから初期化処理を行う
	/// </summary>
	/// <param name="pDevice">デバイス</param>
	/// <param name="pPoolRTV">ディスクリプタプール</param>
	/// <param name="index">バックバッファ番号</param>
	/// <param name="pSwapChain">スワップチェイン</param>
	/// <returns>true:初期化成功  false:初期化失敗</returns>
	bool InitFromBackBuffer(
		ID3D12Device*	pDevice,
		DescriptorPool* pPoolRTV,
		bool			useSRGB,
		uint32_t		index,
		IDXGISwapChain* pSwapChain);

	/// <summary>
	/// 終了処理
	/// </summary>
	void Term();

	/// <summary>
	/// ディスクリプタハンドルを取得(RTV)
	/// </summary>
	/// <returns>ディスクリプタハンドル</returns>
	const DescriptorHandle& GetHandleRTV() const;

	/// <summary>
	/// ディスクリプタハンドルを取得(SRV)
	/// </summary>
	/// <returns></returns>
	const DescriptorHandle& GetHandleSRV() const;

	/// <summary>
	/// ディスクリプタハンドルを取得(UAV)
	/// </summary>
	/// <returns></returns>
	const DescriptorHandle& GetHandleUAV() const;

	/// <summary>
	/// リソースを取得
	/// </summary>
	/// <returns>リソース</returns>
	ID3D12Resource* GetResource() const;

	/// <summary>
	/// リソース設定を取得
	/// </summary>
	/// <returns>リソース設定</returns>
	D3D12_RESOURCE_DESC GetDesc() const;

	/// <summary>
	/// レンダーターゲットビューの設定を取得
	/// </summary>
	/// <returns>レンダーターゲットビューの設定</returns>
	D3D12_RENDER_TARGET_VIEW_DESC GetRTVDesc() const;

	/// <summary>
	/// シェーダリソースビューの設定を取得
	/// </summary>
	/// <returns></returns>
	D3D12_SHADER_RESOURCE_VIEW_DESC GetSRVDesc() const;

	/// <summary>
	/// UAVビューの設定を取得
	/// </summary>
	/// <returns></returns>
	D3D12_UNORDERED_ACCESS_VIEW_DESC GetUAVDesc() const;

	/// <summary>
	/// ビューをクリア
	/// </summary>
	/// <param name="pCmdList">コマンドリスト</param>
	void ClearView(ID3D12GraphicsCommandList* pCmdList);

	/// <summary>
	/// リソースの状態を遷移
	/// </summary>
	/// <param name="pCmd">コマンドリスト</param>
	/// <param name="newState">次の状態</param>
	void Transition(ID3D12GraphicsCommandList* pCmdList, D3D12_RESOURCE_STATES newState);

	const float* GetClearColor() const
	{
		return m_clearColor;
	}
	DXGI_FORMAT GetFormat() const
	{
		return m_rtvDesc.Format;
	}

private:

	ComPtr<ID3D12Resource>			 m_pTarget;		// リソース
	DescriptorHandle				 m_handleRTV;	// ディスクリプタハンドル
	std::optional<DescriptorHandle>	 m_handleSRV;
	std::optional<DescriptorHandle>  m_handleUAV;
	DescriptorPool*					 m_pPoolRTV;	// ディスクリプタプール
	DescriptorPool*					 m_pPoolSRV;
	D3D12_RENDER_TARGET_VIEW_DESC	 m_rtvDesc;		// レンダーターゲットビューの構成
	D3D12_SHADER_RESOURCE_VIEW_DESC  m_srvDesc;
	D3D12_UNORDERED_ACCESS_VIEW_DESC m_uavDesc;
	D3D12_RESOURCE_STATES			 m_resourceState ;	// リソースの状態
	float							 m_clearColor[4];

private:
	ColorTarget		(const ColorTarget&) = delete;
	void operator = (const ColorTarget&) = delete;
};