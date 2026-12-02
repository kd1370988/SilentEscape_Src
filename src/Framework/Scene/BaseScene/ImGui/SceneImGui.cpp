#include "SceneImGui.h"
#include "../BaseScene.h"
#include "../../../Renderer/Camera/Camera.h"

void SceneImGui::DrawImGui()
{
	// ヒエラルキーを表示
	ImGui::Begin("Hierarchy");
	{

		ImGui::SeparatorText("Create New GameObject");
		ImGui::Spacing();

		// クラス名をまとめたベクターを取得
		auto classNames = Engine::Core::ObjectFactory::GetRegisteredClassNames();
		static int selectedClassIndex = 0;

		if (!classNames.empty())
		{
			if (selectedClassIndex >= static_cast<int>(classNames.size()))
			{
				selectedClassIndex = 0;
			}

			// 選んでいるクラスのクラス名を取得
			std::string currentLabel = classNames[selectedClassIndex];

			if (ImGui::BeginCombo("Class Type", currentLabel.c_str()))
			{
				for (int i = 0; i < static_cast<int>(classNames.size()); i++)
				{
					const bool isSelected = (selectedClassIndex == i);

					// リストの要素を描画
					if (ImGui::Selectable(classNames[i].c_str(), isSelected))
					{
						selectedClassIndex = i;
					}

					if (isSelected)
					{
						ImGui::SetItemDefaultFocus();
					}
				}
				ImGui::EndCombo();
			}

			// 生成ボタン
			if (ImGui::Button("Create"))
			{
				std::string targetClassName = classNames[selectedClassIndex];

				auto newObj = Engine::Core::ObjectFactory::Create(targetClassName);
				if (newObj)
				{
					newObj->SetOwnerScene(m_pScene);
					newObj->Init();
					newObj->InitAfterLoad();
					newObj->SetName("New " + targetClassName);
					m_pScene->AddObject(std::move(newObj));
				}
			}
		}
		else
		{
			ImGui::TextDisabled("No classes registerd in ObjectFactory.");
		}

		ImGui::Spacing();

		ImGui::Text("Search by Name");
		ImGui::SameLine();

		ImGui::SetNextItemWidth(-1.0f);
		ImGui::InputTextWithHint("##Search", "Search GameObject...", m_hierarchySearch, IM_ARRAYSIZE(m_hierarchySearch));

		std::function<bool(GameObject*)> HasSearchResult = [&](GameObject* obj) -> bool
			{
				// 自分自身が検索に一致
				if (std::strlen(m_hierarchySearch) == 0 || obj->GetName().find(m_hierarchySearch) != std::string::npos)
				{
					return true;
				}

				// 子オブジェクトが検索に一致するかを確認
				for (auto* child : obj->GetChildren())
				{
					if (HasSearchResult(child))
					{
						return true;
					}
				}

				return false;
			};

		std::function<void(GameObject*)> DrawNode = [&](GameObject* obj)
			{
				// 検索に一致しない場合は描画しない
				if (!HasSearchResult(obj))
				{
					return;
				}

				ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;

				// 選択中ならハイライト
				if (m_pSelectedObject == obj)
				{
					flags |= ImGuiTreeNodeFlags_Selected;
				}

				// 子オブジェクトを持っていなければリーフノードとして扱う
				if (obj->GetChildren().empty())
				{
					flags |= ImGuiTreeNodeFlags_Leaf;
				}

				// ノードを描画
				bool isOpen = ImGui::TreeNodeEx((void*)obj, flags, "%s", obj->GetName().c_str());

				// ノードを親としてドロップ可能にする
				if (ImGui::BeginDragDropTarget())
				{
					if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_GUID"))
					{
						Engine::Util::Guid childGuid;

						std::memcpy(&childGuid, payload->Data, sizeof(Engine::Util::Guid));

						GameObject* child = m_pScene->FindObjectByGuid(childGuid);

						if (child && child != obj)
						{
							child->SetParent(obj);
						}
					}

					ImGui::EndDragDropTarget();
				}

				// ノードをドラッグ可能にする
				if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
				{
					// GUIDを取得
					Engine::Util::Guid guid = obj->GetGuid();

					// "GAMEOBJECT_GUID"というタグで梱包
					ImGui::SetDragDropPayload("GAMEOBJECT_GUID", &guid, sizeof(Engine::Util::Guid));

					//マウスに追従するツールチップ
					ImGui::Text("Assign Target : %s", obj->GetName().c_str());

					ImGui::EndDragDropSource();
				}

				// アイテム本体をクリックしたら選択状態にする
				if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
				{
					if (!m_isInspectorLocked)
					{
						m_pSelectedObject = obj;
					}
				}

				// ノードが開かれている場合
				if (isOpen)
				{
					// 自身の子オブジェクトに対して同じ描画処理を繰り返す
					for (auto* child : obj->GetChildren())
					{
						DrawNode(child);
					}

					ImGui::TreePop();
				}
			};

		auto DrawList = [&](const std::vector<std::unique_ptr<GameObject>>& list, const char* categoryName)
			{
				if (ImGui::CollapsingHeader(categoryName, ImGuiTreeNodeFlags_DefaultOpen))
				{
					for (const auto& obj : list)
					{
						if (obj->GetParent() != nullptr) continue;

						DrawNode(obj.get());
					}
				}
			};

		// 各リストを描画
		DrawList(m_pScene->GetOpaqueObjList(), "Opaque Objects");
		DrawList(m_pScene->GetTransparentObjList(), "Transparent Objects");
		DrawList(m_pScene->GetUIObjList(), "UI Objects");

		// 何もない場所をクリックしたら選択解除
		if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered())
		{
			m_pSelectedObject = nullptr;
		}
	}
	ImGui::End();

	// インスペクターを表示
	ImGui::Begin("Inspector");
	{

		ImGui::Checkbox("Lock Selection", &m_isInspectorLocked);
		ImGui::Separator();
		ImGui::Spacing();

		if (m_pSelectedObject != nullptr)
		{
			auto* list = m_pScene->GetObjectList(m_pSelectedObject);

			if (list)
			{
				if (ImGui::Button("Move Up"))
				{
					MoveObjectUP(*list, m_pSelectedObject);
				}

				ImGui::SameLine();

				if (ImGui::Button("Move Down"))
				{
					MoveObjectDown(*list, m_pSelectedObject);
				}
			}

			// 選択中オブジェクトに描画させる
			m_pSelectedObject->DrawImGui();

			ImGui::Separator();
			ImGui::Spacing();

			// ==================================
			// 当たり判定のTargetを登録
			// ==================================
			ImGui::Text("Collision System");

			if (m_pSelectedObject->GetGuid() == m_collisionCenterGuid)
			{
				ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.2f, 1.0f), "[ Current Collision Center ]");
			}
			else
			{
				// 未登録の場合ボタンを表示
				if (ImGui::Button("Set as Collision Center", ImVec2(-1.0f, 0.0f)))
				{
					m_collisionCenterGuid = m_pSelectedObject->GetGuid();
				}
			}

			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();

			// ==================================
			// オブジェクト削除セクション
			// ==================================

			// ボタンを警告色（赤っぽく）するスタイル変更
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.15f, 0.15f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.5f, 0.1f, 0.1f, 1.0f));

			// 横幅いっぱいに広がる削除ボタン
			if (ImGui::Button("Delete Object", ImVec2(-1.0f, 0.0f)))
			{
				// 削除するオブジェクトが静的オブジェクトの場合イベントを実行
				if (m_pSelectedObject->GetMobility() == Render::Mobility::Static)
				{
					m_pScene->GetEventManager().Publish(Engine::Core::Event::EventType::StaticMeshUpdated);
				}

				m_pSelectedObject->Destroy(); // 死亡フラグを立てる
				m_pSelectedObject = nullptr;
			}

			ImGui::PopStyleColor(3);
		}
		else
		{
			ImGui::TextDisabled("Select an object in the Hierarchy.");
		}
	}
	ImGui::End();

	// オブジェクトコピー・削除
	if (m_pSelectedObject)
	{
		auto keyState = Engine::Core::InputManager::GetInstance().GetKeyboardState();
		auto keyTrack = Engine::Core::InputManager::GetInstance().GetKeyboardTracker();
		if (keyState.IsKeyDown(DirectX::Keyboard::LeftControl) && keyTrack.IsKeyPressed(DirectX::Keyboard::D))
		{
			DuplicateObject(m_pSelectedObject);
		}
		if (keyTrack.IsKeyPressed(DirectX::Keyboard::Delete))
		{
			// 削除するオブジェクトが静的オブジェクトの場合イベントを実行
			if (m_pSelectedObject->GetMobility() == Render::Mobility::Static)
			{
				m_pScene->GetEventManager().Publish(Engine::Core::Event::EventType::StaticMeshUpdated);
			}

			m_pSelectedObject->Destroy();
			m_pSelectedObject = nullptr;
		}
	}

	m_pScene->GetLightManager().DrawImGui();

	ImGui::Begin("Environment Settings");
	{
		ImGui::SeparatorText("IBL (Image-Based Lighting)");
		ImGui::Spacing();

		float currentIntensity = m_pScene->GetLightManager().GetAmbientData().IBLIntensity;
		if (ImGui::SliderFloat("IBL Intensity", &currentIntensity, 0.0f, 5.0f, "%.2f"))
		{
			m_pScene->GetLightManager().SetIBLIntensity(currentIntensity);
		}
		ImGui::Spacing();

		// 現在バインドされてるインデックスを表示
		ImGui::Text("Current IBL Index: %u", m_pScene->GetIBLTextureIndex());
		ImGui::Spacing();

		if (ImGui::Button("Select IBL Texture..."))
		{
			std::string targetPath = m_pScene->GetIBLTextureFilePath();

			// ダイアログを開いてパスを取得
			if (Window::OpenFileDialog(targetPath, "Open IBL Texture (DDS)", Engine::Config::Filter::Texture))
			{
				// そのパスを保存してテクスチャを読み込む
				m_pScene->SetIBLTextureFilePath(targetPath);
				auto index = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture(targetPath, false)->GetDescriptorIndex();
				m_pScene->SetIBLTextureIndex(index);
			}
		}

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		// IBL無効か
		if (ImGui::Button("Disable IBL (Fallback Black)", ImVec2(-1.0f, 0.0f)))
		{
			auto index = App::GetInstance().GetResourceManager().GetTextureManager().GetDefaultBlack()->GetDescriptorIndex();
			m_pScene->SetIBLTextureIndex(index);

			m_pScene->SetIBLTextureFilePath("Assets/Texture/IBL/");
		}
	}
	ImGui::End();

	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		PickObject();
	}

	DrawGuizmo();
}

GameObject* SceneImGui::DuplicateObject(GameObject* source)
{
	if (!source) return nullptr;

	// 元オブジェクトをJson化
	nlohmann::json jsonData;
	source->Serialize(jsonData);

	// GUIDをツリー全体から削除
	std::function<void(nlohmann::json&)> RemoveGUID =
		[&](nlohmann::json& json)
		{
			json.erase("GUID");

			if (json.contains("Children"))
			{
				for (auto& child : json["Children"])
				{
					RemoveGUID(child);
				}
			}
		};

	RemoveGUID(jsonData);

	// 親を取得
	GameObject* parent = source->GetParent();

	// Jsonから粗しくオブジェクトを生成
	GameObject* newObj = m_pScene->LoadObjectTree(jsonData, parent);

	if (!newObj) return nullptr;

	newObj->Init();

	newObj->InitAfterLoad();

	// 生成したオブジェクトの名前を変更
	newObj->SetName(source->GetName());

	// 選択オブジェクトを新しいオブジェクトに変更
	m_pSelectedObject = newObj;

	return newObj;
}

void SceneImGui::DrawGuizmo()
{
	if (!m_pSelectedObject) return;

	Camera* pCamera = App::GetInstance().GetRenderer().GetActiveCamera().get();
	if (!pCamera) return;

	ImGuiViewport* viewport = ImGui::GetMainViewport();

	auto* drawList = ImGui::GetForegroundDrawList(viewport);

	ImGuizmo::SetDrawlist(drawList);

	ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, viewport->Size.x, viewport->Size.y);

	const auto& view = pCamera->GetViewMatrix();
	const auto& proj = pCamera->GetProjMatrix();

	// 現在のワールド行列
	auto world = m_pSelectedObject->GetWorldMatrix();

	ImGuizmo::Manipulate(
		&view.m[0][0],
		&proj.m[0][0],
		ImGuizmo::TRANSLATE,
		ImGuizmo::LOCAL,
		&world.m[0][0]
	);

	if (!ImGuizmo::IsUsing()) return;

	// ワールド ー＞ ローカル
	DirectX::SimpleMath::Matrix local = world;

	if (auto* parent = m_pSelectedObject->GetParent())
	{
		DirectX::SimpleMath::Matrix parentWorld = parent->GetWorldMatrix();
		DirectX::SimpleMath::Matrix invParent = parentWorld.Invert();

		local = world * invParent;
	}

	DirectX::SimpleMath::Vector3	newPos;
	DirectX::SimpleMath::Quaternion newRot;
	DirectX::SimpleMath::Vector3	newScale;

	if (local.Decompose(newScale, newRot, newPos))
	{
		m_pSelectedObject->SetTransform(newPos, newRot, newScale);
	}
}

void SceneImGui::PickObject()
{
	if (ImGui::GetIO().WantCaptureMouse) return;

	if (ImGuizmo::IsOver() || ImGuizmo::IsUsing()) return;

	Camera* camera = App::GetInstance().GetRenderer().GetActiveCamera().get();

	if (!camera) return;

	ImGuiIO& io = ImGui::GetIO();

	float mousePosX = static_cast<float>(Engine::Core::InputManager::GetInstance().GetMouseState().x);
	float mousePosY = static_cast<float>(Engine::Core::InputManager::GetInstance().GetMouseState().y);

	ImGuiViewport* viewport = ImGui::GetMainViewport();

	const float screenWidth = viewport->Size.x;
	const float screenHeight = viewport->Size.y;

	auto ray = camera->GetRayFromScreenPos(mousePosX, mousePosY, screenWidth, screenHeight);

	auto hit = m_pScene->GetCollisionManager().Raycast(
		ray.position, ray.direction,
		2000.0f,
		Engine::Collision::Layer::Enemy | Engine::Collision::Layer::Ground | Engine::Collision::Layer::Player);

	if (hit.IsHit)
	{
		if (!m_isInspectorLocked)
		{
			m_pSelectedObject = hit.HitObject;
		}
	}
}

void SceneImGui::MoveObjectUP(std::vector<std::unique_ptr<GameObject>>&list, GameObject * object)
{
	for (size_t i = 0; i < list.size(); ++i)
	{
		if (list[i].get() != object) continue;

		if (i > 0)
		{
			std::swap(list[i], list[i - 1]);
		}

		return;
	}
}

void SceneImGui::MoveObjectDown(std::vector<std::unique_ptr<GameObject>>&list, GameObject * object)
{
	for (size_t i = 0; i < list.size(); ++i)
	{
		if (list[i].get() != object) continue;

		if (i + 1 < list.size())
		{
			std::swap(list[i], list[i + 1]);
		}

		return;
	}
}
