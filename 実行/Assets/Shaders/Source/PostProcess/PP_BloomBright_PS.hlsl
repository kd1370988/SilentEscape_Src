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
    uint Padding0;
}

SamplerState g_LinearClamp : register(s0);

float4 main(VSOutPut input) : SV_TARGET
{
    Texture2D texture = ResourceDescriptorHeap[SceneColorIndex];
    
    float3 color = texture.Sample(g_LinearClamp, input.UV).rgb;

    float luminance = dot(color, float3(0.2126f, 0.7152f, 0.0722f));
    
    float knee = Threshold * Knee;
    
    float soft = luminance - Threshold + knee;
    soft = clamp(soft, 0.0f, 2.0f * knee);
    
    float contribution = max(soft, luminance - Threshold);
    
    contribution /= max(luminance, 0.0001f);

    color *= contribution;

	return float4(color, 1.0f);
}