#pragma once
#include "ToneMap/TonemapPass.h"

class PostProcessPass;

class PostProcessManager
{
public:

	PostProcessManager();
	~PostProcessManager();

	// ポストプロセス追加
	void AddPass(std::unique_ptr<PostProcessPass> pass);

	// ポストプロセスが１つでも登録されているか判定
	bool HasActivePasses() const
	{
		return !m_passChain.empty() || m_upTonemapPass;
	}

	// 描画実行
	void Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager);

	// トーンマップ(最終出力)パス設定
	void SetTonemapPass(std::unique_ptr<TonemapPass> pass)
	{
		m_upTonemapPass = std::move(pass);
	}

	void Deserialize(const nlohmann::json& jsonData);
	void Serialize(nlohmann::json& outJson) const;

private:

	// ImGui描画
	void DrawImGui();

	// ポストプロセス追加用ファクトリ
	using PassFactoryFunc = std::function<std::unique_ptr<PostProcessPass>()>;
	std::map<std::string, PassFactoryFunc> m_passFactory;

	// ポストプロセス管理用ヴェクタ
	std::vector<std::unique_ptr<PostProcessPass>> m_passChain;

	// トーンマップ
	std::unique_ptr<TonemapPass> m_upTonemapPass;

	// デバッグ用ポインタ
	PostProcessPass* m_pSelectedPass = nullptr;
};