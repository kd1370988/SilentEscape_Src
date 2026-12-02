#pragma once
#include "../RWStructuredBuffer/RWStructuredBuffer.h"
#include "../../../Graphics/Graphics.h"
#include "../../FrameResource/FrameResource.h"

class BufferPool
{
public:

	BufferPool() = default;
	~BufferPool() { Term(); }

	void Init(ID3D12Device* pDevice, DescriptorPool* pResPool, Graphics::BUFFER_POOL_TYPE type)
	{
		m_pDevice	= pDevice;
		m_pResPool	= pResPool;
		m_type		= type;
	}

	std::shared_ptr<Buffer> AllocBuffer(size_t count, size_t stride)
	{
		if (m_type == Graphics::BUFFER_POOL_TYPE_CPU)
		{
			return AllocBuffer(count, stride, Buffer::BufferType::Structured);
		}
		else
		{
			return AllocBuffer(count, stride, Buffer::BufferType::RWStructured);
		}
	}

	std::shared_ptr<Buffer> AllocBuffer(size_t count, size_t stride,Buffer::BufferType type)
	{
		UpdateFreeList();

		for (auto it = m_freeList.begin(); it != m_freeList.end(); ++it)
		{
			auto& buffer = *it;

			if (buffer->GetType() != type)
			{
				continue;
			}

			if (buffer->GetCount() != count || buffer->GetStride() != stride)
			{
				continue;
			}

			auto result = buffer;

			std::swap(*it, m_freeList.back());
			m_freeList.pop_back();

			return result;
		}

		// 無ければ新規作成
		if (type == Buffer::BufferType::Structured)
		{
			auto buffer = std::make_shared<StructuredBuffer>();
			if (!buffer->Init(m_pDevice, m_pResPool, count, stride))
			{
				return nullptr;
			}
			return buffer;
		}
		else if (type == Buffer::BufferType::RWStructured)
		{
			auto buffer = std::make_shared<RWStructuredBuffer>();
			if (!buffer->Init(m_pDevice, m_pResPool, count, stride))
			{
				return nullptr;
			}
			return buffer;
		}

		assert(false && "Unknown BufferType");
		return nullptr;
	}

	void Free(std::shared_ptr<Buffer> pBuffer,FrameResource* pCurrFrameResource)
	{
		if (!pBuffer) return;

		m_pendingFree.push_back(std::move(pBuffer));
	}

	void Term()
	{
		m_freeList.clear();
		while (!m_stagedList.empty())
		{
			m_stagedList.pop();
		}
	}

	void ComitPendingFrees(uint64_t fenceValue)
	{
		for (auto& buffer : m_pendingFree)
		{
			m_stagedList.push({ std::move(buffer),fenceValue });
		}

		m_pendingFree.clear();
	}

private:

	void UpdateFreeList()
	{
		uint64_t completedFenceValue = App::GetInstance().GetRenderer().GetCompletedFenceValue();

		while (!m_stagedList.empty())
		{
			// GPUがバッファの描画を終えていれば再利用可能にする
			if (m_stagedList.front().FenceValue <= completedFenceValue)
			{
				m_freeList.push_back(m_stagedList.front().pBuffer);
				m_stagedList.pop();
			}
			else
			{
				break;
			}
		}
	}

	struct StagedBuffer 
	{
		std::shared_ptr<Buffer> pBuffer;
		uint64_t FenceValue;
	};

	std::vector<std::shared_ptr<Buffer>> m_freeList;
	std::vector<std::shared_ptr<Buffer>> m_pendingFree;
	std::queue<StagedBuffer>			 m_stagedList;
	ID3D12Device*						 m_pDevice	= nullptr;
	DescriptorPool*						 m_pResPool = nullptr;
	Graphics::BUFFER_POOL_TYPE			 m_type		= Graphics::BUFFER_POOL_TYPE_CPU;
};