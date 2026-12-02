struct VSInput
{
    float3 Position : POSITION;
    float3 Normal : NORMAL;
    float2 TexCoord : TEXCOORD;
    float3 Tangent : TANGENT;
    
    // スキニング用データ
    uint4 BoneIndices : BLENDINDICES;
    float4 BoneWeights : BLENDWEIGHT;
};

struct PSInput
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD;
    float3 WorldPos : WORLD_POS;
    float3 T : TEXCOORD2;
    float3 B : TEXCOORD3;
    float3 N : TEXCOORD4;
};

cbuffer CbTransform : register(b0)
{
    float4x4 ViewProj;
    float3 CameraPos;
};

cbuffer CbMesh : register(b1)
{
    float4x4 World;
    float4x4 BoneMatrices[256];
    uint IsSkinned;
};

PSInput main(VSInput input)
{
    PSInput output = (PSInput) 0;
    
    float4 localPos = float4(input.Position, 1.0f);
    float3 localNormal = input.Normal;
    float3 localTangent = input.Tangent;
    
    // ---------- スキニング -------------
    if (IsSkinned == 1)
    {
        float4x4 skinMatrix =
            BoneMatrices[input.BoneIndices.x] * input.BoneWeights.x +
            BoneMatrices[input.BoneIndices.y] * input.BoneWeights.y +
            BoneMatrices[input.BoneIndices.z] * input.BoneWeights.z +
            BoneMatrices[input.BoneIndices.w] * input.BoneWeights.w;
        
        localPos     = mul(float4(input.Position, 1.0f), skinMatrix);
        localNormal  = mul(input.Normal, (float3x3) skinMatrix);
        localTangent = mul(input.Tangent, (float3x3) skinMatrix);
    }
    // -----------------------------------
    
    float4 worldPos = mul(localPos,World);
    float4 projPos  = mul(worldPos, ViewProj);
    
    output.Position = projPos;
    output.TexCoord = input.TexCoord;
    output.WorldPos = worldPos.xyz;
    
    // 基底ベクトル
    float3 N = normalize(mul(localNormal, (float3x3) World));
    float3 T = normalize(mul(localTangent, (float3x3) World));
    float3 B = normalize(cross(N, T));
    
    // 基底変換行列の逆行列
    output.T = T;
    output.B = B;
    output.N = N;
    
    return output;
}