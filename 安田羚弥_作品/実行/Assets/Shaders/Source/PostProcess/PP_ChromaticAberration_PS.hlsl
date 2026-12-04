struct VSOutput
{
    float4 Position : SV_Position;
    float2 TexCoord : TEXCOORD;
};

cbuffer ColorGradingData : register(b0)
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
    
    float2 uv = input.TexCoord;
    
    // 画面中央からの距離をピクセル単位で求める
    float2 screenSize = float2(ScreenWidth, ScreenHeight);
    float2 center = (uv - 0.5f) * screenSize;
    
    // 画面中央からの距離を０～１に正規化
    float maxDistance = length(screenSize * 0.5f);
    float distance = length(center) / maxDistance;
    
    // 中央から外側へ向かう方向
    float2 direction = center / max(length(center), 0.001f);
    
    // ピクセル単位のオフセットをUVに変換
    float2 offset = direction * distance * Intensity / screenSize;
    
    // RGBをそれぞれ別の位置から取得
    float r = sceneTexture.Sample(g_LinearClamp, uv + offset * 2.0f).r;
    float g = sceneTexture.Sample(g_LinearClamp, uv + offset).g;
    float b = sceneTexture.Sample(g_LinearClamp, uv + offset * 2.0f).b;
    
    return float4(r, g, b, 1.0f);
}