#pragma once

#include "../imgui/backends/imgui_impl_dx12.h"
#include "../imgui/backends/imgui_impl_win32.h"

namespace Engine::Core
{
	class DebugUIManager
	{
	public:

		void Register(const std::string& category, std::function<void()> drawFunc)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_drawFuncs[category] = drawFunc;
		}
		void Unregister(const std::string& category)
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_drawFuncs.erase(category);
		}

		void AddLog(const std::string& message)
		{
			std::lock_guard<std::mutex> lock(m_logMutex);
			m_logMessages.push_back(message);
			// 最大ログ数を超えた場合、古いログを削除
			if (m_logMessages.size() > m_maxLogCount)
			{
				m_logMessages.erase(m_logMessages.begin());
			}
		}

		void ClearLog()
		{
			std::lock_guard<std::mutex> lock(m_logMutex);
			m_logMessages.clear();
		}

		void BeginFrame()
		{
			ImGui_ImplDX12_NewFrame();
			ImGui_ImplWin32_NewFrame();

			ImGui::NewFrame();

			ImGuizmo::BeginFrame();
		}

		void EndFrame()
		{
			ImGui::Render();
		}

		void DrawRegisteredUIs()
		{
			if (!App::GetInstance().GetMode())return;

			DockingSetUp();

			std::lock_guard<std::mutex> lock(m_mutex);

			for (const auto& [category, func] : m_drawFuncs)
			{
				if (!func) continue;
				func();
			}

			// ログウィンドウの描画
			DrawLog();
		}

		void Term()
		{
			ImGui_ImplDX12_Shutdown();
			ImGui_ImplWin32_Shutdown();
			ImGui::DestroyContext();
		}

	private:

		ImVec4 GetLogColor(const std::string& message)
		{
			if (message.find("[ERROR]") != std::string::npos)
			{
				return ImVec4(1.0f, 0.2f, 0.2f, 1.0f);
			}

			if (message.find("[WARNING]") != std::string::npos)
			{
				return ImVec4(1.0f, 0.8f, 0.2f, 1.0f);
			}

			if (message.find("[INFO]") != std::string::npos)
			{
				return ImVec4(0.3f, 0.8f, 1.0f, 1.0f);
			}

			if (message.find("[DEBUG]") != std::string::npos)
			{
				return ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
			}

			return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
		}

		void DockingSetUp()
		{
			// ドッキングスペースの構築
			ImGuiViewport* viewport = ImGui::GetMainViewport();
			ImGui::SetNextWindowPos(viewport->WorkPos);
			ImGui::SetNextWindowSize(viewport->WorkSize);
			ImGui::SetNextWindowViewport(viewport->ID);

			// 隙間や角の丸みをなくす
			ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

			// 土台ウィンドウのフラグ設定
			ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
				ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
				ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
				ImGuiWindowFlags_NoBackground;

			// 中央部分を透明にして後ろの画面を見えるようにする
			ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_PassthruCentralNode;

			// 土台ウィンドウ開始
			ImGui::Begin("MaiDockSpaceHost", nullptr, window_flags);
			ImGui::PopStyleVar(3);

			// ドッキングスペースのIDを作成シ実体を設置
			ImGuiID dockspace_id = ImGui::GetID("MainDockSpace");
			ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);

			ImGui::End();
		}

		// ログウィンドウ
		void DrawLog()
		{
			if (!ImGui::Begin("Log"))
			{
				ImGui::End();
				return;
			}

			if (ImGui::Button("Clear"))
			{
				ClearLog();
			}

			ImGui::SameLine();

			ImGui::Checkbox("Auto Scroll", &m_autoScroll);

			ImGui::SameLine();

			size_t logCount = 0;
			{
				std::lock_guard<std::mutex> lock(m_logMutex);
				logCount = m_logMessages.size();
			}

			ImGui::Text("Log Count: %zu", logCount);

			ImGui::Separator();

			ImGui::BeginChild("LogScroll", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

			// ログ一覧
			{
				std::lock_guard<std::mutex> lock(m_logMutex);

				for (const auto& log : m_logMessages)
				{
					ImGui::TextColored(GetLogColor(log), "%s", log.c_str());
				}

				if (m_autoScroll)
				{
					ImGui::SetScrollHereY(1.0f);
				}
			}

			ImGui::EndChild();

			ImGui::End();
		}

		std::unordered_map<std::string, std::function<void()>> m_drawFuncs;
		std::mutex											   m_mutex;

		// ログ
		std::vector<std::string> m_logMessages;
		std::mutex				 m_logMutex;

		size_t	m_maxLogCount = 1000;
		bool	m_autoScroll  = true;

	private:

		DebugUIManager()  {}
		~DebugUIManager() {}

		// コピー禁止
		DebugUIManager			 (const DebugUIManager&) = delete;
		DebugUIManager& operator=(const DebugUIManager&) = delete;

	public:

		static DebugUIManager& GetInstance() {
			static DebugUIManager Instance;
			return Instance;
		}
	};
}