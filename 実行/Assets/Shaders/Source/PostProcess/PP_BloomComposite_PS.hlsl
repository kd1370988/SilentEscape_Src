struct VSOutPut
{
    float4 Pos : SV_POSITION;
    float2 UV : TEXCOORD0;
};

cbuffer BloomData : register(b0)
{
    float Threshold;
    float Knee;
    float Intensity;
    float Padding;
}

cbuffer TextureIndices : register(b1)
{
    uint SceneColorIndex;
    uint BloomIndex;
}

SamplerState g_LinearClamp : register(s0);

float4 main(VSOutPut input) : SV_TARGET
{
    Texture2D sceneTexture = ResourceDescriptorHeap[SceneColorIndex];
    Texture2D bloomTexture = ResourceDescriptorHeap[BloomIndex];
    
    float3 sceneColor = sceneTexture.Sample(g_LinearClamp, input.UV).rgb;
    
    float3 bloomColor = bloomTexture.Sample(g_LinearClamp, input.UV).rgb;
    
    float3 color = sceneColor + bloomColor * Intensity;
    
	return float4(color, 1.0f);
}