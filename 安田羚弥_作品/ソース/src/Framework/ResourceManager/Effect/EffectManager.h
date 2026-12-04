#pragma once

#include <Effekseer/Effekseer.h>	
#include <Effekseer/EffekseerRendererDX12.h>
#include <Effekseer/EffekseerRendererCommon/EffekseerRenderer.Renderer.h>

// ==========================
// EffectManager Class
// ==========================
class EffectManager
{
public:

	EffectManager()  = default;
	~EffectManager() = default;

	std::shared_ptr<Effect> LoadEffect(const std::filesystem::path& path);

	Effekseer::Handle Play(const std::shared_ptr<Effect>& effect, const Effekseer::Vector3D& position = { 0,0,0 });
	void Stop(Effekseer::Handle handle);
	void StopAll();

	void SetLocation(Effekseer::Handle handle, const Effekseer::Vector3D& position);
	void SetRotation(Effekseer::Handle handle, float x, float y, float z);
	void SetScale(Effekseer::Handle handle, float x, float y, float z);
	void SetSpeed(Effekseer::Handle handle, float speed);
	bool Exists(Effekseer::Handle handle)const;

	bool Init();

	void Update();

	void BeginFrame(ID3D12GraphicsCommandList* pCmdList);
	void Draw();
	void EndFrame();

	Effekseer::ManagerRef GetManager() const { return m_manager; }

	void Term();

private:

	static constexpr int MAX_EFFECTS = 8000;

	Effekseer::ManagerRef m_manager;
	Effekseer::SettingRef m_setting;

	EffekseerRenderer::RendererRef m_renderer;

	Effekseer::Backend::GraphicsDeviceRef						m_graphicsDevice;
	Effekseer::RefPtr<EffekseerRenderer::SingleFrameMemoryPool> m_memoryPool;
	Effekseer::RefPtr<EffekseerRenderer::CommandList>			m_commandList;

	std::unordered_map<std::filesystem::path, std::shared_ptr<Effect>> m_effects;

	bool m_isFrameBegun = false;
};