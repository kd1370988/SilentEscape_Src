#pragma once
// ==========================
// Includes
// ==========================

// ==========================
// BaseBuffer Class
// ==========================
class Buffer
{
public:

	enum class BufferType
	{
		Constant,
		Index,
		Vertex,
		Structured,
		RWStructured,
	};

	Buffer()		  = default;
	virtual ~Buffer() = default;

	virtual void UpdateRaw(const void* pData, size_t dataSize) {}

	virtual void Term() {}

	// リソースを取得
	ID3D12Resource* GetResource() const { return m_bufferResource.Get(); };

	virtual uint32_t GetCount() const { return 0; }
	virtual uint32_t GetStride() const { return 0; }
	virtual uint32_t GetSRVDescriptorIndex() const { return 0xFFFFFFFF; }
	virtual uint32_t GetUAVDescriptorIndex() const { return 0xFFFFFFFF; }

	virtual D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const
	{
		return m_bufferResource.Get()->GetGPUVirtualAddress();
	}

	// 状態の取得設定
	D3D12_RESOURCE_STATES GetCurrentState() const { return m_currentState; }
	void SetCurrentState(D3D12_RESOURCE_STATES state) { m_currentState = state; }

	// バッファのタイプを取得
	virtual BufferType GetType() const = 0;

protected:

	ComPtr<ID3D12Resource> m_bufferResource;

	// 状態
	D3D12_RESOURCE_STATES m_currentState = D3D12_RESOURCE_STATE_COMMON;
};