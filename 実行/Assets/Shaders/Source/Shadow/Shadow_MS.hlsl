struct Meshlet
{
    uint VertexOffset;
    uint VertexCount;
    uint PrimitiveOffset;
    uint PrimitiveCount;
};

struct MeshVertex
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

struct ShadowOutput
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
};

cbuffer CbCascadeShadow : register(b0)
{
    row_major float4x4 LightViewProj[3];
    float4 LightFrustumPlanes[3][6];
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
};

cbuffer CbShadowConfig : register(b2)
{
    uint g_CascadeIndex;
}

#define MAX_VERTICES 64
#define MAX_PRIMITIVES 128

#define AS_GROUP_SIZE 32
struct AmplicationPayload
{
    uint MeshletIndices[AS_GROUP_SIZE];
};

[outputtopology("triangle")]
[numthreads(MAX_VERTICES, 1, 1)]
void main(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    in payload AmplicationPayload p,
    out indices uint3 triangles[MAX_PRIMITIVES],
    out vertices ShadowOutput verts[MAX_VERTICES]
)
{
    StructuredBuffer<Meshlet>    g_Meshlets         = ResourceDescriptorHeap[MeshletIndex];
    StructuredBuffer<uint>       g_UniqueVertIdxs   = ResourceDescriptorHeap[UniqueIndex];
    StructuredBuffer<uint>       g_PackedTriangles  = ResourceDescriptorHeap[PrimitiveIndex];
    
    uint actualMehletIndex = p.MeshletIndices[gid];
    
    Meshlet meshlet = g_Meshlets[actualMehletIndex];
    
    SetMeshOutputCounts(meshlet.VertexCount, meshlet.PrimitiveCount);
    
    if (gtid < meshlet.VertexCount)
    {
        uint vIndex = g_UniqueVertIdxs[meshlet.VertexOffset + gtid];
        
        float3 localPos = float3(0.0f,0.0f,0.0f);
        float2 texCoord = float2(0.0f, 0.0f);

        // スキニング
        if (IsSkinned == 1)
        {
            StructuredBuffer<SkinnedVertex> g_SkinnedVertices = ResourceDescriptorHeap[VertexIndex];
            SkinnedVertex                   v                 = g_SkinnedVertices[vIndex];
            
            localPos = v.Position;
            texCoord = v.TexCoord;
        }
        else
        {
            StructuredBuffer<MeshVertex> g_StaticVertices = ResourceDescriptorHeap[VertexIndex];
            MeshVertex                   v                = g_StaticVertices[vIndex];
            
            localPos = v.Position;
            texCoord = v.TexCoord;
        }
        
        ShadowOutput output   = (ShadowOutput) 0;
        float4       worldPos = mul(float4(localPos, 1.0f), World);
        
        output.Position = mul(worldPos, LightViewProj[g_CascadeIndex]);
        output.TexCoord = float2(texCoord.x, 1.0f - texCoord.y);
        
        verts[gtid] = output;
    }

    for (uint i = gtid; i < meshlet.PrimitiveCount; i += MAX_VERTICES)
    {
        uint packedIndices = g_PackedTriangles[meshlet.PrimitiveOffset + i];
        
        uint3 primIndices;
        primIndices.x = packedIndices & 0x3FF;
        primIndices.y = (packedIndices >> 10) & 0x3FF;
        primIndices.z = (packedIndices >> 20) & 0x3FF;
        
        triangles[i] = primIndices;
    }
}