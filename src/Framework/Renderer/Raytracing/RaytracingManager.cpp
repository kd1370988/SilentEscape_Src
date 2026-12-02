#include "RaytracingManager.h"
#include "../RenderPass/ComputeSkinningPass/ComputeSkinningPass.h"

RaytracingManager::RaytracingManager(ID3D12Device5* pDevice)
	:m_pDevice5(pDevice)
{
}

void RaytracingManager::Build(ID3D12GraphicsCommandList6* pCmdList, const std::vector<Render::Item>& items, uint32_t frameIndex)
{
	if (items.empty())return;

	std::vector<D3D12_RAYTRACING_INSTANCE_DESC> instanceDescs;
	instanceDescs.reserve(items.size());

	// BLASのビルド
	for (const auto& item : items)
	{
		if (item.Type != Render::ItemType::Mesh || !item.Mesh) continue;

		bool isSkinned = (item.pSkinnedVertexBuffer != nullptr);

		BLASKey blasKey = { item.ObjectGUID,item.Mesh,item.StartIndex};

		bool isSkinnedUpdate = false;
		if(isSkinned)
		{
			if (m_blasMap.find(blasKey) != m_blasMap.end())
			{
				isSkinnedUpdate = true;
			}
		}
		else
		{
			if (m_blasMap.find(blasKey) != m_blasMap.end())continue;
		}

		auto vbView    = item.Mesh->GetVertexBufferView();
		auto ibView    = item.Mesh->GetIndexBufferView();
		UINT indexSize = (ibView.Format == DXGI_FORMAT_R32_UINT) ? 4 : 2;

		std::vector<D3D12_RAYTRACING_GEOMETRY_DESC> geoDescs(1);
		geoDescs[0].Type  = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
		geoDescs[0].Flags = D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE;

		if(isSkinned)
		{
			UINT stride = sizeof(ComputeSkinningPass::SkinnedVertex);

			// CSが書き込んだスキニング済みバッファを使用
			geoDescs[0].Triangles.VertexBuffer.StartAddress  = item.pSkinnedVertexBuffer->GetGPUVirtualAddress() + (item.BaseVertex * stride);
			geoDescs[0].Triangles.VertexBuffer.StrideInBytes = sizeof(ComputeSkinningPass::SkinnedVertex); // C++で定義した48バイト
		
			// スキニング時は BaseVertex オフセットはCS側で処理済み（もしくは0）と仮定
			geoDescs[0].Triangles.VertexCount  = item.Mesh->GetVerticesBuffer().GetCount() - item.BaseVertex;
			geoDescs[0].Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
		}
		else
		{
			// 既存の静的メッシュ用ロジック
			geoDescs[0].Triangles.VertexBuffer.StartAddress  = vbView.BufferLocation + (item.BaseVertex * vbView.StrideInBytes);
			geoDescs[0].Triangles.VertexBuffer.StrideInBytes = vbView.StrideInBytes;

			UINT totalVertices = vbView.SizeInBytes / vbView.StrideInBytes;
			geoDescs[0].Triangles.VertexCount  = totalVertices - item.BaseVertex;
			geoDescs[0].Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
		}

		geoDescs[0].Triangles.IndexBuffer = ibView.BufferLocation + (item.StartIndex * indexSize);
		geoDescs[0].Triangles.IndexCount  = item.IndexCount;
		geoDescs[0].Triangles.IndexFormat = ibView.Format;

		// ビルド用のサイズを算出
		D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS blasInputs = {};
		blasInputs.Type				= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
		blasInputs.Flags			= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
		blasInputs.pGeometryDescs	= geoDescs.data();
		blasInputs.NumDescs			= static_cast<UINT>(geoDescs.size());

		if (isSkinned)
		{
			blasInputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_ALLOW_UPDATE |
							   D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_BUILD;
			if (isSkinnedUpdate)
			{
				blasInputs.Flags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PERFORM_UPDATE;
			}
		}
		else
		{
			blasInputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
		}

		D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO blasPrebuildInfo = {};
		m_pDevice5->GetRaytracingAccelerationStructurePrebuildInfo(&blasInputs, &blasPrebuildInfo);

		// バッファの生成
		// BLASバッファ
		ComPtr<ID3D12Resource> blasBuffer = m_blasMap[blasKey];
		if (!blasBuffer || blasBuffer->GetDesc().Width < blasPrebuildInfo.ResultDataMaxSizeInBytes)
		{
			blasBuffer = CreateBuffer(
				m_pDevice5,
				blasPrebuildInfo.ResultDataMaxSizeInBytes,
				D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
				D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE);

			m_blasMap[blasKey] = blasBuffer;
		}

		// スクラッチバッファのサイズを取得
		UINT64 requiredScratchSize = isSkinnedUpdate ? blasPrebuildInfo.UpdateScratchDataSizeInBytes : blasPrebuildInfo.ScratchDataSizeInBytes;

		// スクラッチバッファ
		ComPtr<ID3D12Resource>& scratchBuffer = m_blasScratchMap[blasKey];
		if (!scratchBuffer || scratchBuffer->GetDesc().Width < requiredScratchSize)
		{
			scratchBuffer = CreateBuffer(
				m_pDevice5,
				requiredScratchSize,
				D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
				D3D12_RESOURCE_STATE_COMMON);
		}

		// GPUコマンド発行(BLASビルド)
		D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC blasBuildDesc = {};
		blasBuildDesc.Inputs							= blasInputs;
		blasBuildDesc.DestAccelerationStructureData		= blasBuffer->GetGPUVirtualAddress();
		blasBuildDesc.ScratchAccelerationStructureData	= scratchBuffer->GetGPUVirtualAddress();

		// アップデート時は更新元のデータを指定
		if(isSkinnedUpdate)
		{
			blasBuildDesc.SourceAccelerationStructureData = blasBuffer->GetGPUVirtualAddress();
		}

		pCmdList->BuildRaytracingAccelerationStructure(&blasBuildDesc, 0, nullptr);

	}

	// BLASビルド完了まで待つようのUAVバリアを張る
	D3D12_RESOURCE_BARRIER barrier = {};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
	pCmdList->ResourceBarrier(1, &barrier);

	// 配置情報からTLASを構築
	uint32_t geoDataOffset = 0;

	// GeometryDataを保管するリスト
	std::vector<RaytracingGeometryData> geoDataList;
	geoDataList.reserve(items.size());

	for (const auto& item : items)
	{
		if (item.Type != Render::ItemType::Mesh || !item.Mesh) continue;

		bool isSkinned = (item.pSkinnedVertexBuffer != nullptr);

		// 対応するBLASを取得
		BLASKey		    blasKey		= { item.ObjectGUID, item.Mesh,item.StartIndex};
		ID3D12Resource* blasBuffer	= m_blasMap[blasKey].Get();
		if (!blasBuffer)continue;

		const auto& subMeshes = item.Mesh->GetSubMeshes();
		if (subMeshes.empty())continue;

		D3D12_RAYTRACING_INSTANCE_DESC instDesc = {};

		DirectX::SimpleMath::Matrix wMat = DirectX::XMLoadFloat4x4(&item.WorldMat);
		DirectX::SimpleMath::Matrix tMat = DirectX::XMMatrixTranspose(wMat);
		memcpy(&instDesc.Transform, &tMat, sizeof(instDesc.Transform));

		instDesc.InstanceID				= geoDataOffset;
		instDesc.InstanceMask			= 0xFF;			// 全てのレイに衝突
		instDesc.Flags					= D3D12_RAYTRACING_INSTANCE_FLAG_NONE;
		instDesc.AccelerationStructure	= blasBuffer->GetGPUVirtualAddress();

		instDesc.InstanceContributionToHitGroupIndex = 0;

		instanceDescs.push_back(instDesc);

		// メッシュのデータを登録
		RaytracingGeometryData geoData = {};
		geoData.VertexBufferIndex	= isSkinned ? item.pSkinnedVertexBuffer->GetUAVDescriptorIndex() : item.Mesh->GetVertexBufferDescriptorIndex();
		geoData.IndexBufferIndex	= item.Mesh->GetIndexBufferDescriptorIndex();
		geoData.MaterialIndex		= item.MaterialID;
		geoData.IndexStart			= item.StartIndex;
		geoData.VertexOffset		= item.BaseVertex;
		geoDataList.push_back(geoData);
		geoDataOffset++;
	}

	// インスタンス情報を作成できなければリターン
	if (instanceDescs.empty())return;

	size_t currentElementCount = geoDataList.size();
	if (m_geometryDataBuffer[frameIndex].GetResource() == nullptr || m_geometryDataBuffer[frameIndex].GetCount() != currentElementCount)
	{
		auto pPool   = App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES);
		auto pDevice = App::GetInstance().GetGraphics().GetDevice();
		m_geometryDataBuffer[frameIndex].Init(pDevice, pPool, currentElementCount, sizeof(RaytracingGeometryData));
	}

	m_geometryDataBuffer[frameIndex].Update(geoDataList);

	// インスタンスバッファの作成と転送
	UINT64 instanceBufferSize = instanceDescs.size() * sizeof(D3D12_RAYTRACING_INSTANCE_DESC);

	if (!m_instanceDescBuffer[frameIndex] || m_instanceDescBuffer[frameIndex]->GetDesc().Width < instanceBufferSize)
	{
		m_instanceDescBuffer[frameIndex] = CreateBuffer(
			m_pDevice5,
			instanceBufferSize,
			D3D12_RESOURCE_FLAG_NONE,
			D3D12_RESOURCE_STATE_GENERIC_READ);
	}

	void* pMappedData = nullptr;
	m_instanceDescBuffer[frameIndex]->Map(0, nullptr, &pMappedData);
	if (pMappedData)
	{
		memcpy(pMappedData, instanceDescs.data(), instanceBufferSize);
		m_instanceDescBuffer[frameIndex]->Unmap(0, nullptr);
	}

	// TLASサイズ算出
	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS tlasInputs = {};
	tlasInputs.Type				= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
	tlasInputs.Flags			= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
	tlasInputs.InstanceDescs	= m_instanceDescBuffer[frameIndex]->GetGPUVirtualAddress();
	tlasInputs.NumDescs			= static_cast<UINT>(instanceDescs.size());
	tlasInputs.DescsLayout		= D3D12_ELEMENTS_LAYOUT_ARRAY;

	D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO tlasPrebuildInfo = {};
	m_pDevice5->GetRaytracingAccelerationStructurePrebuildInfo(&tlasInputs, &tlasPrebuildInfo);

	// TLAS用バッファの生成
	if (!m_tlas[frameIndex] || m_tlas[frameIndex]->GetDesc().Width < tlasPrebuildInfo.ResultDataMaxSizeInBytes)
	{
		m_tlas[frameIndex] = CreateBuffer(
			m_pDevice5,
			tlasPrebuildInfo.ResultDataMaxSizeInBytes,
			D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
			D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE);
	}

	if (!m_tlasScratch[frameIndex] || m_tlasScratch[frameIndex]->GetDesc().Width < tlasPrebuildInfo.ScratchDataSizeInBytes)
	{
		m_tlasScratch[frameIndex] = CreateBuffer(
			m_pDevice5,
			tlasPrebuildInfo.ScratchDataSizeInBytes,
			D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
			D3D12_RESOURCE_STATE_COMMON);
	}

	// GPUコマンドの発行(TLASビルド)
	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC tlasBuildDesc = {};
	tlasBuildDesc.Inputs							= tlasInputs;
	tlasBuildDesc.DestAccelerationStructureData		= m_tlas[frameIndex]->GetGPUVirtualAddress();
	tlasBuildDesc.ScratchAccelerationStructureData	= m_tlasScratch[frameIndex]->GetGPUVirtualAddress();

	pCmdList->BuildRaytracingAccelerationStructure(&tlasBuildDesc, 0, nullptr);

	// 再びUAVバリアを張ってTLASビルド完了まで待つ
	pCmdList->ResourceBarrier(1, &barrier);
}

ComPtr<ID3D12Resource> RaytracingManager::CreateBuffer(ID3D12Device5* pDevice, UINT64 size, D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES state)
{
	ComPtr<ID3D12Resource> pBuffer;

	D3D12_HEAP_PROPERTIES heapProps = {};
	heapProps.Type = (state == D3D12_RESOURCE_STATE_GENERIC_READ) ? D3D12_HEAP_TYPE_UPLOAD : D3D12_HEAP_TYPE_DEFAULT;

	D3D12_RESOURCE_DESC desc = {};
	desc.Dimension			 = D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width				 = size;
	desc.Height				 = 1;
	desc.DepthOrArraySize	 = 1;
	desc.MipLevels			 = 1;
	desc.Format				 = DXGI_FORMAT_UNKNOWN;
	desc.SampleDesc.Count	 = 1;
	desc.Layout				 = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	desc.Flags				 = flags;

	auto hr = pDevice->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&pBuffer));
	if (FAILED(hr))
	{
		assert(false && "Raytracing Buffer Create Error");
	}

	return pBuffer;
}

void RaytracingManager::ClearData()
{
	m_blasMap.clear();
	m_blasScratchMap.clear();
}
