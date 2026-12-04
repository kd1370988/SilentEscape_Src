#pragma once

// ==========================
// Includes
// ==========================
#include "../BaseBuffer/BaseBuffer.h"
#include "../../../Graphics/DescriptorPool/DescriptorPool.h"

class DescriptorHandle;
class DescriptorPool;

class RWStructuredBuffer : public Buffer
{
public:

	RWStructuredBuffer() = default;
	~RWStructuredBuffer() { Term(); }

	// 初期化
	bool Init(
		ID3D12Device* pDevice,
		DescriptorPool* pPool,
		size_t			elementCount,
		size_t			stride);

	// 終了処理
	void Term();

	// ハンドルを取得
	D3D12_GPU_DESCRIPTOR_HANDLE GetSRVHandleGPU() const { return m_srvHandle.m_handleGPU; };
	D3D12_GPU_DESCRIPTOR_HANDLE GetUAVHandleGPU() const { return m_uavHandle.m_handleGPU; }

	// インデックス取得
	uint32_t GetSRVDescriptorIndex() const override { return m_srvHandle.GetIndex(); }
	uint32_t GetUAVDescriptorIndex() const override { return m_uavHandle.GetIndex(); }

	uint32_t GetCount() const override { return static_cast<uint32_t>(m_count); }
	uint32_t GetStride() const override { return static_cast<uint32_t>(m_stride); }

	BufferType GetType() const override
	{
		return BufferType::RWStructured;
	}

private:

	DescriptorHandle	m_srvHandle;	// 読み込み用
	DescriptorHandle	m_uavHandle;	// 書き込み用

	size_t m_count = 0;
	size_t m_stride = 0;

public:

	// コピー禁止
	RWStructuredBuffer			  (const RWStructuredBuffer&) = delete;
	RWStructuredBuffer& operator= (const RWStructuredBuffer&) = delete;
};