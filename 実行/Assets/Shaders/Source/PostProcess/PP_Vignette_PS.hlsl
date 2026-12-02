struct VSOutput
{
    float4 Position : SV_Position;
    float2 TexCoord : TEXCOORD;
};

cbuffer VignetteData : register(b0)
{
    float Radius;
    float Softness;
    float Intensity;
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
    
    // 画面中央からの距離
    float2 uv = input.TexCoord - 0.5f;
    float distance = length(uv);
    
    // 端に行くほど暗くする
    float vignette = smoothstep(Radius, Radius - Softness, distance);
    
    color *= lerp(1.0f,vignette, Intensity);
    
    return float4(color, 1.0f);
}