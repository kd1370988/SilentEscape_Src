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

struct ShadowOutput
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
};

cbuffer CbStaticShadow : register(b0)
{
    row_major float4x4 LightViewProj;
    float4 LightFrustumPlanes[6];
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

cbuffer CbSubMeshConfig : register(b2)
{
    uint g_StartMeshletIndex;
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
    StructuredBuffer<MeshVertex> g_Vertices         = ResourceDescriptorHeap[VertexIndex];
    
    uint actualMehletIndex = p.MeshletIndices[gid];
    
    Meshlet meshlet = g_Meshlets[actualMehletIndex];
    
    SetMeshOutputCounts(meshlet.VertexCount, meshlet.PrimitiveCount);
    
    if (gtid < meshlet.VertexCount)
    {
        uint vIndex = g_UniqueVertIdxs[meshlet.VertexOffset + gtid];
        MeshVertex v = g_Vertices[vIndex];
        
        float4 localPos = float4(v.Position, 1.0f);
        float4 worldPos = mul(localPos,World);

        ShadowOutput output = (ShadowOutput) 0;
        
        output.Position = mul(worldPos, LightViewProj);
        output.TexCoord = v.TexCoord;
        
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