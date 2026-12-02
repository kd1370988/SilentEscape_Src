#include "PostProcessManager.h"
#include "PostProcessPass.h"
#include "../../RenderTargetManager/RenderTargetManager.h"

PostProcessManager::PostProcessManager()
{
	Engine::Core::DebugUIManager::GetInstance().Register("PostProcessManager", [this]() {
		this->DrawImGui();
		});
}

PostProcessManager::~PostProcessManager()
{
	Engine::Core::DebugUIManager::GetInstance().Unregister("PostProcessManager");
}

void PostProcessManager::AddPass(std::unique_ptr<PostProcessPass> pass)
{
	m_passChain.push_back(std::move(pass));
}

void PostProcessManager::Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager)
{

	pRTManager->ResetPPStates();

	std::vector<PostProcessPass*> activePasses;
	for (auto& pass : m_passChain)
	{
		if (pass->IsEnabled()) activePasses.push_back(pass.get());
	}

	for (size_t i = 0; i < activePasses.size(); ++i)
	{
		activePasses[i]->Execute(pCmdList, pRTManager);
	}

	if (m_upTonemapPass)
	{
		m_upTonemapPass->Execute(pCmdList, pRTManager);
	}
}

void PostProcessManager::Deserialize(const nlohmann::json& jsonData)
{
	if (!jsonData.contains("PostProcess")) return;

	for (const auto& passJson : jsonData["PostProcess"])
	{
		if (!passJson.contains("Name")) continue;

		const std::string name = passJson["Name"].get<std::string>();

		for (const auto& pass : m_passChain)
		{
			if (pass->GetName() == name)
			{
				pass->Deserialize(passJson);
				break;
			}
		}

		if (m_upTonemapPass && m_upTonemapPass->GetName() == name)
		{
			m_upTonemapPass->Deserialize(passJson);
		}
	}
}

void PostProcessManager::Serialize(nlohmann::json & outJson) const
{
	outJson["PostProcess"] = nlohmann::json::array();

	for (const auto& pass : m_passChain)
	{
		nlohmann::json passJson;

		pass->Serialize(passJson);

		outJson["PostProcess"].push_back(passJson);
	}

	if (m_upTonemapPass)
	{
		nlohmann::json passJson;

		m_upTonemapPass->Serialize(passJson);

		outJson["PostProcess"].push_back(passJson);
	}
}

void PostProcessManager::DrawImGui()
{
	ImGui::Begin("Post Process Passes");
	{
		ImGui::SeparatorText("Active Passes");

		// パスのリスト表示
		for (size_t i = 0; i < m_passChain.size(); ++i)
		{
			auto* pass = m_passChain[i].get();
			bool isSelected = (m_pSelectedPass == pass);

			// 同名パスの重複対策としてID(##)を付与
			std::string label = pass->GetName() + "##" + std::to_string(i);

			if (ImGui::Selectable(label.c_str(), isSelected))
			{
				m_pSelectedPass = pass;
			}
		}

		// トーンマップの表示
		if (m_upTonemapPass)
		{
			bool isSelected = (m_pSelectedPass == m_upTonemapPass.get());
			if (ImGui::Selectable("Tonemap Pass", isSelected))
			{
				m_pSelectedPass = m_upTonemapPass.get();
			}
		}

		// 何もない場所をクリックしたら選択解除
		if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered())
		{
			m_pSelectedPass = nullptr;
		}
	}
	ImGui::End();
	

	ImGui::Begin("PP_Inspector");
	{
		ImGui::SeparatorText("Inspector");

		if (m_pSelectedPass != nullptr)
		{
			m_pSelectedPass->DrawImGui();
		}
		else
		{
			ImGui::TextDisabled("Select a pass to edit its properties.");
		}
	}
	ImGui::End();
}
