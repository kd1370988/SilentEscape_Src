#pragma once

// ==========================
// Includes
// ==========================

// ==========================
// Pool Class
// ==========================
template<typename T>
class Pool
{
public:

	struct Deleter
	{
		Pool* m_pPool;
		void operator()(T* p) const
		{
			m_pPool->Free(p);
		}
	};

	Pool()
		:m_pBuffer(nullptr)
		, m_pActive(nullptr)
		, m_pFree(nullptr)
		, m_capacity(0)
		, m_count(0)
	{}

	~Pool()
	{
		Term();
	}

	bool Init(uint32_t count)
	{
		std::lock_guard<std::mutex> lock(m_mutex);

		if (count == 0) 
		{
			return false;
		}

		// キャパシティーを記録
		m_capacity = count;

		// メモリ確保
		m_pBuffer = static_cast<uint8_t*>(::operator new(sizeof(Item) * (count + 2),std::align_val_t(alignof(Item))));
		if (!m_pBuffer)
		{
			return false;
		}

		// 確保したメモリにItemを構築
		for (uint32_t i = 0; i < count + 2; ++i)
		{
			new (GetItem(i)) Item();
		}

		m_pActive = GetItem(0);
		m_pActive->pNext = m_pActive;
		m_pActive->pPrev = m_pActive;

		// フリーリストの構築
		m_pFree = GetItem(1);
		for (uint32_t i = 2; i < count + 1; ++i)
		{
			GetItem(i)->pNext = GetItem(i + 1);
			GetItem(i)->Index = i - 2;
		}

		GetItem(count + 1)->pNext = nullptr;
		GetItem(count + 1)->Index = count - 1;

		m_pFree->pNext = GetItem(2);
		m_count = 0;

		return true;
	}

	void Term()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (!m_pBuffer)
		{
			return;
		}

		// 破棄
		for (uint32_t i = 0; i < m_capacity + 2; ++i)
		{
			GetItem(i)->~Item();
		}
		
		::operator delete(m_pBuffer, std::align_val_t(alignof(Item)));
		m_pBuffer = nullptr;
		m_pActive = nullptr;
		m_pFree = nullptr;
		m_capacity = 0;
		m_count = 0;
	}

	T* Alloc(std::function<void(uint32_t, T*)> func = nullptr)
	{
		std::lock_guard<std::mutex> lock(m_mutex);

		if (m_pFree->pNext == nullptr || m_count >= m_capacity)
		{
			return nullptr;
		}

		Item* item = m_pFree->pNext;
		m_pFree->pNext = item->pNext;

		new (&item->Value) T();
		item->IsActive = true;

		item->pNext = m_pActive->pNext;
		item->pPrev = m_pActive;
		m_pActive->pNext->pPrev = item;
		m_pActive->pNext = item;

		m_count++;

		// 初期化の必要があれば呼び出す
		if (func)
		{
			func(item->Index, &item->Value);
		}

		return &item->Value;
	}

	std::unique_ptr<T, Deleter> AllocSmart()
	{
		T* ptr = Alloc();
		return std::unique_ptr<T, Deleter>(ptr, Deleter{ this });
	}

	void Free(T* pValue)
	{
		if (!pValue)
		{
			return;
		}

		std::lock_guard<std::mutex> lock(m_mutex);

		Item* item = reinterpret_cast<Item*>(reinterpret_cast<uint8_t*>(pValue) - offsetof(Item, Value));

		assert(item->IsActive && "Double free detected");
		assert(IsInRange(item) && "Pointer is not from this pool");

		item->pPrev->pNext = item->pNext;
		item->pNext->pPrev = item->pPrev;

		item->Value.~T();
		item->IsActive = false;

		item->pNext = m_pFree->pNext;
		m_pFree->pNext = item;

		m_count--;
	}

	T* GetValueFromIndex(uint32_t index)
	{
		assert(index < m_capacity);
		return &GetItem(index + 2)->Value;
	}

	uint32_t GetSize() const
	{
		return m_capacity;
	}

	uint32_t GetUsedCount() const
	{
		return m_count;
	}

	uint32_t GetAvailableCount() const
	{
		return m_capacity - m_count;
	}

private:

	// ==========================
	// Item Struct
	// ==========================
	struct Item
	{
		T			Value{};
		uint32_t	Index	 = 0;
		Item*		pNext	 = nullptr;
		Item*		pPrev	 = nullptr;
		bool		IsActive = false;
	};

	Item* GetItem(uint32_t index)
	{
		assert(index <= m_capacity + 1);
		return reinterpret_cast<Item*>(m_pBuffer + sizeof(Item) * index);
	}

	bool IsInRange(Item* item)
	{
		return (item >= GetItem(2) && item <= GetItem(m_capacity + 1));
	}

	uint8_t*	m_pBuffer;
	Item*		m_pActive;
	Item*		m_pFree;
	uint32_t	m_capacity;
	uint32_t	m_count;
	std::mutex	m_mutex;

private:
	Pool		  (const Pool&) = delete;
	void operator=(const Pool&) = delete;
};