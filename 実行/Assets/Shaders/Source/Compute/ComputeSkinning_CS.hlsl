struct StaticVertex
{
    float3 Position;
    float3 Normal;
    float2 TexCoord;
    float4 Tangent;
    uint4  BoneIndices;
    float4 BoneWeights;
};

struct SkinnedVertex
{
    float3 Position;
    float3 Normal;
    float2 TexCoord;
    float4 Tangent;
};

struct SkinningConstants
{
    row_major matrix BoneMatrices[256];
};

ConstantBuffer<SkinningConstants> g_SkinningCB : register(b0);

cbuffer CbSkinningConfig : register(b1)
{
    uint g_InputSrvIndex;
    uint g_OutputUavIndex;
    uint TotalVertexCount;
}

[numthreads(64, 1, 1)]
void main( uint3 DTid : SV_DispatchThreadID )
{
    if(DTid.x >= TotalVertexCount)
    {
        return;
    }
    
    StructuredBuffer<StaticVertex>    InputBuffer  = ResourceDescriptorHeap[g_InputSrvIndex];
    RWStructuredBuffer<SkinnedVertex> OutputBuffer = ResourceDescriptorHeap[g_OutputUavIndex];

    StaticVertex vin = InputBuffer[DTid.x];
    
    float4 skinnedPos       = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float3 skinnedNormal    = float3(0.0f, 0.0f, 0.0f);
    float3 skinnedTangent   = float3(0.0f, 0.0f, 0.0f);
    
    for (int i = 0; i < 4; ++i)
    {
        float weight = vin.BoneWeights[i];
        
        if (weight <= 0.0f)
            continue;
        
        uint boneIndex = vin.BoneIndices[i];
        
        if(boneIndex >= 256)
            continue;
        
        matrix boneMat = g_SkinningCB.BoneMatrices[boneIndex];
        
        skinnedPos      += weight * mul(float4(vin.Position, 1.0f), boneMat);
        skinnedNormal   += weight * mul(float4(vin.Normal, 0.0f), boneMat).xyz;
        skinnedTangent  += weight * mul(float4(vin.Tangent.xyz, 0.0f), boneMat).xyz;
    }

    SkinnedVertex vout;
    vout.Position   = skinnedPos.xyz;
    vout.Normal     = normalize(skinnedNormal);
    vout.Tangent    = float4(normalize(skinnedTangent), vin.Tangent.w);
    vout.TexCoord   = vin.TexCoord;
    
    OutputBuffer[DTid.x] = vout;
}