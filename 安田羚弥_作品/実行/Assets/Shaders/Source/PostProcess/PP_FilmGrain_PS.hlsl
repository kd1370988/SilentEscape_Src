struct VSOutput
{
    float4 Position : SV_Position;
    float2 TexCoord : TEXCOORD;
};

cbuffer FilmGrainData : register(b0)
{
    float Intensity;
    float Time;
    float ScreenWidth;
    float ScreenHeight;
}

cbuffer TextureIndices : register(b1)
{
    uint SceneColorIndex;
}

SamplerState g_LinearClamp : register(s0);

float Random(float2 uv)
{
    return frac(sin(dot(uv, float2(12.9898f, 78.233f))) * 43758.5453f);
}

float4 main(VSOutput input) : SV_TARGET
{
    Texture2D sceneTexture = ResourceDescriptorHeap[SceneColorIndex];
    
    float3 color = sceneTexture.Sample(g_LinearClamp, input.TexCoord).rgb;
    
   // 解像度にい陣しにくいノイズ座標
    float2 noiseUV = input.TexCoord * float2(ScreenWidth, ScreenHeight);
    
    // 時間でノイズを変化させる
    noiseUV += Time * 60.0f;
    
    float noise = Random(noiseUV);
    
    // -1～1
    noise = noise * 2.0f - 1.0f;
    
    color += noise * Intensity;
    
    return float4(color, 1.0f);
}