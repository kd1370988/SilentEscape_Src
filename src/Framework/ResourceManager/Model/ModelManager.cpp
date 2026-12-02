// ==========================
// Includes
// ==========================
#include "ModelManager.h"
#include "../../Renderer/Material/Material.h"
#include "Mesh/Mesh.h"
#include "Mesh/ResMesh.h"
#include "../../Utility/FileUtil.h"
#include "../../App.h"
#include "Model.h"
#include "../Texture/Texture.h"

namespace
{
	using Clock = std::chrono::high_resolution_clock;

	auto LogTime(const std::string name, Clock::time_point start)
	{
		auto end = Clock::now();

		Engine::Core::DebugUIManager::GetInstance().AddLog("[INFO] (" + name + "):" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()) + "ms");
	};
}

const std::shared_ptr<Model> ModelManager::LoadModel(const std::string& filename)
{
	auto it = m_models.find(filename);
	if (it != m_models.end())
	{
		return it->second;
	}

	std::wstring path;

	// ファイルパスを検索
	if (!Engine::Util::SearchFilePath(Engine::Util::ToWString(filename).c_str(), path))
	{
		assert(false && "ファイルパスが見つかりませんでした");
		Engine::Core::DebugUIManager::GetInstance().AddLog("[WARNING] Not Find File Path");
		return {};
	}

	Engine::Core::DebugUIManager::GetInstance().AddLog("=======" + filename + "=======");

	// ========================
	// モデルロード
	// ========================
	ResModel resModel;

	auto start = Clock::now();

	// モデルをロード
	if (!LoadModelData(path.c_str(), resModel))
	{
		assert(false && "モデルが読み込めませんでした");
		Engine::Core::DebugUIManager::GetInstance().AddLog("[WARNING] Not Loading Model");
		return {};
	}

	LogTime("LoadModelData", start);

	return CreateModelFromData(filename, std::move(resModel));
}

std::future<std::unique_ptr<ResModel>> ModelManager::LoadModelDataAsync(const std::string& filename)
{
	return std::async(
		std::launch::async, [filename]() -> std::unique_ptr<ResModel>
		{
			std::wstring path;

			if (!Engine::Util::SearchFilePath(Engine::Util::ToWString(filename).c_str(), path))
			{
				return nullptr;
			}

			auto model = std::make_unique<ResModel>();

			if (!LoadModelData(path.c_str(), *model))
			{
				return nullptr;
			}

			return model;
		});
}

std::shared_ptr<Model> ModelManager::CreateModelFromData(const std::string& filename, ResModel&& resModel)
{
	auto& graphics			= App::GetInstance().GetGraphics();
	auto  device			= graphics.GetDevice();
	auto& renderer			= App::GetInstance().GetRenderer();
	auto* materialManager	= renderer.GetMaterialManager();
	auto  srvPool			= graphics.GetDescriptorPool(Graphics::POOL_TYPE_RES);

	// モデル形成
	auto model = std::make_shared<Model>();

	// メッシュ
	std::vector<std::unique_ptr<Mesh>> meshes;

	// モデル全体のAABB
	DirectX::BoundingBox modelAABB = {};
	bool isFirstMesh = true;

	// モデルデータ読み込み成功フラグ
	bool loadSucceeded = true;

	auto start = Clock::now();

	// ========================
	// Mesh
	// ========================
	DirectX::ResourceUploadBatch batch(device);
	batch.Begin();

	for (auto& res : resModel.Meshes)
	{
		auto mesh = std::make_unique<Mesh>();

		if (!mesh->Init(device, srvPool, res, batch))
		{
			assert(false && "メッシュの生成ができませんでした");

			loadSucceeded = false;
			break;
		}


		if (isFirstMesh)
		{
			modelAABB = mesh->GetLocalAABB();
			isFirstMesh = false;
		}
		else
		{
			DirectX::BoundingBox::CreateMerged(modelAABB, modelAABB, mesh->GetLocalAABB());
		}

		meshes.push_back(std::move(mesh));
	}

	// 計算後のAABBを設定
	model->SetLocalAABB(modelAABB);

	// マテリアル
	std::vector<uint32_t> materialIDs;
	int matIndex = 0;

	std::filesystem::path fp(filename);
	std::string dirPath  = fp.parent_path().string();
	std::string stemName = fp.stem().string();

	// ========================
	// Material
	// ========================
	for (auto& res : resModel.Materials)
	{
		// メッシュの読み込み失敗した場合は飛ばす
		if (!loadSucceeded) break;

		Material::MaterialData data = {};
		data.BaseColor = res.BaseColorFactor;
		data.Metallic  = res.MetallicFactor;
		data.Roughness = res.RoughnessFactor;

		data.Reflectivity = 0.9f;
		data.Absorption   = 0.5f;

		auto& texManager = App::GetInstance().GetResourceManager().GetTextureManager();

		auto LoadEmbeddedTexture = [&](const auto& imageMap, bool isSRGB) -> std::shared_ptr<Engine::GraphicResource::Texture>
			{
				const std::filesystem::path virtualPath = filename + "_Embedded_" + std::to_string(imageMap.ImageIndex) + (isSRGB ? "_srgb" : "_linear");

				auto texture = texManager.GetTexture(virtualPath, isSRGB);

				if (texture)
				{
					return texture;
				}

				texture =
					std::make_shared<Engine::GraphicResource::Texture>();

				auto handle = graphics.GetDescriptorPool(
					Graphics::POOL_TYPE_RES)->AllocHandle();

				const std::filesystem::path ddsPath =
					std::filesystem::path(filename).parent_path()
					/ "Textures"
					/ std::filesystem::path(imageMap.FilePath)
					.replace_extension(".dds");

				bool loaded = false;

				if (std::filesystem::exists(ddsPath))
				{
					loaded = texture->LoadFromFile(
						device,
						std::move(handle),
						ddsPath,
						isSRGB,
						batch);
				}
				else
				{
					loaded = texture->CreateFromEncodedMemory(
						device,
						std::move(handle),
						imageMap.EmbeddedData.data(),
						imageMap.EmbeddedData.size(),
						isSRGB,
						batch);
				}

				if (!loaded)
				{
					Engine::Core::DebugUIManager::GetInstance().AddLog(
						std::format(
							"[WARNING] [Model] Embedded texture load failed: {}",
							ddsPath.string()));

					return nullptr;
				}

				texManager.SetTexture(virtualPath, texture, isSRGB);
				return texture;
			};

		// BaseColor
		if (res.BaseColorMap.IsEmbedded)
		{
			auto texture = LoadEmbeddedTexture(res.BaseColorMap, true);

			if (!texture)
			{
				loadSucceeded = false;
				break;
			}

			data.BaseColorIndex = texture->GetDescriptorIndex();
		}
		else if (!res.BaseColorMap.FilePath.empty())
		{
			auto texture = texManager.LoadTexture(res.BaseColorMap.FilePath, true, batch);
			if (!texture)
			{
				loadSucceeded = false;
				break;
			}
			data.BaseColorIndex = texture->GetDescriptorIndex();
		}
		else
		{
			auto texture = texManager.GetDefaultWhite();
			data.BaseColorIndex = texture->GetDescriptorIndex();
		}

		// NormalMap
		if (res.NormalMap.IsEmbedded)
		{
			auto texture = LoadEmbeddedTexture(res.NormalMap, false);

			if (!texture)
			{
				loadSucceeded = false;
				break;
			}

			data.NormalIndex = texture->GetDescriptorIndex();
		}
		else if (!res.NormalMap.FilePath.empty())
		{
			auto texture = texManager.LoadTexture(res.NormalMap.FilePath, false, batch);
			if (!texture)
			{
				loadSucceeded = false;
				break;
			}
			data.NormalIndex = texture->GetDescriptorIndex();
		}
		else
		{
			auto texture = texManager.GetDefaultNormal();
			data.NormalIndex = texture->GetDescriptorIndex();
		}

		// Metallic / Roughness
		if (res.MetallicRoughnessMap.IsEmbedded)
		{
			auto texture = LoadEmbeddedTexture(res.MetallicRoughnessMap, false);

			if (!texture)
			{
				loadSucceeded = false;
				break;
			}

			data.MetallicRoughnessIndex = texture->GetDescriptorIndex();
		}
		else if (!res.MetallicRoughnessMap.FilePath.empty())
		{
			auto texture = texManager.LoadTexture(res.MetallicRoughnessMap.FilePath, false, batch);
			if (!texture)
			{
				loadSucceeded = false;
				break;
			}
			data.MetallicRoughnessIndex = texture->GetDescriptorIndex();
		}
		else
		{
			auto texture = texManager.GetDefaultWhite();
			data.MetallicRoughnessIndex = texture->GetDescriptorIndex();
		}

		uint32_t matID = materialManager->RegisterMaterial(data);
		materialIDs.push_back(matID);

		auto spMaterial = std::make_shared<Material>(0, 1);
		spMaterial->SetData(data);
		spMaterial->SetID(matID);

		std::string matName = stemName + "_Mat_" + std::to_string(matIndex);
		matIndex++;

		std::string matDir = dirPath.empty() ? "Materials" : (dirPath + "/Materials");

		std::string jsonPath = matDir + "/" + matName + ".json";

		std::ifstream file(jsonPath);
		if (file.is_open())
		{
			nlohmann::json j;
			file >> j;
			spMaterial->Deserialize(j);

			materialManager->UpdateMaterial(matID, spMaterial->GetData());
		}

		spMaterial->SetSavePath(jsonPath);
		model->AddMaterial(spMaterial);
	}

	LogTime("Mesh/Material Load Time", start);

	// 全てのGPUリソースのアップロードを登録した後に実行
	auto& CommandQueue = App::GetInstance().GetRenderer().GetCommandQueue();

	auto future = batch.End(CommandQueue.GetQueue());

	start = Clock::now();
	future.wait();
	LogTime("Wait Time", start);

	if (!loadSucceeded)
	{
		assert(false && "モデルのリソース読み込みに失敗しました");
		return nullptr;
	}

	// メッシュをセット
	model->SetMeshes(std::move(meshes));
	// ノードをセット
	model->SetNodes(std::move(resModel.Nodes));
	// ボーンをセット
	model->SetSkins(std::move(resModel.Skins));
	// アニメーションセット
	model->SetAnimations(std::move(resModel.Animations));


	// ========================
	// Collision
	// ========================
	// 当たり判定用頂点データリスト用意
	std::vector<DirectX::SimpleMath::Vector3> collisionVertices;

	// 必要なメモリを計算して一括確保
	size_t totalIndices = 0;
	for (const auto& res : resModel.Meshes)
	{
		for (const auto& prim : res.Primitives)
		{
			totalIndices += prim.Indices.size();
		}
	}
	collisionVertices.reserve(totalIndices);

	for (size_t i = 0; i < model->GetNodes().size(); ++i)
	{
		const auto& resNode = model->GetNodes()[i];

		// このノードにメッシュが割り当てられていない場合はスキップ
		if (resNode.MeshIndex < 0) continue;

		const auto& resMesh = resModel.Meshes[resNode.MeshIndex];

		for (size_t primitiveIndex = 0; primitiveIndex < resMesh.Primitives.size(); ++primitiveIndex)
		{
			const auto& primitive = resMesh.Primitives[primitiveIndex];
			Model::SubMesh subMesh = {};

			subMesh.Mesh = model->GetMesh(resNode.MeshIndex);
			subMesh.PrimitiveIndex = static_cast<uint32_t>(primitiveIndex);

			subMesh.NodeIndex = static_cast<uint32_t>(i);

			if (primitive.MaterialId >= 0)
			{
				subMesh.MaterialID = materialIDs[primitive.MaterialId];
			}

			// サブメッシュをモデルに追加
			model->AddModelData(subMesh);

			//=======================
			// 当たり判定頂点データ
			//=======================
			DirectX::SimpleMath::Matrix nodeMatrix = resNode.WorldMatrix;
			for (size_t j = 0; j < primitive.Indices.size(); j += 3)
			{
				uint32_t idx0 = primitive.Indices[j];
				uint32_t idx1 = primitive.Indices[j + 1];
				uint32_t idx2 = primitive.Indices[j + 2];

				DirectX::SimpleMath::Vector3 p0 = DirectX::SimpleMath::Vector3::Transform(primitive.Vertices[idx0].Position, nodeMatrix);
				DirectX::SimpleMath::Vector3 p1 = DirectX::SimpleMath::Vector3::Transform(primitive.Vertices[idx1].Position, nodeMatrix);
				DirectX::SimpleMath::Vector3 p2 = DirectX::SimpleMath::Vector3::Transform(primitive.Vertices[idx2].Position, nodeMatrix);

				collisionVertices.push_back(p0);
				collisionVertices.push_back(p1);
				collisionVertices.push_back(p2);
			}
		}
	}

	// 頂点データリストを保存
	model->SetCollisionVertices(std::move(collisionVertices));

	// 保存
	m_models[filename] = model;

	return model;
}

void ModelManager::Term()
{
	m_models.clear();
}
