#pragma once

//========================================
// Includes
//========================================
#include "../Pipeline/PipelineManager.h"

// =================================
// Forward Declarations
// =================================
class MaterialManager;

///========================================
// Material Class
///========================================
class Material
{
public:

	struct MaterialData
	{
		// 描画用
		DirectX::SimpleMath::Vector4 BaseColor;
		float						 Metallic;
		float						 Roughness;

		UINT BaseColorIndex;
		UINT NormalIndex;
		UINT MetallicRoughnessIndex;

		// サウンド用
		float Reflectivity; // 音反射率
		float Absorption;	// 音吸収率

		float Highlight = 0.0f;
	};

	enum class TEXTURE_USAGE
	{
		BASE_COLOR = 0,
		NORMAL,
		METALLICROUGHNESS,

		COUNT
	};

	Material(uint32_t defaultTexIndex,uint32_t defaultNormalIndex);
	~Material() = default;

	void SetTexture(TEXTURE_USAGE usage, uint32_t textureIndex);

	void SetBlendMode(PipelineManager::PipelineDesc::BlendMode mode)
	{
		m_blendMode = mode;
	}

	void SetData(MaterialData data)
	{
		m_data = data;
	}

	const MaterialData& GetData() const;

	PipelineManager::PipelineDesc::BlendMode GetBlendMode() const
	{
		return m_blendMode;
	}

	void SetID(uint32_t id)
	{
		m_id = id;
	}
	uint32_t GetID() const
	{
		return m_id;
	}

	void DrawImGui(MaterialManager& manager, const std::string& materialName);
	nlohmann::json Serialize() const;
	void Deserialize(const nlohmann::json& jsonObj);

	void SetSavePath(const std::string& path)
	{
		m_savePath = path;
	}
	const std::string& GetSavePath() const
	{
		return m_savePath;
	}

	void Save();
	bool IsDirty() const
	{
		return m_isDirty;
	}

private:

	MaterialData				 m_data;			// マテリアル情報
	PipelineManager::PipelineDesc::BlendMode m_blendMode = PipelineManager::PipelineDesc::BlendMode::Opaque;
	uint32_t					 m_id = 0;			// ID
	std::string					 m_savePath;		// Jsonの保存パス
	bool						 m_isDirty = false; // 変更フラグ
};