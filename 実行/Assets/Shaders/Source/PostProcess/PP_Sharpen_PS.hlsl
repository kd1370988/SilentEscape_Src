struct VSOutput
{
    float4 Position : SV_Position;
    float2 TexCoord : TEXCOORD;
};

cbuffer SharpenData : register(b0)
{
    float Intensity;
    float ScreenWidth;
    float ScreenHeight;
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
    
    float2 texelSize = float2(1.0f / ScreenWidth, 1.0f / ScreenHeight);
    
    float3 center = sceneTexture.Sample(g_LinearClamp, input.TexCoord).rgb;
    
    float3 up    = sceneTexture.Sample(g_LinearClamp, input.TexCoord + float2(0.0f, -texelSize.y)).rgb;
    float3 down  = sceneTexture.Sample(g_LinearClamp, input.TexCoord + float2(0.0f,  texelSize.y)).rgb;
    float3 left  = sceneTexture.Sample(g_LinearClamp, input.TexCoord + float2(-texelSize.x, 0.0f)).rgb;
    float3 right = sceneTexture.Sample(g_LinearClamp, input.TexCoord + float2( texelSize.x, 0.0f)).rgb;

    float3 sharpen = center * 5.0f - up - down - left - right;
    
    float3 color = lerp(center, sharpen, Intensity);
    
    return float4(color, 1.0f);
}