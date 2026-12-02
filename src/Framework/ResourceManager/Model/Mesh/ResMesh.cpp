// ==========================
// Includes
// ==========================
#include "ResMesh.h"
#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>
#include <fastgltf/tools.hpp>
#include <meshoptimizer.h>

namespace {
	std::string ToUTF8(const std::wstring& value)
	{
		auto length = WideCharToMultiByte(
			CP_UTF8, 0u, value.data(), -1, nullptr, 0, nullptr, nullptr);
		auto buffer = new char[length];

		WideCharToMultiByte(
			CP_UTF8, 0u, value.data(), -1, buffer, length, nullptr, nullptr);

		std::string result(buffer);
		delete[] buffer;
		buffer = nullptr;

		return result;
	}

	constexpr auto options = fastgltf::Options::LoadExternalBuffers | fastgltf::Options::LoadExternalImages;

	class MeshLoadr
	{
	public:
		MeshLoadr();
		~MeshLoadr();

		bool Load(
			const wchar_t* filename,
			ResModel& model);

	private:

		void ParsePrimitive(ResPrimitive& dstPrimitive, const fastgltf::Asset& srcAsset,const fastgltf::Primitive& srcPrimitive);
		void ParseNodes(std::vector<ResNode>& dstNodes, const fastgltf::Asset& srcAsset);
		void ParseMaterial(ResMaterial& dstMaterial, const fastgltf::Asset& srcAsset,const fastgltf::Material& srcMaterial);
		void ParseScene(std::vector<ResScene>& dstScenes, const fastgltf::Asset& srcAsset);
		void ParseSkins(std::vector<ResSkin>& dstSkins, const fastgltf::Asset& srcAsset);
		void ParseAnimation(std::vector<ResAnimationData>& dstAnimations, const fastgltf::Asset& srcAsset);

		void UpdateNodeWorldMatrix(std::vector<ResNode>& dstNodes, int nodeIndex, const DirectX::XMMATRIX& parent);

		fastgltf::Asset							m_asset;
		std::filesystem::path					m_baseDir;
	};

	MeshLoadr::MeshLoadr()
		:m_asset()
	{
	}

	MeshLoadr::~MeshLoadr()
	{
		// DO_NOTHING
	}

	bool MeshLoadr::Load(const wchar_t* filename, ResModel& model)
	{
		if (filename == nullptr)
		{
			return false;
		}

		auto				  path	= ToUTF8(filename);
		std::filesystem::path p		= filename;
		m_baseDir					= p.parent_path();

		fastgltf::Parser parser;

		auto bufferData = fastgltf::GltfDataBuffer::FromPath(p);

		if (bufferData.error() != fastgltf::Error::None)
		{
			return false;
		}

		auto& buffer = bufferData.get();

		auto ext = p.extension().wstring();

		if (ext == L".glb")
		{
			auto data = parser.loadGltfBinary(
				buffer,
				p.parent_path(),
				options,
				fastgltf::Category::All);

			if (data.error() != fastgltf::Error::None)
			{
				return false;
			}

			m_asset = std::move(data.get());
		}
		else
		{
			auto data = parser.loadGltf(
				buffer,
				p.parent_path(),
				options,
				fastgltf::Category::All);

			if (data.error() != fastgltf::Error::None)
			{
				return false;
			}

			m_asset = std::move(data.get());
		}


		// メッシュのメモリを確保
		model.Meshes.clear();
		model.Meshes.resize(m_asset.meshes.size());

		// メッシュデータを変換
		for (size_t i = 0; i < model.Meshes.size(); ++i)
		{
			const auto& pMesh = m_asset.meshes[i];

			model.Meshes[i].Name = m_asset.meshes[i].name;

			for (const auto& primitive : pMesh.primitives)
			{
				auto& dstPrimitive = model.Meshes[i].Primitives.emplace_back();
				ParsePrimitive(dstPrimitive, m_asset, primitive);
			}
		}

		// マテリアルのメモリを確保
		model.Materials.clear();
		model.Materials.resize(m_asset.materials.size());
		model.Materials.shrink_to_fit();

		// マテリアルデータを変換
		for (size_t i = 0; i < model.Materials.size(); ++i)
		{
			const auto& pMaterial = m_asset.materials[i];

			ParseMaterial(model.Materials[i], m_asset,pMaterial);
		}

		ParseNodes(model.Nodes, m_asset);

		ParseSkins(model.Skins, m_asset);

		std::vector<ResScene> scenes;
		ParseScene(scenes, m_asset);

		ParseAnimation(model.Animations, m_asset);

		if (!scenes.empty())
		{
			DirectX::XMMATRIX coordinateConvert = DirectX::XMMatrixIdentity();

			for (auto root : scenes[0].RootNodes)
			{
				UpdateNodeWorldMatrix(
					model.Nodes,
					root,
					coordinateConvert);
			}

			model.RootNodes = std::move(scenes[0].RootNodes);
		}

		m_asset = fastgltf::Asset();

		// 正常終了
		return true;
	}

	void MeshLoadr::ParsePrimitive(ResPrimitive& dstPrimitive, const fastgltf::Asset& srcAsset, const fastgltf::Primitive& srcPrimitive)
	{
		// マテリアルID
		dstPrimitive.MaterialId =
			srcPrimitive.materialIndex ? static_cast<int>(*srcPrimitive.materialIndex) : -1;

		const auto& attributes = srcPrimitive.attributes;

		auto FindAttribute = [&](std::string_view name)->const size_t*
			{
				for (const auto& attr : attributes)
				{
					if (attr.name == name)
					{
						return &attr.accessorIndex;
					}
				}

				return nullptr;
			};

		auto posIt		= FindAttribute("POSITION");
		auto normalIt	= FindAttribute("NORMAL");
		auto uvIt		= FindAttribute("TEXCOORD_0");
		auto tangentIt	= FindAttribute("TANGENT");
		auto jointsIt	= FindAttribute("JOINTS_0");
		auto weightsIt	= FindAttribute("WEIGHTS_0");

		if (!posIt)
		{
			return;
		}

		const auto& posAccessor = srcAsset.accessors[*posIt];

		const auto vertexCount = posAccessor.count;
		dstPrimitive.Vertices.resize(vertexCount);

		// デフォルト初期化
		for (auto& v : dstPrimitive.Vertices)
		{
			v.Position	= { 0,0,0 };
			v.Normal	= { 0,1,0 };
			v.TexCoord	= { 0,0 };
			v.Tangent	= { 0,0,0 ,0};

			// スキニングデータ
			v.BoneIndices[0] = v.BoneIndices[1] = v.BoneIndices[2] = v.BoneIndices[3] = 0;
			v.BoneWeights	 = { 0.0f,0.0f,0.0f,0.0f };
		}

		// POSITION
		fastgltf::iterateAccessorWithIndex
			<fastgltf::math::fvec3>
			(srcAsset, posAccessor, [&](fastgltf::math::fvec3 p, size_t i)
				{
					dstPrimitive.Vertices[i].Position = { p.x(),p.y(),-p.z() };
				});

		// NORMAL
		if (normalIt)
		{
			const auto& accessor = srcAsset.accessors[*normalIt];

			fastgltf::iterateAccessorWithIndex
				<fastgltf::math::fvec3>
				(srcAsset, accessor, [&](fastgltf::math::fvec3 n, size_t i)
					{
						dstPrimitive.Vertices[i].Normal = { n.x(),n.y(),-n.z() };
					});
		}

		// UV
		if (uvIt)
		{
			const auto& accessor = srcAsset.accessors[*uvIt];

			fastgltf::iterateAccessorWithIndex
				<fastgltf::math::fvec2>
				(srcAsset, accessor, [&](fastgltf::math::fvec2 uv, size_t i)
					{
						dstPrimitive.Vertices[i].TexCoord = { uv.x(),1.0f - uv.y() };
					});
		}

		// TANGENT
		if (tangentIt)
		{
			const auto& accessor = srcAsset.accessors[*tangentIt];

			fastgltf::iterateAccessorWithIndex
				<fastgltf::math::fvec4>
				(srcAsset, accessor, [&](fastgltf::math::fvec4 t, size_t i)
					{
						dstPrimitive.Vertices[i].Tangent = { t.x(),t.y(),-t.z(),t.w()};
					});
		}

		if (jointsIt)
		{
			const auto& accessor = srcAsset.accessors[*jointsIt];

			fastgltf::iterateAccessorWithIndex
				<fastgltf::math::uvec4>
				(srcAsset, accessor, [&](fastgltf::math::uvec4 j, size_t i)
					{
						dstPrimitive.Vertices[i].BoneIndices[0] = j.x();
						dstPrimitive.Vertices[i].BoneIndices[1] = j.y();
						dstPrimitive.Vertices[i].BoneIndices[2] = j.z();
						dstPrimitive.Vertices[i].BoneIndices[3] = j.w();
					});
		}

		if (weightsIt)
		{
			const auto& accessor = srcAsset.accessors[*weightsIt];

			fastgltf::iterateAccessorWithIndex
				<fastgltf::math::fvec4>
				(srcAsset, accessor, [&](fastgltf::math::fvec4 w, size_t i)
					{
						dstPrimitive.Vertices[i].BoneWeights.x = w.x();
						dstPrimitive.Vertices[i].BoneWeights.y = w.y();
						dstPrimitive.Vertices[i].BoneWeights.z = w.z();
						dstPrimitive.Vertices[i].BoneWeights.w = w.w();
					});
		}

		// インデックス
		if (srcPrimitive.indicesAccessor.has_value())
		{
			const auto& idxAccessor = srcAsset.accessors[srcPrimitive.indicesAccessor.value()];

			dstPrimitive.Indices.resize(idxAccessor.count);

			fastgltf::iterateAccessorWithIndex<uint32_t>
				(srcAsset, idxAccessor, [&](uint32_t idx, size_t i)
					{
						dstPrimitive.Indices[i] = idx;
					});

			for (size_t i = 0; i < dstPrimitive.Indices.size(); i += 3)
			{
				std::swap(dstPrimitive.Indices[i + 1], dstPrimitive.Indices[i + 2]);
			}
		}

		// 初期設定
		dstPrimitive.Topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

		switch (srcPrimitive.type)
		{
		case fastgltf::PrimitiveType::Triangles:
			dstPrimitive.Topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
			break;

		case fastgltf::PrimitiveType::Lines:
			dstPrimitive.Topology = D3D_PRIMITIVE_TOPOLOGY_LINELIST;
			break;

		case fastgltf::PrimitiveType::TriangleStrip:
			dstPrimitive.Topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
			break;

		case fastgltf::PrimitiveType::LineStrip:
			dstPrimitive.Topology = D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
			break;

		default:
			break;
		}

		if (dstPrimitive.Topology != D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST || dstPrimitive.Indices.empty()) return;

		// メッシュレット生成パラメータ設定
		const size_t max_vertices	= 64;
		const size_t max_triangles	= 124;
		const float  cone_weight	= 0.0f;

		// メッシュレットの最大数を計算
		size_t max_meshlets = meshopt_buildMeshletsBound(dstPrimitive.Indices.size(), max_vertices, max_triangles);

		// 一時バッファの確保
		std::vector<meshopt_Meshlet> localMeshlets(max_meshlets);
		std::vector<unsigned int>	 localMeshletVertices(max_meshlets * max_vertices);
		std::vector<unsigned char>	 localMeshletTriangles(max_meshlets * max_triangles * 3);

		// 位置座標のみのポインタ配列を作る
		std::vector<float> positions;
		positions.reserve(dstPrimitive.Vertices.size() * 3);
		for (const auto& v : dstPrimitive.Vertices)
		{
			positions.push_back(v.Position.x);
			positions.push_back(v.Position.y);
			positions.push_back(v.Position.z);
		}

		// メッシュレット生成
		size_t meshlet_count = meshopt_buildMeshlets(
			localMeshlets.data(),
			localMeshletVertices.data(),
			localMeshletTriangles.data(),
			dstPrimitive.Indices.data(),
			dstPrimitive.Indices.size(),
			positions.data(),
			dstPrimitive.Vertices.size(),
			sizeof(float) * 3,
			max_vertices,
			max_triangles,
			cone_weight);

		// 実際のサイズに切り詰める
		localMeshlets.resize(meshlet_count);

		// 詰め替え
		dstPrimitive.Meshlets.resize(meshlet_count);
		for (size_t i = 0; i < meshlet_count; ++i)
		{
			dstPrimitive.Meshlets[i].VertexCount	 = localMeshlets[i].vertex_count;
			dstPrimitive.Meshlets[i].VertexOffset	 = localMeshlets[i].vertex_offset;
			dstPrimitive.Meshlets[i].PrimitiveCount  = localMeshlets[i].triangle_count;
			dstPrimitive.Meshlets[i].PrimitiveOffset = localMeshlets[i].triangle_offset / 3;
		}

		// 全メッシュレットのオフセットとカウントから最大範囲を計算
		size_t total_unique_vertices = 0;
		if (!localMeshlets.empty())
		{
			total_unique_vertices = localMeshlets.back().vertex_offset + localMeshlets.back().vertex_count;
		}

		dstPrimitive.UniqueVertexIndices.assign(
			localMeshletVertices.begin(),
			localMeshletVertices.begin() + total_unique_vertices);

		size_t total_triangles = (localMeshlets.back().triangle_offset / 3) + localMeshlets.back().triangle_count;
		dstPrimitive.MeshletTriangles.resize(total_triangles);

		for (size_t i = 0; i < total_triangles; ++i)
		{
			uint32_t i0 = localMeshletTriangles[i * 3 + 0];
			uint32_t i1 = localMeshletTriangles[i * 3 + 1];
			uint32_t i2 = localMeshletTriangles[i * 3 + 2];

			uint32_t packedTriangle = (i0 & 0x3FF) | ((i1 & 0x3FF) << 10) | ((i2 & 0x3FF) << 20);

			std::memcpy(&dstPrimitive.MeshletTriangles[i], &packedTriangle, sizeof(uint32_t));
		}

		// AS用境界データを計算
		dstPrimitive.MeshletBounds.resize(meshlet_count);
		for (size_t i = 0; i < meshlet_count; ++i)
		{
			// メッシュオプティマイザーでバウンディング情報計算
			meshopt_Bounds bounds = meshopt_computeMeshletBounds(
				&localMeshletVertices[localMeshlets[i].vertex_offset],
				&localMeshletTriangles[localMeshlets[i].triangle_offset],
				localMeshlets[i].triangle_count,
				positions.data(),
				dstPrimitive.Vertices.size(),
				sizeof(float) * 3);
			
			// 計算後の結果をコピー
			dstPrimitive.MeshletBounds[i].Center[0] = bounds.center[0];
			dstPrimitive.MeshletBounds[i].Center[1] = bounds.center[1];
			dstPrimitive.MeshletBounds[i].Center[2] = bounds.center[2];
			dstPrimitive.MeshletBounds[i].Radius	= bounds.radius;

			dstPrimitive.MeshletBounds[i].ConeApex[0] = bounds.cone_apex[0];
			dstPrimitive.MeshletBounds[i].ConeApex[1] = bounds.cone_apex[1];
			dstPrimitive.MeshletBounds[i].ConeApex[2] = bounds.cone_apex[2];

			dstPrimitive.MeshletBounds[i].ConeAxis[0] = bounds.cone_axis[0];
			dstPrimitive.MeshletBounds[i].ConeAxis[1] = bounds.cone_axis[1];
			dstPrimitive.MeshletBounds[i].ConeAxis[2] = bounds.cone_axis[2];

			dstPrimitive.MeshletBounds[i].ConeCoutoff = bounds.cone_cutoff;
		}

		// CPU用AABB計算
		if (!dstPrimitive.Vertices.empty())
		{
			DirectX::BoundingBox::CreateFromPoints(
				dstPrimitive.BoundingBox,
				dstPrimitive.Vertices.size(),
				&dstPrimitive.Vertices[0].Position,
				sizeof(MeshVertex));
		}
	}

	void MeshLoadr::ParseNodes(std::vector<ResNode>& dstNodes, const fastgltf::Asset& srcAsset)
	{
		dstNodes.resize(srcAsset.nodes.size());

		for (auto& node : dstNodes)
		{
			node.Parent = -1;
			node.LocalMatrix = DirectX::SimpleMath::Matrix::Identity;
		}

		for (size_t i = 0; i < srcAsset.nodes.size(); ++i)
		{
			const auto& src = srcAsset.nodes[i];

			auto& dst = dstNodes[i];

			dst.Name = src.name;

			// mesh
			if (src.meshIndex.has_value())
			{
				dst.MeshIndex = static_cast<int>(*src.meshIndex);
			}

			// children / parent
			for (auto child : src.children)
			{
				dst.Children.push_back(static_cast<int>(child));
				dstNodes[child].Parent = static_cast<int>(i);
			}

			// translation
			if(auto* trs = std::get_if<fastgltf::TRS>(&src.transform))
			{
				dst.Translation =
				{
					trs->translation.x(),
					trs->translation.y(),
					-trs->translation.z()
				};

				dst.Rotation =
				{
					-trs->rotation.x(),
					-trs->rotation.y(),
					trs->rotation.z(),
					trs->rotation.w()
				};

				dst.Scale =
				{
					trs->scale.x(),
					trs->scale.y(),
					trs->scale.z()
				};

				DirectX::XMMATRIX s = DirectX::XMMatrixScaling(dst.Scale.x, dst.Scale.y, dst.Scale.z);
				DirectX::XMMATRIX r = DirectX::XMMatrixRotationQuaternion(DirectX::XMLoadFloat4(&dst.Rotation));
				DirectX::XMMATRIX t = DirectX::XMMatrixTranslation(dst.Translation.x, dst.Translation.y, dst.Translation.z);

				DirectX::XMStoreFloat4x4(&dst.LocalMatrix, s * r * t);
			}
			else if (auto* mat = std::get_if<fastgltf::math::fmat4x4>(&src.transform))
			{
				for (int r = 0; r < 4; ++r)
				{
					for (int c = 0; c < 4; ++c)
					{
						dst.LocalMatrix.m[r][c] = (*mat)[c][r];
					}
				}

				// 左手系変換
				dst.LocalMatrix._13 *= -1.0f;
				dst.LocalMatrix._23 *= -1.0f;
				dst.LocalMatrix._31 *= -1.0f;
				dst.LocalMatrix._32 *= -1.0f;
				dst.LocalMatrix._43 *= -1.0f;
			}
		}
	}

	void MeshLoadr::ParseMaterial(ResMaterial& dstMaterial, const fastgltf::Asset& srcAsset, const fastgltf::Material& srcMaterial)
	{
		// BaseColor
		{
			const auto& c = srcMaterial.pbrData.baseColorFactor;

			dstMaterial.BaseColorFactor = { c[0],c[1],c[2],c[3] };
		}

		// Metallic / Roughness
		dstMaterial.MetallicFactor  = srcMaterial.pbrData.metallicFactor;
		dstMaterial.RoughnessFactor = srcMaterial.pbrData.roughnessFactor;

		// テクスチャパス取得
		auto FillTextureRef = [&](TextureRef& dst,const auto& texInfo)
			{
				dst = {};

				if (!texInfo.has_value())
					return;

				const auto& texture = srcAsset.textures[texInfo->textureIndex];

				if (!texture.imageIndex.has_value())
				{
					return;
				}

				dst.ImageIndex = static_cast<int>(*texture.imageIndex);

				const auto& image = srcAsset.images[*texture.imageIndex];

				dst.FilePath = std::filesystem::path(image.name).wstring();

				// GLTF
				if (auto* uri = std::get_if<fastgltf::sources::URI>(&image.data))
				{
					dst.IsEmbedded = false;

					dst.FilePath = (m_baseDir / uri->uri.fspath()).wstring();

					return;
				}

				// 外部画像をLoadExternalImagesで読み込み済み
				if (auto* array = std::get_if<fastgltf::sources::Array>(&image.data))
				{
					dst.IsEmbedded = true;

					dst.EmbeddedData.assign(
						array->bytes.begin(),
						array->bytes.end());

					std::filesystem::path path(image.name);

					auto ext = path.extension().string();

					if (ext == ".dds")
					{
						dst.MimeType = "image/dds";
					}
					else if (ext == ".png")
					{
						dst.MimeType = "image/png";
					}
					else if (ext == ".jpg" || ext == ".jpeg")
					{
						dst.MimeType = "image/jpeg";
					}

					return;
				}

				// GLB
				if (auto* vec = std::get_if<fastgltf::sources::Vector>(&image.data))
				{
					dst.IsEmbedded = true;

					dst.EmbeddedData.assign(
						vec->bytes.begin(),
						vec->bytes.end());

					dst.MimeType = std::string(fastgltf::getMimeTypeString(vec->mimeType));

					return;
				}

				if (auto* view = std::get_if<fastgltf::sources::BufferView>(&image.data))
				{
					dst.IsEmbedded = true;

					const auto& bufferView = srcAsset.bufferViews[view->bufferViewIndex];

					const auto& buffer     = srcAsset.buffers[bufferView.bufferIndex];

					if (auto* data = std::get_if<fastgltf::sources::Array>(&buffer.data))
					{
						const auto begin = data->bytes.begin() + bufferView.byteOffset;

						const auto end   = begin + bufferView.byteLength;

						dst.EmbeddedData.assign(begin, end);
					}

					dst.MimeType = std::string(fastgltf::getMimeTypeString(view->mimeType));

					return;
				}
				
				return;
			};

		// baseカラー
		FillTextureRef(dstMaterial.BaseColorMap,		 srcMaterial.pbrData.baseColorTexture);
		FillTextureRef(dstMaterial.NormalMap,			 srcMaterial.normalTexture);
		FillTextureRef(dstMaterial.MetallicRoughnessMap, srcMaterial.pbrData.metallicRoughnessTexture);
	}

	void MeshLoadr::ParseScene(std::vector<ResScene>& dstScenes, const fastgltf::Asset& srcAsset)
	{
		dstScenes.resize(srcAsset.scenes.size());

		for (size_t i = 0; i < srcAsset.scenes.size(); ++i)
		{
			const auto& srcScene = srcAsset.scenes[i];

			auto& dstScene = dstScenes[i];

			for (auto nodeIndex : srcScene.nodeIndices)
			{
				dstScene.RootNodes.push_back(static_cast<int>(nodeIndex));
			}
		}
	}

	void MeshLoadr::ParseSkins(std::vector<ResSkin>& dstSkins, const fastgltf::Asset& srcAsset)
	{
		dstSkins.clear();
		if (srcAsset.skins.empty())
		{
			return;
		}

		dstSkins.resize(srcAsset.skins.size());

		for (size_t s = 0; s < srcAsset.skins.size(); ++s)
		{ 
			const auto& srcSkin = srcAsset.skins[s];
			auto&		dstSkin = dstSkins[s];

			// 名前取得
			dstSkin.Name = !srcSkin.name.empty() ? srcSkin.name : "";
			dstSkin.Joints.resize(srcSkin.joints.size());

			// 逆バインド行列
			if (srcSkin.inverseBindMatrices.has_value())
			{
				size_t boneIdx = 0;
				const auto& ibmAccessor = srcAsset.accessors[srcSkin.inverseBindMatrices.value()];

				fastgltf::iterateAccessor<fastgltf::math::fmat4x4>(srcAsset, ibmAccessor, [&](fastgltf::math::fmat4x4 mat)
					{
						if (boneIdx < dstSkin.Joints.size())
						{
							dstSkin.Joints[boneIdx].NodeIndex = static_cast<int>(srcSkin.joints[boneIdx]);

							std::memcpy(&dstSkin.Joints[boneIdx].InverseBindMatrix, mat.data(), sizeof(float) * 16);

							DirectX::SimpleMath::Matrix flipZ = DirectX::SimpleMath::Matrix::CreateScale(1.0f, 1.0f, -1.0f);

							dstSkin.Joints[boneIdx].InverseBindMatrix = flipZ * dstSkin.Joints[boneIdx].InverseBindMatrix * flipZ;

							boneIdx++;
						}
					});
			}
			else
			{
				for (size_t b = 0; b < srcSkin.joints.size(); ++b)
				{
					dstSkin.Joints[b].NodeIndex		    = static_cast<int>(srcSkin.joints[b]);
					dstSkin.Joints[b].InverseBindMatrix = DirectX::SimpleMath::Matrix::Identity;
				}
			}
		}
	}

	void MeshLoadr::ParseAnimation(std::vector<ResAnimationData>& dstAnimations, const fastgltf::Asset& srcAsset)
	{
		dstAnimations.clear();
		dstAnimations.resize(srcAsset.animations.size());

		for (size_t i = 0; i < srcAsset.animations.size(); ++i)
		{
			const auto& srcAnim = srcAsset.animations[i];
			auto& dstAnim = dstAnimations[i];

			// アニメーション名取得
			dstAnim.Name = !srcAnim.name.empty() ? std::string(srcAnim.name) : "Anim_" + std::to_string(i);
			dstAnim.Duration = 0.0f;

			// チャンネルの解析
			for (const auto& channel : srcAnim.channels)
			{
				// ノードの指定が無ければスキップ
				if (!channel.nodeIndex.has_value()) continue;

				ResAnimChannel dstChannel;
				dstChannel.NodeIndex = static_cast<int>(channel.nodeIndex.value());

				// サンプラーの取得
				const auto& sampler			= srcAnim.samplers[channel.samplerIndex];
				const auto& inputAccessor	= srcAsset.accessors[sampler.inputAccessor];	// 時間データ
				const auto& outputAccessor	= srcAsset.accessors[sampler.outputAccessor];	// 変換データ

				// 時間のパース
				fastgltf::iterateAccessor<float>(srcAsset, inputAccessor, [&](float time) {
					dstChannel.Sampler.Keyframes.push_back(time);
					dstAnim.Duration = std::max(dstAnim.Duration, time);
					});

				// 変換値のパース
				if (channel.path == fastgltf::AnimationPath::Translation)
				{
					dstChannel.Target = ResAnimChannel::TargetType::Translation;
					fastgltf::iterateAccessor<fastgltf::math::fvec3>(srcAsset, outputAccessor, [&](fastgltf::math::fvec3 v) {
						dstChannel.Sampler.Translations.push_back(DirectX::SimpleMath::Vector3(v[0], v[1], -v[2]));
						});
				}
				else if (channel.path == fastgltf::AnimationPath::Rotation)
				{
					dstChannel.Target = ResAnimChannel::TargetType::Rotation;
					fastgltf::iterateAccessor<fastgltf::math::fvec4>(srcAsset, outputAccessor, [&](fastgltf::math::fvec4 v) {
						// クォータニオン (X, Y, Z, W)
						dstChannel.Sampler.Rotations.push_back(DirectX::SimpleMath::Quaternion(v[0], v[1], -v[2], -v[3]));
						});
				}
				else if (channel.path == fastgltf::AnimationPath::Scale)
				{
					dstChannel.Target = ResAnimChannel::TargetType::Scale;
					fastgltf::iterateAccessor<fastgltf::math::fvec3>(srcAsset, outputAccessor, [&](fastgltf::math::fvec3 v) {
						dstChannel.Sampler.Scales.push_back(DirectX::SimpleMath::Vector3(v[0], v[1], v[2]));
						});
				}

				dstAnim.Channels.push_back(std::move(dstChannel));
			}
		}
	}

	void MeshLoadr::UpdateNodeWorldMatrix(std::vector<ResNode>& dstNodes, int nodeIndex, const DirectX::XMMATRIX& parent)
	{
		auto& node = dstNodes[nodeIndex];

		DirectX::XMMATRIX local = DirectX::XMLoadFloat4x4(&node.LocalMatrix);

		DirectX::XMMATRIX world = parent * local;

		DirectX::XMStoreFloat4x4(&node.WorldMatrix, world);

		for (auto child : node.Children)
		{
			UpdateNodeWorldMatrix(dstNodes, child, world);
		}
	}
} // namespace anonymous

#define FMT_FLOAT4  DXGI_FORMAT_R32G32B32A32_FLOAT
#define FMT_FLOAT3	DXGI_FORMAT_R32G32B32_FLOAT
#define FMT_FLOAT2	DXGI_FORMAT_R32G32_FLOAT
#define FMT_UINT4	DXGI_FORMAT_R32G32B32A32_UINT
#define APPEND		D3D12_APPEND_ALIGNED_ELEMENT
#define IL_VERTEX	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA

const D3D12_INPUT_ELEMENT_DESC MeshVertex::InputElements[] = {
	{"POSITION",	0,FMT_FLOAT3,0,APPEND,IL_VERTEX,0},
	{"NORMAL"  ,	0,FMT_FLOAT3,0,APPEND,IL_VERTEX,0},
	{"TEXCOORD",	0,FMT_FLOAT2,0,APPEND,IL_VERTEX,0},
	{"TANGENT" ,	0,FMT_FLOAT4,0,APPEND,IL_VERTEX,0},
	{"BLENDINDICES",0,FMT_UINT4 ,0,APPEND,IL_VERTEX,0}, 
	{"BLENDWEIGHT" ,0,FMT_FLOAT4,0,APPEND,IL_VERTEX,0}
};

const D3D12_INPUT_LAYOUT_DESC MeshVertex::InputLayout = {
	MeshVertex::InputElements,
	_countof(MeshVertex::InputElements)
};

static_assert(sizeof(MeshVertex) == 80, "Vertex struct/layout mismatch");

bool LoadModelData(const wchar_t* filename, ResModel& model)
{
	MeshLoadr loader;
	return loader.Load(filename, model);
}
