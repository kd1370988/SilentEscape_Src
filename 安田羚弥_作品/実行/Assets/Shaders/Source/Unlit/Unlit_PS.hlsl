#include "../BRDF.hlsli"

#ifndef MIN_DIST
#define MIN_DIST (0.01)
#endif

struct PSInput
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
};

cbuffer BindlessConfig : register(b4)
{
    uint g_MaterialBufferIdx;
}

cbuffer MeshConfig : register(b5)
{
    uint g_MaterialID;
}

struct MaterialData
{
    float4 baseColor;
    float metallic;
    float roughness;
    
    uint baseColorIndex;
    uint normalIndex;
    uint metallicRoughnessIndex;
    
    float reflectivity;
    float absorption;
    
    float highlight;
};

SamplerState g_Sampler : register(s0);

float4 main(PSInput input) : SV_TARGET0
{
    // マテリアルの情報を取得
    StructuredBuffer<MaterialData> materials = ResourceDescriptorHeap[g_MaterialBufferIdx];
    MaterialData mat = materials[g_MaterialID];
    
    // テクスチャを取得
    Texture2D texBaseColor = ResourceDescriptorHeap[mat.baseColorIndex];
    
    // ベースカラー 
    float4 texColor = texBaseColor.Sample(g_Sampler, input.TexCoord);
    
    float4 finalColor = texColor * mat.baseColor;

    return finalColor;
}
