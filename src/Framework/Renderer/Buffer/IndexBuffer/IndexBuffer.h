#pragma once

// ==========================
// Includes
// =========================
#include "../BaseBuffer/BaseBuffer.h"

// ==========================
// IndexBuffer Class
// ==========================
class IndexBuffer : public Buffer
{
public:

	bool CreateBuffer(ID3D12Device* pDevice, size_t size, const void* data);

	template<typename T>
	bool CreateBuffer(ID3D12Device* pDevice, const std::vector<T>& data)
	{
		return CreateBuffer(pDevice, sizeof(T) * data.size(), data.data());
	}

	const D3D12_INDEX_BUFFER_VIEW& GetView() const
	{
		return m_indexBufferView;
	}

	void Term() override;

	BufferType GetType() const override
	{
		return BufferType::Index;
	}

private:

	D3D12_INDEX_BUFFER_VIEW m_indexBufferView;
};