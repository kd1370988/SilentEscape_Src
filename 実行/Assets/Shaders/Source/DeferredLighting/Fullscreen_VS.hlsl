struct VSOutPut
{
    float4 Pos : SV_POSITION;
    float2 UV : TEXCOORD0;
};

VSOutPut main(uint vertexID : SV_VertexID)
{
    VSOutPut output;
    
    output.UV = float2((vertexID << 1) & 2, vertexID & 2);

    output.Pos = float4(output.UV * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f), 0.0f,1.0f);

    return output;
}