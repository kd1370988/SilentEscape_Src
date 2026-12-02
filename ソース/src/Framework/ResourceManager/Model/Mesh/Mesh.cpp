// ==========================
// Includes
// ==========================
#include "Mesh.h"

bool Mesh::Init
(
	ID3D12Device* pDevice,
	DescriptorPool* pPool,
	const ResMesh& resource,
	DirectX::ResourceUploadBatch& batch
)
{
	if (pDevice == nullptr || pPool == nullptr)
	{
		return false;
	}

	std::vector<MeshVertex>			allVertices;
	std::vector<uint32_t>			allUniqueIndices;
	std::vector<ResMeshletTriangle> allTriangles;
	std::vector<ResMeshlet>			allMeshlets;
	std::vector<uint32_t>			allStandardIndices;
	std::vector<ResMeshletBounds>	allMeshletBounds;

	m_subMeshes.clear();

	for (const auto& resPrim : resource.Primitives)
	{
		SubMesh sub;
		sub.MaterialId			= resPrim.MaterialId;
		sub.IndexStart			= static_cast<uint32_t>(allStandardIndices.size());
		sub.IndexCount			= static_cast<uint32_t>(resPrim.Indices.size());
		sub.BaseVertex			= static_cast<int32_t> (allVertices.size());
		sub.StartMeshletIndex	= static_cast<uint32_t>(allMeshlets.size());
		sub.MeshletCount		= static_cast<uint32_t>(resPrim.Meshlets.size());

		uint32_t vertexOffset		= static_cast<uint32_t>(allVertices.size());
		uint32_t triangleOffset		= static_cast<uint32_t>(allTriangles.size());
		uint32_t uniqueIndexOffset	= static_cast<uint32_t>(allUniqueIndices.size());

		allVertices.insert(allVertices.end(), resPrim.Vertices.begin(), resPrim.Vertices.end());
		allTriangles.insert(allTriangles.end(), resPrim.MeshletTriangles.begin(), resPrim.MeshletTriangles.end());

		allMeshletBounds.insert(allMeshletBounds.end(), resPrim.MeshletBounds.begin(), resPrim.MeshletBounds.end());

		for (auto idx : resPrim.Indices)
		{
			allStandardIndices.push_back(idx);
		}

		for (auto uidx : resPrim.UniqueVertexIndices)
		{
			allUniqueIndices.push_back(uidx + vertexOffset);
		}

		for (auto ml : resPrim.Meshlets)
		{
			ml.VertexOffset	   += uniqueIndexOffset;
			ml.PrimitiveOffset += triangleOffset;
			allMeshlets.push_back(ml);
		}

		m_subMeshes.push_back(sub);
	}

	bool success = true;

	success &= m_vertices.Init(pDevice, pPool, (uint32_t)allVertices.size(), sizeof(MeshVertex), allVertices.data(), batch);
	success &= m_standardIndices.Init(pDevice, pPool, (uint32_t)allStandardIndices.size(), sizeof(uint32_t), allStandardIndices.data(), batch);

	success &= m_uniqueVertexIndices.Init(pDevice, pPool, (uint32_t)allUniqueIndices.size(), sizeof(uint32_t), allUniqueIndices.data(), batch);
	success &= m_primitiveIndices.Init(pDevice, pPool, (uint32_t)allTriangles.size(), sizeof(ResMeshletTriangle), allTriangles.data(), batch);
	success &= m_meshlests.Init(pDevice, pPool, (uint32_t)allMeshlets.size(), sizeof(ResMeshlet), allMeshlets.data(), batch);

	success &= m_meshletBounds.Init(pDevice, pPool, (uint32_t)allMeshletBounds.size(), sizeof(ResMeshletBounds), allMeshletBounds.data(), batch);

	m_meshletCount = (uint32_t)allMeshlets.size();
	m_indexCount   = (uint32_t)allStandardIndices.size();

	if (success)
	{
		m_vbView.BufferLocation = m_vertices.GetResource()->GetGPUVirtualAddress();
		m_vbView.SizeInBytes	= static_cast<UINT>(m_vertices.GetCount() * sizeof(MeshVertex));
		m_vbView.StrideInBytes	= sizeof(MeshVertex);

		m_ibView.BufferLocation = m_standardIndices.GetResource()->GetGPUVirtualAddress();
		m_ibView.SizeInBytes	= static_cast<UINT>(m_standardIndices.GetCount() * sizeof(uint32_t));
		m_ibView.Format			= DXGI_FORMAT_R32_UINT;

		if (!resource.Primitives.empty())
		{
			// 最初のプリミティブのAABBで初期化
			m_localAABB = resource.Primitives[0].BoundingBox;

			// 2つ目以降のプリミティブのAABBを結合
			for (size_t i = 1; i < resource.Primitives.size(); ++i)
			{
				DirectX::BoundingBox::CreateMerged(m_localAABB, m_localAABB, resource.Primitives[i].BoundingBox);
			}
		}
	}

	return success;
}

void Mesh::Term()
{
	m_vertices.Term();
	m_standardIndices.Term();
	m_uniqueVertexIndices.Term();
	m_primitiveIndices.Term();
	m_meshlests.Term();
	m_meshletBounds.Term();
	m_localAABB = {};
	m_subMeshes.clear();
}