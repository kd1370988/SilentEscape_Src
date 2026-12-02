#pragma once

// ==========================
// Includes
// =========================
#include "../BaseBuffer/BaseBuffer.h"

// ==========================
// VertexBuffer Class
// ==========================
class VertexBuffer : public Buffer
{
public:

	bool CreateBuffer(ID3D12Device* pDevice, size_t size, const void* data, size_t stride);

	template<typename T>
	bool CreateBuffer(ID3D12Device* pDevice, size_t count, const T* pData = nullptr)
	{
		return CreateBuffer(pDevice, sizeof(T) * count, static_cast<const void*>(pData),sizeof(T));
	}

	// データ更新
	void UpdateRaw(const void* pData, size_t dataSize);

	const D3D12_VERTEX_BUFFER_VIEW& GetView() const
	{
		return m_vertexBufferView;
	}

	void Term() override;

	BufferType GetType() const override
	{
		return BufferType::Vertex;
	}

private:

	void* m_pMappedData = nullptr;

	D3D12_VERTEX_BUFFER_VIEW m_vertexBufferView = {};
};