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
// DepthTarget class
// =================================
class DepthTarget
{
public:

	DepthTarget();
	~DepthTarget();

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="pDevice">デバイス</param>
	/// <param name="pPoolDSV">ディスクリプタプール</param>
	/// <param name="width">横</param>
	/// <param name="height">縦</param>
	/// <param name="format">ピクセルフォーマット</param>
	/// <returns>true:初期化成功  false:初期化失敗</returns>
	bool Init(
		ID3D12Device* pDevice,
		DescriptorPool* pPoolDSV,
		DescriptorPool* pPoolSRV,
		uint32_t width,
		uint32_t height,
		DXGI_FORMAT format,
		float clearDepth,
		uint8_t clearStencil);

	/// <summary>
	/// 終了処理
	/// </summary>
	void Term();

	/// <summary>
	/// ディスクリプタハンドルの取得(DSV)
	/// </summary>
	/// <returns>ディスクリプタハンドル</returns>
	const DescriptorHandle& GetHandleDSV() const;

	/// <summary>
	/// ディスクリプタハンドルの取得(SRV)
	/// </summary>
	/// <returns>ディスクリプタハンドル</returns>
	const DescriptorHandle& GetHandleSRV() const;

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
	/// 深度ステンシルビューの設定を取得
	/// </summary>
	/// <returns>深度ステンシルビューの設定</returns>
	D3D12_DEPTH_STENCIL_VIEW_DESC GetDSVDesc() const;

	/// <summary>
	/// シェーダリソースビューの設定を取得
	/// </summary>
	/// <returns>シェーダリソースビューの設定</returns>
	D3D12_SHADER_RESOURCE_VIEW_DESC GetSRVDesc() const;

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

	float GetClearDepth() const
	{
		return m_clearDepth;
	}
	DXGI_FORMAT GetFormat() const
	{
		return m_dsvDesc.Format;
	}

	uint32_t GetWidth()
	{
		return m_width;
	}
	uint32_t GetHeight()
	{
		return m_height;
	}

private:

	ComPtr<ID3D12Resource>			m_pTarget;		// リソース
	DescriptorHandle				m_handleDSV;	// ディスクリプタハンドル
	std::optional<DescriptorHandle>	m_handleSRV;
	DescriptorPool*					m_pPoolDSV;		// ディスクリプタプール
	DescriptorPool*					m_pPoolSRV;
	D3D12_DEPTH_STENCIL_VIEW_DESC	m_dsvDesc;		// 深度ステンシルビューの設定
	D3D12_SHADER_RESOURCE_VIEW_DESC m_srvDesc;
	float							m_clearDepth;
	uint8_t							m_clearStencil;
	uint32_t						m_width;
	uint32_t						m_height;

	D3D12_RESOURCE_STATES			m_resourceState;	// 現在のリソース状態

private:
	DepthTarget		(const DepthTarget&) = delete;
	void operator = (const DepthTarget&) = delete;
};