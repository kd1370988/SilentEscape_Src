#include "../BRDF.hlsli"

#ifndef MIN_DIST
#define MIN_DIST (0.01)
#endif

struct PSInput
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
    float3 T : TEXCOORD1;
    float3 B : TEXCOORD2;
    float3 N : TEXCOORD3;
};

struct PSOutput
{
    // アルベド・ラフネス
    float4 GBuffer0 : SV_Target0;
    
    // ワールド法線・メタリック
    float4 GBuffer1 : SV_Target1;

    // エミッシブ・AOマスク値
    float4 GBuffer2 : SV_Target2;
    
    // アウトライン対象マスク
    float4 GBuffer3 : SV_Target3;
};

cbuffer CbMesh : register(b1)
{
    row_major float4x4 World;
    
    uint MeshletIndex;
    uint VertexIndex;
    uint UniqueIndex;
    uint PrimitiveIndex;

    uint IsSkinned;
    
    uint BoundsIndex;
    uint MeshletCount_SubMesh;
    
    uint IsOutlineTarget;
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
    float  metallic;
    float  roughness;
    
    uint baseColorIndex;
    uint normalIndex;
    uint metallicRoughnessIndex;
    
    float reflectivity;
    float absorption;
    
    float highlight;
};

SamplerState g_Sampler : register(s0);

PSOutput main(PSInput input,bool isFrontFace : SV_IsFrontFace)
{
    PSOutput output = (PSOutput) 0;
    
    StructuredBuffer<MaterialData> materials = ResourceDescriptorHeap[g_MaterialBufferIdx];
    MaterialData                   mat       = materials[g_MaterialID];
    
    Texture2D texBaseColor      = ResourceDescriptorHeap[mat.baseColorIndex];
    Texture2D texNormal         = ResourceDescriptorHeap[mat.normalIndex];
    Texture2D texMetallicRough  = ResourceDescriptorHeap[mat.metallicRoughnessIndex];
    
    // ベースカラー 
    float4 texColor  = texBaseColor.Sample(g_Sampler, input.TexCoord);
    // ノーマルマップ
    float3 normalMap = texNormal.Sample(g_Sampler, input.TexCoord).rgb;
    // メタリックラフネス B = Metallic,G = Roughness
    float2 pbrParams = texMetallicRough.Sample(g_Sampler, input.TexCoord).bg;
    
    // パラメータの計算
    float4 finalBaseColor = texColor * mat.baseColor;
    float  metallic       = pbrParams.x * mat.metallic;
    float  roughness      = max(pbrParams.y * mat.roughness, 0.05f);
    
    // マテリアルを選択されていたら即座にベースの反対の色で返す
    if (mat.highlight > 0.5f)
    {
        float3  glowColor       = float3(0.0f, 1.0f, 1.0f);
        float   glowIntensity   = 5.0f;
        finalBaseColor          = float4(glowColor * glowIntensity, 1.0f);
    }
    
    // 法線の計算
    float3 N = normalize(input.N);
    if (length(input.T) > 0.001)
    {
        float3   T   = normalize(input.T);
        float3   B   = normalize(input.B);
        float3x3 TBN = float3x3(T, B, N);

        float3 nMap = normalMap * 2.0f - 1.0f;
        N           = normalize(mul(nMap, TBN));
    }

    // 裏面なら法線をひっくり返す
    if(!isFrontFace)
    {
        N = -N;
    }
    
    // ハイライトの処理
    float3 emissive = float3(0.0f, 0.0f, 0.0f);
    if (mat.highlight > 0.5f)
    {
        emissive = float3(0.0f,5.0f, 5.0f);
    }
    
    // G-Bufferへ書き込み
    output.GBuffer0 = float4(finalBaseColor.rgb,roughness);
    output.GBuffer1 = float4(N, metallic);
    output.GBuffer2 = float4(emissive, 1.0f);
    output.GBuffer3 = float4(IsOutlineTarget, 0.0f, 0.0f, 1.0f);
    
    return output;
}
