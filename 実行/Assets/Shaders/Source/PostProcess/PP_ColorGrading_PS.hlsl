struct VSOutput
{
    float4 Position : SV_Position;
    float2 TexCoord : TEXCOORD;
};

cbuffer ColorGradingData : register(b0)
{
    float Brightness;
    float Contrast;
    float Saturation;
    float Padding;
}

cbuffer TextureIndices : register(b1)
{
    uint SceneColorIndex;
}

SamplerState g_LinearClamp : register(s0);

float4 main(VSOutput input) : SV_TARGET
{
    Texture2D sceneTexture = ResourceDescriptorHeap[SceneColorIndex];
    
    float3 color = sceneTexture.Sample(g_LinearClamp, input.TexCoord).rgb;
    
   // Brightness
    color += Brightness;
    
    // Contrast
    color = (color - 0.5f) * Contrast + 0.5f;
    
    // Saturation
    float luminace = dot(color, float3(0.2126f, 0.7152f, 0.0722f));
    
    color = lerp(luminace.xxx, color, Saturation);
    
    return float4(color, 1.0f);
}