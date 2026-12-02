#pragma once

// ==========================
// Includes
// ==========================
#include <ResourceUploadBatch.h>
#include "../BaseBuffer/BaseBuffer.h"
#include "../../../Graphics/DescriptorPool/DescriptorPool.h"

class DescriptorHandle;
class DescriptorPool;

class StructuredBuffer : public Buffer
{
public:

	StructuredBuffer() = default;
	~StructuredBuffer() { Term(); }

	// 初期化
	bool Init(
		ID3D12Device*	pDevice,
		DescriptorPool* pPool,
		size_t			elementCount,
		size_t			stride);

	bool Init(
		ID3D12Device*					pDevice,
		DescriptorPool*					pPool,
		uint32_t						count,
		uint32_t						stride,
		const void*						data,
		DirectX::ResourceUploadBatch&	batch);

	template<typename T>
	void Update(const std::vector<T>& pData)
	{
		UpdateRaw(pData.data(), sizeof(T) * pData.size());
	}

	// データ更新
	void UpdateRaw(const void* pData, size_t dataSize) override;

	// 終了処理
	void Term();

	// リソースを取得
	ID3D12Resource* GetResource() const { return m_bufferResource.Get(); };

	// SRVハンドルを取得
	D3D12_GPU_DESCRIPTOR_HANDLE GetHandleGPU() const { return m_srvHandle.m_handleGPU; };

	uint32_t GetCount() const override { return (uint32_t)m_count; }
	uint32_t GetStride() const override { return (uint32_t)m_stride; }

	uint32_t GetSRVDescriptorIndex() const override { return m_srvHandle.GetIndex(); }

	BufferType GetType() const override
	{
		return BufferType::Structured;
	}

private:

	DescriptorHandle		m_srvHandle;

	size_t m_count		 = 0;
	size_t m_stride		 = 0;
	void*  m_pMappedData = nullptr;

public:

	// コピー禁止
	StructuredBuffer			(const StructuredBuffer&) = delete;
	StructuredBuffer& operator= (const StructuredBuffer&) = delete;
};