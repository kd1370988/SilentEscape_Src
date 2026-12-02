#pragma once

//=======================
// Includes
//=======================
#include <optional>
#include "ResMesh.h"
#include "../../../Renderer/Buffer/IndexBuffer/IndexBuffer.h"
#include "../../../Renderer/Buffer/VertexBuffer/VertexBuffer.h"
#include "../../../Renderer/Buffer/StructuredBuffer/StructuredBuffer.h"

struct MeshDescriptorEntry
{
	uint32_t	ParamIndex;
	bool		DescriptorTable;
};

struct MeshDescriptorSetting
{
	MeshDescriptorEntry Vertices;
	MeshDescriptorEntry UniqueVertexIndices;
	MeshDescriptorEntry PrimitiveIndices;
	MeshDescriptorEntry Meshlets;
};

struct SubMesh
{
	uint32_t MaterialId		   = 0;
	uint32_t IndexStart		   = 0;
	uint32_t IndexCount		   = 0;
	int32_t  BaseVertex		   = 0;
	uint32_t MeshletCount	   = 0;
	uint32_t StartMeshletIndex = 0;
};

// ========================
// Mesh class
// ========================
class Mesh
{
public:

	Mesh() = default;
	~Mesh() { Term(); }

	/// <summary>
	/// メッシュシェーダーパイプラインとして初期化処理
	/// </summary>
	/// <param name="pDevice">デバイス</param>
	/// <param name="pPool">ディスクリプタプール</param>
	/// <param name="resource">リソースメッシュ</param>
	/// <param name="batch">更新バッチ</param>
	/// <returns>true:初期化成功  false:初期化失敗</returns>
	bool Init(
		ID3D12Device* pDevice, 
		DescriptorPool* pPool,
		const ResMesh& resource, 
		DirectX::ResourceUploadBatch& batch);

	/// <summary>
	/// 終了処理
	/// </summary>
	void Term();

	// データ取得
	const std::vector<SubMesh>&	 GetSubMeshes() const { return m_subMeshes; }

	// データ設定
	void SetSubMeshes(std::vector<SubMesh>&& s) { m_subMeshes = std::move(s); }

	// 名前取得設定
	void SetName(const std::string& name) { m_name = name; }
	const std::string& GetName() const { return m_name; }

	// シェーダーID登録・取得
	void SetVSID(uint32_t id) { m_vsID = id; }
	uint32_t GetVSID() const  { return m_vsID; }

	void SetMSID(uint32_t id) { m_msID = id; }
	uint32_t GetMSID() const  { return m_msID; }

	void SetASID(uint32_t id) { m_asID = id; }
	uint32_t GetASID() const  { return m_asID; }

	// ラスタライザ用
	D3D12_VERTEX_BUFFER_VIEW GetVertexBufferView() const { return m_vbView; }
	D3D12_INDEX_BUFFER_VIEW  GetIndexBufferView() const  { return m_ibView; }
	uint32_t				 GetIndexCount() const
	{
		return m_indexCount;
	}

	// メッシュシェーダー用
	const StructuredBuffer& GetVerticesBuffer()			const { return m_vertices;			  }
	const StructuredBuffer& GetUniqueIndeicesBuffer()	const { return m_uniqueVertexIndices; }
	const StructuredBuffer& GetPrimitiveIndicesBuffer() const {	return m_primitiveIndices;	  }
	const StructuredBuffer& GetMeshletsBuffer()			const {	return m_meshlests;			  }
	uint32_t				GetMeshletCount()			const { return m_meshletCount;		  }

	const StructuredBuffer& GetMeshletBoundsBuffer() const { return m_meshletBounds; }

	const DirectX::BoundingBox& GetLocalAABB() const { return m_localAABB; }
	void SetLocalAABB(const DirectX::BoundingBox& aabb) { m_localAABB = aabb; }

	// レイトレーシング用
	uint32_t GetVertexBufferDescriptorIndex() const { return m_vertices.GetSRVDescriptorIndex();		 }
	uint32_t GetIndexBufferDescriptorIndex()  const { return m_standardIndices.GetSRVDescriptorIndex(); }

	D3D12_GPU_VIRTUAL_ADDRESS GetVertexBufferGPUAddress() const { return m_vertices.GetResource()->GetGPUVirtualAddress();		  }
	D3D12_GPU_VIRTUAL_ADDRESS GetIndexBufferGPUAddress() const  { return m_standardIndices.GetResource()->GetGPUVirtualAddress(); }

private:

	std::string				m_name;				// メッシュ名
	std::vector<SubMesh>	m_subMeshes;		// メッシュ情報
	uint32_t				m_indexCount;		// インデックス数
	uint32_t				m_meshletCount;		// メッシュレット数

	D3D12_VERTEX_BUFFER_VIEW m_vbView = {};
	D3D12_INDEX_BUFFER_VIEW  m_ibView = {};

	StructuredBuffer m_vertices;			// 頂点バッファ
	StructuredBuffer m_standardIndices;		// 標準インデクスバッファ

	StructuredBuffer m_uniqueVertexIndices;	// ユニーク頂点インデックスバッファ
	StructuredBuffer m_primitiveIndices;	// プリミティブインデックスバッファ
	StructuredBuffer m_meshlests;			// メッシュレット

	// カリング用バウンディングデータ
	StructuredBuffer m_meshletBounds;
	DirectX::BoundingBox m_localAABB = {};

	uint32_t m_vsID = 0;
	uint32_t m_msID = 0;
	uint32_t m_asID = 0;

private:
	Mesh			(const Mesh&) = delete;     // アクセス禁止
	void operator = (const Mesh&) = delete;     // アクセス禁止
};