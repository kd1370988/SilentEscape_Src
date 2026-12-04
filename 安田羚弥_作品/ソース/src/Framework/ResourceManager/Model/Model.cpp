#include "Model.h"

#include "../../Renderer/Material/Material.h"
#include "../../Renderer/Material/MaterialManager.h"

Model::Model()
{
}

Model::~Model()
{
	m_meshes.clear();
	m_nodes.clear();
	m_subMeshes.clear();
	m_collisionVertices.clear();
}

void Model::DrawImGui(MaterialManager& manager, const std::string& modelName)
{
	ImGui::Separator();
	ImGui::Spacing();
	ImGui::Text("======== Model Materials Data ========");

	if (ImGui::CollapsingHeader(modelName.c_str()))
	{
		ImGui::Indent();

		ImGui::Spacing();
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.7f, 0.2f, 1.0f));
		if (ImGui::Button("Save All Modified Materials", ImVec2(ImGui::GetContentRegionAvail().x, 30)))
		{
			int count = 0;
			for (auto& mat : m_materials)
			{
				if (mat->IsDirty())
				{
					mat->Save();
					count++;
				}
			}

			m_lastSaveCount = count;
			m_saveMsgTimer = 3.0f;
		}
		ImGui::PopStyleColor();

		if (m_saveMsgTimer > 0.0f)
		{
			m_saveMsgTimer -= ImGui::GetIO().DeltaTime;

			if (m_lastSaveCount > 0)
			{
				ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.2f, 1.0f), "Successfully saved %d materials", m_lastSaveCount);;
			}
			else
			{
				ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "No materials were modified (0 saved).");
			}
		}

		ImGui::Separator();
		ImGui::Spacing();

		for (size_t i = 0; i < m_materials.size(); ++i)
		{
			std::string matName = modelName + "_Mat_" + std::to_string(i);

			m_materials[i]->DrawImGui(manager, matName);
		}
		ImGui::Unindent();
	}
}

void Model::SubmitModel
(
	const DirectX::XMMATRIX& worldMat,
	Render::QueueType baseQueue,
	Render::Mobility mobility,
	Renderer* pRenderer,
	const Engine::Util::Guid& objectGUID,
	std::vector<DirectX::SimpleMath::Matrix>* pAnimatedNodeMatrices
)
{
	std::vector<Render::Item> items;
	items.reserve(m_subMeshes.size());

	for (const auto& sub : m_subMeshes)
	{
		Render::Item item = {};

		item.ObjectGUID = objectGUID;
		item.Mobility   = mobility;

		DirectX::XMMATRIX nodeWorld;

		// 1. ノードのローカルなワールド行列を取得
		if(pAnimatedNodeMatrices && pAnimatedNodeMatrices->size() > sub.NodeIndex)
		{
			nodeWorld = (*pAnimatedNodeMatrices)[sub.NodeIndex];
		}
		else
		{
			nodeWorld = DirectX::XMLoadFloat4x4(&m_nodes[sub.NodeIndex].WorldMatrix);
		}

		// 2. ゲームオブジェクトの行列と合成
		DirectX::XMStoreFloat4x4(&item.WorldMat, nodeWorld * worldMat);

		item.Mesh			= sub.Mesh;
		item.MaterialID		= sub.MaterialID;
		item.Type			= Render::ItemType::Mesh;

		const auto& drawInfo	= sub.Mesh->GetSubMeshes()[sub.PrimitiveIndex];
		item.StartIndex			= drawInfo.IndexStart;
		item.IndexCount			= drawInfo.IndexCount;
		item.BaseVertex			= drawInfo.BaseVertex;
		item.MeshletCount		= drawInfo.MeshletCount;
		item.StartMeshletIndex	= drawInfo.StartMeshletIndex;

		if (pAnimatedNodeMatrices && !m_skins.empty())
		{
			item.pCurrentMatrices = pAnimatedNodeMatrices;
			item.pModelBones	  = &m_skins[0].Joints;
		}

		items.push_back(item);
	}

	pRenderer->SubmitObject(items, baseQueue);
}
