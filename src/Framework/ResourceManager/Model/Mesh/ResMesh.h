#pragma once

// =====================================
// Includes
// =====================================

// =====================================
// TextureRef structure
// =====================================
struct TextureRef
{
	int			 ImageIndex = -1;	// テクスチャのイメージ番号
	std::wstring FilePath;			// テクスチャファイルパス

	bool				   IsEmbedded = false;	// 埋め込みテクスチャ
	std::vector<std::byte> EmbeddedData;

	std::string MimeType;		// png/jpeg/dds
};

// =====================================
// ResNode structure
// =====================================
struct ResNode
{
	std::string Name;			// ノード名

	int MeshIndex = -1;			// メッシュ番号

	int				 Parent = -1;	// 親ノード
	std::vector<int> Children;		// 子ノード

	DirectX::SimpleMath::Vector3 Translation = { 0,0,0 };
	DirectX::SimpleMath::Vector4 Rotation = { 0,0,0,1 };
	DirectX::SimpleMath::Vector3 Scale = { 1,1,1 };

	DirectX::SimpleMath::Matrix LocalMatrix = {};
	DirectX::SimpleMath::Matrix WorldMatrix = {};
};

// =====================================
// ResScene structure
// =====================================
struct ResScene
{
	std::vector<int> RootNodes; // シーンのルートノード番号
};

// =====================================
// ResMaterial structure
// =====================================
struct ResMaterial
{
	DirectX::XMFLOAT4 BaseColorFactor;

	float MetallicFactor;
	float RoughnessFactor;

	TextureRef	BaseColorMap;			// ベースカラーマップファイルパス
	TextureRef	NormalMap;				// 法線マップファイルパス
	TextureRef	MetallicRoughnessMap;	// メタリックラフネスマップパス
	TextureRef	OcclusionMap;			// オクルージョンマップパス

	uint32_t PSID = 0;
	PipelineManager::PipelineDesc::BlendMode Blend = PipelineManager::PipelineDesc::BlendMode::Opaque;
};

// =====================================
// MeshVertex structure
// =====================================
struct MeshVertex
{
	DirectX::XMFLOAT3 Position;
	DirectX::XMFLOAT3 Normal;
	DirectX::XMFLOAT2 TexCoord;
	DirectX::XMFLOAT4 Tangent;
	
	// スキニング用
	uint32_t		  BoneIndices[4] = { 0,0,0,0 };
	DirectX::XMFLOAT4 BoneWeights	 = { 0.0f,0.0f,0.0f,0.0f };

	MeshVertex() = default;
	MeshVertex(
		DirectX::XMFLOAT3 const& position,
		DirectX::XMFLOAT3 const& normal,
		DirectX::XMFLOAT2 const& texCoord,
		DirectX::XMFLOAT4 const& tangent,
		const uint32_t* indices = nullptr,
		const DirectX::XMFLOAT4* weights = nullptr)
		: Position(position)
		, Normal(normal)
		, TexCoord(texCoord)
		, Tangent(tangent)
	{
		if (indices)
		{
			for (int i = 0; i < 4; ++i)
			{
				BoneIndices[i] = indices[i];
			}
		}
		if (weights)
		{
			BoneWeights = *weights;
		}
	}

	static const D3D12_INPUT_LAYOUT_DESC InputLayout;

private:
	static const int InputElementCount = 6;
	static const D3D12_INPUT_ELEMENT_DESC InputElements[InputElementCount];
};

// =====================================
// ResMeshlet structure
// =====================================
struct ResMeshlet
{
	uint32_t VertexOffset;		// 頂点番号オフセット
	uint32_t VertexCount;		// 頂点数
	uint32_t PrimitiveOffset;	// プリミティブ番号オフセット
	uint32_t PrimitiveCount;	// プリミティブ数
};

// =====================================
// ResMeshletTriangle structure
// =====================================
struct ResMeshletTriangle
{
	uint32_t Index0		: 10;	// 出力頂点番号０
	uint32_t Index1		: 10;	// 出力頂点番号１
	uint32_t Index2		: 10;	// 出力頂点番号２
	uint32_t Reserved	: 2;	// 予約領域
};

// =====================================
// ResMeshletBounds structure
// =====================================
struct ResMeshletBounds
{
	float Center[3];
	float Radius;
	float ConeApex[3];
	float ConeCoutoff;
	float ConeAxis[3];
	float padding;
};

// =====================================
// ResPrimitive structure
// =====================================
struct ResPrimitive
{
	std::vector<MeshVertex>		Vertices;			// 頂点データ配列
	std::vector<uint32_t>		Indices;			// インデックスデータ配列
	int							MaterialId = -1;	// マテリアル番号

	// プリミティブトポロジー
	D3D_PRIMITIVE_TOPOLOGY		Topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

	std::vector<ResMeshlet>			Meshlets;			 // メッシュレット
	std::vector<uint32_t>			UniqueVertexIndices; // ユニーク頂点インデックス
	std::vector<ResMeshletTriangle>	MeshletTriangles;	 // プリミティブインデックス

	uint32_t MeshletCount		= 0;
	uint32_t StartMeshletIndex  = 0;

	std::vector<ResMeshletBounds> MeshletBounds;
	DirectX::BoundingBox		  BoundingBox;
};

// =====================================
// ResMesh structure
// =====================================
struct ResMesh
{
	std::string				  Name;			// メッシュ名
	std::vector<ResPrimitive> Primitives;	// プリミティブ配列
};

// =====================================
// ResAnimation structure
// =====================================
	// キーフレームの対象構造
struct ResAnimSampler
{
	std::vector<float> Keyframes;	// キーフレームの時間配列
	// 対象となるプロパティ配列
	std::vector<DirectX::SimpleMath::Vector3>    Translations;
	std::vector<DirectX::SimpleMath::Quaternion> Rotations;
	std::vector<DirectX::SimpleMath::Vector3>	 Scales;
};

// アニメーションカーブ構造
struct ResAnimChannel
{
	uint32_t NodeIndex = 0;	// 動かすノード

	enum class TargetType
	{
		Translation,
		Rotation,
		Scale
	};
	TargetType Target = TargetType::Translation;	// 動かす場所

	ResAnimSampler Sampler; // キーフレームデータ
};

// アニメーション用データ構造
struct ResAnimationData
{
	std::string				 Name;				// アニメーション名
	float					 Duration = 0.0f;	// 全体の長さ
	std::vector<ResAnimChannel> Channels;			// 全アニメーションカーブ
};

// =====================================
// ResBoneInfo structure
// =====================================
struct ResBoneInfo
{
	int NodeIndex = -1;
	DirectX::SimpleMath::Matrix InverseBindMatrix = DirectX::SimpleMath::Matrix::Identity;
};

struct ResSkin
{
	std::string Name;
	std::vector<ResBoneInfo> Joints;
};

// =====================================
// ResMaterial structure
// =====================================
struct ResModel
{
	std::vector<ResNode> Nodes;		// ノードツリー
	std::vector<int>	 RootNodes;	// シーンのルート

	std::vector<ResMesh>	 Meshes;
	std::vector<ResMaterial> Materials;

	// ボーン
	std::vector<ResSkin> Skins;

	// アニメーション
	std::vector<ResAnimationData> Animations;
};

//! @brief メッシュロード関数
//! 
//! @param[in] filename メッシュファイルパス
//! @param[out] model モデルデータの格納先
//! @retval true ロード成功
//! @retval false ロード失敗
bool LoadModelData(
	const wchar_t* filename,
	ResModel& model);