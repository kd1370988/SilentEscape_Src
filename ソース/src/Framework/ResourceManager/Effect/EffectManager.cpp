#include "EffectManager.h"
#include "../../Renderer/Camera/Camera.h"

namespace
{
	inline Effekseer::Matrix44 ToEffekseerMatrix(const DirectX::SimpleMath::Matrix& mat)
	{
		Effekseer::Matrix44 result;

		for (int r = 0; r < 4; r++)
		{
			for (int c = 0; c < 4; c++)
			{
				result.Values[r][c] = mat.m[r][c];
			}
		}

		return result;
	}
}

std::shared_ptr<Effect> EffectManager::LoadEffect(const std::filesystem::path& path)
{
	auto it = m_effects.find(path);

	if (it != m_effects.end())
	{
		return it->second;
	}

	auto effect = std::make_shared<Effect>();

	if (!effect->LoadEffect(m_manager,path))
	{
		return nullptr;
	}

	m_effects.emplace(path, effect);

	return effect;
}

Effekseer::Handle EffectManager::Play(const std::shared_ptr<Effect>& effect, const Effekseer::Vector3D& position)
{
	if (!effect)
		return -1;

	return m_manager->Play(effect->GetNative(), position.X, position.Y, position.Z);
}

void EffectManager::Stop(Effekseer::Handle handle)
{
	m_manager->StopEffect(handle);
}

void EffectManager::StopAll()
{
	m_manager->StopAllEffects();
}

void EffectManager::SetLocation(Effekseer::Handle handle, const Effekseer::Vector3D & position)
{
	m_manager->SetLocation(handle, position.X, position.Y, position.Z);
}

void EffectManager::SetRotation(Effekseer::Handle handle, float x, float y, float z)
{
	m_manager->SetRotation(handle, x, y, z);
}

void EffectManager::SetScale(Effekseer::Handle handle, float x, float y, float z)
{
	m_manager->SetScale(handle, x, y, z);
}

void EffectManager::SetSpeed(Effekseer::Handle handle, float speed)
{
	m_manager->SetSpeed(handle, speed);
}

bool EffectManager::Exists(Effekseer::Handle handle) const
{
	return m_manager->Exists(handle);
}

bool EffectManager::Init()
{
	// 必要な情報を取得する
	auto& graphics = App::GetInstance().GetGraphics();
	auto& renderer = App::GetInstance().GetRenderer();
	auto  format   = DXGI_FORMAT_R16G16B16A16_FLOAT;

	m_manager = Effekseer::Manager::Create(MAX_EFFECTS);

	if (!m_manager)
	{
		return false;
	}

	m_graphicsDevice = EffekseerRendererDX12::CreateGraphicsDevice(
		graphics.GetDevice(),
		renderer.GetCommandQueue().GetQueue(),
		Engine::Config::FrameCount);

	if (!m_graphicsDevice)
	{
		return false;
	}

	m_renderer = EffekseerRendererDX12::Create(
		m_graphicsDevice,
		&format,
		1, DXGI_FORMAT_D32_FLOAT, false, MAX_EFFECTS);

	if (!m_renderer)
	{
		return false;
	}

	m_memoryPool = EffekseerRenderer::CreateSingleFrameMemoryPool(m_renderer->GetGraphicsDevice());

	m_commandList = EffekseerRenderer::CreateCommandList(m_renderer->GetGraphicsDevice(), m_memoryPool);

	// Renderer
	m_manager->SetSpriteRenderer(m_renderer->CreateSpriteRenderer());
	m_manager->SetRibbonRenderer(m_renderer->CreateRibbonRenderer());
	m_manager->SetRingRenderer(m_renderer->CreateRingRenderer());
	m_manager->SetTrackRenderer(m_renderer->CreateTrackRenderer());
	m_manager->SetModelRenderer(m_renderer->CreateModelRenderer());
	
	// Loaders
	m_manager->SetTextureLoader(m_renderer->CreateTextureLoader());
	m_manager->SetModelLoader(m_renderer->CreateModelLoader());
	m_manager->SetMaterialLoader(m_renderer->CreateMaterialLoader());
	m_manager->SetCurveLoader(Effekseer::MakeRefPtr<Effekseer::CurveLoader>());

	return true;
}

void EffectManager::Update()
{
	if (m_manager)
	{
		Effekseer::Manager::UpdateParameter updateParam;
		m_manager->Update(updateParam);
	}
}

void EffectManager::BeginFrame(ID3D12GraphicsCommandList* pCmdList)
{
	m_isFrameBegun = false;

	if (!m_renderer || !m_memoryPool || !m_commandList || !pCmdList)	return;

	// カメラ設定
	auto camera = App::GetInstance().GetRenderer().GetActiveCamera();
	if (!camera) return;

	m_memoryPool->NewFrame();

	EffekseerRendererDX12::BeginCommandList(m_commandList, pCmdList);

	m_renderer->SetCommandList(m_commandList);

	auto view = ToEffekseerMatrix(camera->GetViewMatrix());
	auto proj = ToEffekseerMatrix(camera->GetProjMatrix());

	m_renderer->SetCameraMatrix(view);
	m_renderer->SetProjectionMatrix(proj);

	m_isFrameBegun = true;
}

void EffectManager::Draw()
{
	if (!m_isFrameBegun || !m_manager || !m_renderer)return;
	
	m_renderer->BeginRendering();

	m_manager->Draw();

	m_renderer->EndRendering();
}

void EffectManager::EndFrame()
{
	if (!m_isFrameBegun || !m_renderer || !m_commandList) return;

	m_renderer->SetCommandList(nullptr);
	EffekseerRendererDX12::EndCommandList(m_commandList);

	m_isFrameBegun = false;
}

void EffectManager::Term()
{
	m_effects.clear();
	m_manager.Reset();
	m_renderer.Reset();
	m_graphicsDevice.Reset();
	m_memoryPool.Reset();
	m_commandList.Reset();
}
