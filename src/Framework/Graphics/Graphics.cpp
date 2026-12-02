// ==========================
// Includes
// ==========================
#include "Graphics.h"
#include <algorithm>
#include "../Renderer/Buffer/BufferPool/BufferPool.h"

// ==========================
// namespace
// ==========================
namespace
{
	inline int ConputeIntersectionArea
	(
		int ax1, int ay1, int ax2, int ay2,
		int bx1, int by1, int bx2, int by2)
	{
		return std::max(0, std::min(ax2, bx2) - std::max(ax1, by1))
			* std::max(0, std::min(ay2, by2) - std::max(ay1, by1));
	}
}

Graphics::Graphics()
{
}

Graphics::~Graphics()
{
}

bool Graphics::IsSupportRaytracing() const
{
	return m_isFeatureFlags.Raytracing;
}

bool Graphics::IsSupportMeshShader() const
{
	return m_isFeatureFlags.MeshShader;
}

DescriptorPool* Graphics::GetDescriptorPool(POOL_TYPE type)
{
	return m_descriptorPool[type];
}

BufferPool* Graphics::GetBufferPool(BUFFER_POOL_TYPE type)
{
	return m_spBufferPool[type].get();
}

bool Graphics::IsSupportHDR() const
{
	return m_supportHDR;
}

float Graphics::GetMaxLuminance() const
{
	return m_maxLuminance;
}

float Graphics::GetMinLuminance() const
{
	return m_minLuminance;
}

void Graphics::CheckSupportHDR()
{
	// 何も作られていない場合は処理しない
	if (m_pFactory == nullptr || m_pDevice == nullptr)
	{
		return;
	}

	HRESULT hr = S_OK;

	// ウィンドウ領域を取得
	RECT rect;
	GetWindowRect(m_hWnd, &rect);

	if (m_pFactory->IsCurrent() == false)
	{
		m_pFactory.Reset();
		hr = CreateDXGIFactory2(0, IID_PPV_ARGS(m_pFactory.GetAddressOf()));
		if (FAILED(hr))
		{
			return;
		}
	}

	ComPtr<IDXGIAdapter1> pAdapter;
	hr = m_pFactory->EnumAdapters1(0, pAdapter.GetAddressOf());
	if (FAILED(hr))
	{
		return;
	}

	UINT i = 0;
	ComPtr<IDXGIOutput> currentOutput;
	ComPtr<IDXGIOutput> bestOutput;
	int bestIntersectArea = -1;

	// 各ディスプレイを調べる
	while (pAdapter->EnumOutputs(i, &currentOutput) != DXGI_ERROR_NOT_FOUND)
	{
		auto ax1 = rect.left;
		auto ay1 = rect.top;
		auto ax2 = rect.right;
		auto ay2 = rect.bottom;

		// ディスプレイの設定を取得
		DXGI_OUTPUT_DESC desc;
		hr = currentOutput->GetDesc(&desc);
		if (FAILED(hr))
		{
			return;
		}

		auto bx1 = desc.DesktopCoordinates.left;
		auto by1 = desc.DesktopCoordinates.top;
		auto bx2 = desc.DesktopCoordinates.right;
		auto by2 = desc.DesktopCoordinates.bottom;

		// 領域が一致するか調べる
		int intersectArea = ConputeIntersectionArea(ax1, ay1, ax2, ay2, bx1, by1, bx2, by2);
		if (intersectArea > bestIntersectArea)
		{
			bestOutput		  = currentOutput;
			bestIntersectArea = intersectArea;
		}

		i++;
	}

	// 一番適しているディスプレイ
	ComPtr<IDXGIOutput6> pOutput6;
	hr = bestOutput.As(&pOutput6);
	if (FAILED(hr))
	{
		return;
	}

	// 出力設定を取得
	DXGI_OUTPUT_DESC1 desc1;
	hr = pOutput6->GetDesc1(&desc1);
	if (FAILED(hr))
	{
		return;
	}

	// 色空間が ITU-R BT.2100 PQ をサポートしているか
	m_supportHDR   = (desc1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020);
	m_maxLuminance = desc1.MaxLuminance;
	m_minLuminance = desc1.MinLuminance;
}

bool Graphics::InitD3D()
{
#if defined(_DEBUG)
	{
		ComPtr<ID3D12Debug> pDebug;
		auto hr = D3D12GetDebugInterface(IID_PPV_ARGS(&pDebug));

		// デバッグレイヤーを有効化
		if (SUCCEEDED(hr))
		{
			pDebug->EnableDebugLayer();
		}

		ComPtr<ID3D12Debug1> debugController1;

		if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController1))))
		{
			debugController1->SetEnableGPUBasedValidation(TRUE);
		}

		ComPtr<ID3D12DeviceRemovedExtendedDataSettings> pDredSettings;

		if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(pDredSettings.GetAddressOf()))))
		{
			pDredSettings->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);

			pDredSettings->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
		}

	}
#endif

	ComPtr<IDXGIFactory6> pFactory;
	CreateDXGIFactory1(IID_PPV_ARGS(&pFactory));

	ComPtr<IDXGIAdapter1> pHighPerformanceAdapter;

	pFactory->EnumAdapterByGpuPreference(
		0,
		DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
		IID_PPV_ARGS(&pHighPerformanceAdapter));

	DXGI_ADAPTER_DESC1 desc;
	pHighPerformanceAdapter->GetDesc1(&desc);

	// デバイスの作成
	ComPtr<ID3D12Device> baseDevice;
	auto hr = D3D12CreateDevice(
		pHighPerformanceAdapter.Get(),
		D3D_FEATURE_LEVEL_12_0,
		IID_PPV_ARGS(&baseDevice));
	if (FAILED(hr))
	{
		return false;
	}

	hr = baseDevice.As(&m_pDevice);
	if (FAILED(hr))
	{
		m_pDevice = nullptr;
		return false;
	}

#if defined(_DEBUG)
	{
		ComPtr<ID3D12InfoQueue> infoQueue;

		if (SUCCEEDED(m_pDevice.As(&infoQueue)))
		{
			// 重大なエラーでブレーク
			infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);

			infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, FALSE);
		}
	}
#endif
	// レイトレーシングとメッシュシェーダの対応確認
	CheckFeatureSupport();

	// DXGIファクトリーの生成
	hr = CreateDXGIFactory2(0, IID_PPV_ARGS(m_pFactory.GetAddressOf()));
	if (FAILED(hr))
	{
		return false;
	}

	// デスクリプタプールの生成
	{
		D3D12_DESCRIPTOR_HEAP_DESC desc = {};

		desc.NodeMask		= 1;
		desc.Type			= D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		desc.NumDescriptors = 50000;
		desc.Flags			= D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		if (!DescriptorPool::Create(m_pDevice.Get(), &desc, &m_descriptorPool[POOL_TYPE_RES]))
		{
			return false;
		}

		desc.Type			= D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
		desc.NumDescriptors = 256;
		desc.Flags			= D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		if (!DescriptorPool::Create(m_pDevice.Get(), &desc, &m_descriptorPool[POOL_TYPE_SMP]))
		{
			return false;
		}

		desc.Type			= D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		desc.NumDescriptors = 512;
		desc.Flags			= D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		if (!DescriptorPool::Create(m_pDevice.Get(), &desc, &m_descriptorPool[POOL_TYPE_RTV]))
		{
			return false;
		}

		desc.Type			= D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		desc.NumDescriptors = 512;
		desc.Flags			= D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		if (!DescriptorPool::Create(m_pDevice.Get(), &desc, &m_descriptorPool[POOL_TYPE_DSV]))
		{
			return false;
		}

		// ImGui用ディスクリプタプール
		desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		desc.NumDescriptors = 128;
		desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		if (!DescriptorPool::Create(m_pDevice.Get(), &desc, &m_descriptorPool[POOL_TYPE_IMGUI]))
		{
			return false;
		}
	}

	// バッファプールの生成
	{
		for (int i = 0; i < BUFFER_POOL_TYPE_NUM; ++i)
		{
			m_spBufferPool[i] = std::make_shared<BufferPool>();
		}
		
		// CPU用バッファプール
		m_spBufferPool[BUFFER_POOL_TYPE_CPU]->Init(m_pDevice.Get(), m_descriptorPool[POOL_TYPE_RES], BUFFER_POOL_TYPE_CPU);

		// GPU用バッファプール
		m_spBufferPool[BUFFER_POOL_TYPE_GPU]->Init(m_pDevice.Get(), m_descriptorPool[POOL_TYPE_RES], BUFFER_POOL_TYPE_GPU);
	}

	// リソースバッチの生成
	{
		m_resourceUploadBatch = std::make_unique<DirectX::ResourceUploadBatch>(m_pDevice.Get());
	}

	// 正常終了
	return true;
}

void Graphics::TermD3D()
{
	m_resourceUploadBatch.reset();

	// コマンドアロケータの破棄
	for (auto i = 0u; i < POOL_COUNT; ++i)
	{
		if (m_descriptorPool[i] != nullptr)
		{
			m_descriptorPool[i]->Release();
			m_descriptorPool[i] = nullptr;
		}
	}

	// バッファプールの破棄
	for (auto i = 0u; i < BUFFER_POOL_TYPE_NUM; ++i)
	{
		if (m_spBufferPool[i] != nullptr)
		{
			m_spBufferPool[i] = nullptr;
		}
	}

	m_pFactory.Reset();

	// デバイスの破棄
	m_pDevice.Reset();
}

void Graphics::UploadResource(std::function<void(DirectX::ResourceUploadBatch&)> func)
{
	DirectX::ResourceUploadBatch batch(m_pDevice.Get());

	batch.Begin();

	func(batch);

	auto& commandQueue  = App::GetInstance().GetRenderer().GetCommandQueue();
	auto future			= batch.End(commandQueue.GetQueue());

	future.wait();
}

void Graphics::DumpDred()
{
	if (!m_pDevice) return;

	auto log = [](const std::string& message)
		{
			OutputDebugStringA(("[DRED] " + message + "\n").c_str());
		};

	// デバイス消失の理由
	{
		const HRESULT reason = m_pDevice->GetDeviceRemovedReason();

		std::ostringstream ss;
		ss << "DeviceRemovedReason: 0x"
			<< std::hex
			<< static_cast<unsigned long>(reason);

		log(ss.str());
	}

	// DREDインターフェースを取得
	Microsoft::WRL::ComPtr<ID3D12DeviceRemovedExtendedData> pDred;

	HRESULT hr = m_pDevice.As(&pDred);

	if (FAILED(hr))
	{
		log("Failed to get ID3D12DeviceRemovedExtendedData.");
		return;
	}

	// ----------------------------------------
	// GPU Breadcrumbs
	// ----------------------------------------
	D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT breadcrumbs{};

	hr = pDred->GetAutoBreadcrumbsOutput(&breadcrumbs);

	if (SUCCEEDED(hr))
	{
		for (auto* node = breadcrumbs.pHeadAutoBreadcrumbNode;
			node != nullptr;
			node = node->pNext)
		{
			const char* commandListName =
				node->pCommandListDebugNameA
				? node->pCommandListDebugNameA
				: "(unnamed command list)";

			const UINT completed = node->pLastBreadcrumbValue
				? *node->pLastBreadcrumbValue
				: 0;

			std::ostringstream ss;

			ss << "CommandList: " << commandListName
				<< ", Completed: " << completed
				<< " / " << node->BreadcrumbCount;

			log(ss.str());

			// 次に実行されるはずだった操作のインデックスを確認
			if (node->pCommandHistory &&
				completed < node->BreadcrumbCount)
			{
				std::ostringstream op;

				op << "Possible pending GPU operation: "
					<< static_cast<unsigned int>(
						node->pCommandHistory[completed]);

				log(op.str());
			}
		}
	}
	else
	{
		log("Failed to get auto breadcrumbs.");
	}

	// ----------------------------------------
	// GPU Page Fault
	// ----------------------------------------
	D3D12_DRED_PAGE_FAULT_OUTPUT pageFault{};

	hr = pDred->GetPageFaultAllocationOutput(&pageFault);

	if (SUCCEEDED(hr))
	{
		{
			std::ostringstream ss;

			ss << "PageFaultVA: 0x"
				<< std::hex
				<< static_cast<unsigned long long>(
					pageFault.PageFaultVA);

			log(ss.str());
		}

		// ページフォルトアドレス付近で既存だった割り当て
		auto dumpAllocations = [&log](
			const char* category,
			const D3D12_DRED_ALLOCATION_NODE* node)
			{
				for (; node != nullptr; node = node->pNext)
				{
					const char* objectName =
						node->ObjectNameA
						? node->ObjectNameA
						: "(unnamed allocation)";

					std::ostringstream ss;

					ss << category
						<< ": " << objectName
						<< ", Type: "
						<< static_cast<unsigned int>(
							node->AllocationType);

					log(ss.str());
				}
			};

		dumpAllocations(
			"Existing allocation",
			pageFault.pHeadExistingAllocationNode);

		dumpAllocations(
			"Recently freed allocation",
			pageFault.pHeadRecentFreedAllocationNode);
	}
	else
	{
		log("Failed to get page fault allocation output.");
	}

	log("DRED dump completed.");
}

void Graphics::DumpD3D12Messages()
{
#if defined(_DEBUG)
	if (!m_pDevice)
		return;

	Microsoft::WRL::ComPtr<ID3D12InfoQueue> infoQueue;

	if (FAILED(m_pDevice.As(&infoQueue)))
	{
		OutputDebugStringA(
			"[D3D12] Failed to get ID3D12InfoQueue.\n");
		return;
	}

	const UINT64 messageCount =
		infoQueue->GetNumStoredMessages();

	// メッセージがクリアされていた場合は先頭から再取得
	if (m_lastInfoMessageIndex > messageCount)
		m_lastInfoMessageIndex = 0;

	for (UINT64 i = m_lastInfoMessageIndex;
		i < messageCount;
		++i)
	{
		SIZE_T messageLength = 0;

		infoQueue->GetMessage(
			i, nullptr, &messageLength);

		if (messageLength == 0)
			continue;

		std::vector<char> buffer(messageLength);

		auto* message =
			reinterpret_cast<D3D12_MESSAGE*>(buffer.data());

		if (FAILED(infoQueue->GetMessage(
			i, message, &messageLength)))
		{
			continue;
		}

		std::ostringstream ss;

		ss << "[D3D12 #" << i << "] "
			<< "Severity="
			<< static_cast<int>(message->Severity)
			<< ", ID="
			<< static_cast<int>(message->ID)
			<< ", Description="
			<< message->pDescription
			<< '\n';

		OutputDebugStringA(ss.str().c_str());
	}

	m_lastInfoMessageIndex = messageCount;

#else

	return;
#endif
}

void Graphics::CheckFeatureSupport()
{
	// レイトレ対応確認
	D3D12_FEATURE_DATA_D3D12_OPTIONS5 options5 = {};
	if (SUCCEEDED(m_pDevice->CheckFeatureSupport(
		D3D12_FEATURE_D3D12_OPTIONS5,
		&options5,
		sizeof(options5))))
	{
		m_isFeatureFlags.Raytracing = (options5.RaytracingTier != D3D12_RAYTRACING_TIER_NOT_SUPPORTED);
	}

	// メッシュシェーダ対応確認
	D3D12_FEATURE_DATA_D3D12_OPTIONS7 options7 = {};
	if (SUCCEEDED(m_pDevice->CheckFeatureSupport(
		D3D12_FEATURE_D3D12_OPTIONS7,
		&options7,
		sizeof(options7))))
	{
		m_isFeatureFlags.MeshShader = (options7.MeshShaderTier != D3D12_MESH_SHADER_TIER_NOT_SUPPORTED);
	}
}
