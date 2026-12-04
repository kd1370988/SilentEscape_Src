static const int COLOR_SPACE_BT709 = 0;
static const int COLOR_SPACE_BT2100_PQ = 1;

static const int TONEMAP_NONE = 0;
static const int TONEMAP_REINHARD = 1;
static const int TONEMAP_GT = 2;
static const int TONEMAP_ACES = 3;

struct VSOutput
{
    float4 Position : SV_Position;
    float2 TexCoord : TEXCOORD;
};

cbuffer CbTonemap : register(b0)
{
    int     TonemapType;
    int     ColorSpace;
    float   BaseLuminance;
    float   MaxLuminance;
};

cbuffer TextureIndexCB : register(b1)
{
    uint InputTexIdx;
}

SamplerState ColorSmp : register(s0);

float4 ColorSpaceConvert(float4 color)
{
    float4 result = 0;

    if(ColorSpace == COLOR_SPACE_BT2100_PQ)
    {
        static const float3x3 conversion =
        {
            0.627404f, 0.329283f, 0.043313f,
            0.069097f, 0.919540f, 0.011362f,
            0.016391f, 0.088013f, 0.895595f
        };
        result.rgb = mul(conversion, color.rgb);
    }
    else
    {
        result = color;
    }

    return result;
}

float3 ReinhardTonemap(float3 color)
{
    float Lz = MaxLuminance / BaseLuminance;
    float k = BaseLuminance * Lz / (BaseLuminance - Lz);
    return color.rgb * k / (color.rgb + float3(k, k, k));
}

float3 GtTonemap(float3 color)
{
    float k = MaxLuminance / BaseLuminance;
    
    // 制御パラメータ
    float P = k;
    float a = 1.0f;
    float m = 0.22f;
    float l = 0.4f;
    float c = 1.33f;
    float b = 0.0f;
    
    float3 x = color.rgb;
    float l0 = ((P - m) * l) / a;
    float L0 = m - (m / a);
    float L1 = m + ((1.0f - m) / a);
    
    float S0 = m + l0;
    float S1 = m + a * l0;
    float C2 = (a * P) / (P - S1);
    float CP = -C2 / P;
    
    float3 w0 = 1.0 - smoothstep(0.0f, m, x);
    float3 w2 = step(m + l0, x);
    float3 w1 = 1.0f - w0 - w2;
    
    float3 T = m * pow(x / m, c) + b;
    float3 S = P - (P - S1) * exp(CP * (x - S0));
    float3 L = m + a * (x - m);
    
    return T * w0 + L * w1 + S * w2;
}

float3 ACESTonemap(float3 color)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return saturate((color * (a * color + b)) / (color * (c * color + d) + e));
}

float3 OETF_BT709(float3 color)
{
    float3 result;
    result.r = (color.r <= 0.018f) ? 4.500 * color.r : (1.0f + 0.099) * pow(abs(color.r), 0.45f) - 0.099f;
    result.g = (color.g <= 0.018f) ? 4.500 * color.g : (1.0f + 0.099) * pow(abs(color.g), 0.45f) - 0.099f;
    result.b = (color.b <= 0.018f) ? 4.500 * color.b : (1.0f + 0.099) * pow(abs(color.b), 0.45f) - 0.099f;
    return saturate(result);
}

float3 OETF_BT2100_PQ(float3 color)
{
    float m1 = 2610.0 / 4096.0 / 4;
    float m2 = 2523.0 / 4096.0 * 128;
    float c1 = 3424.0 / 4096.0;
    float c2 = 2413.0 / 4096.0 * 32;
    float c3 = 2392.0 / 4096.0 * 32;
    float3 cp = pow(abs(color.rgb), m1);
    return pow((c1 + c2 * cp) / (1 + c3 * cp), m2);
}

float4 Tonemapping(float4 color)
{
    float4 result = 0;
    
    if (TonemapType == TONEMAP_NONE)
    {
        result.rgb = color.rgb;
    }
    else if (TonemapType == TONEMAP_REINHARD)
    {
        result.rgb = ReinhardTonemap(color.rgb);
    }
    else if (TonemapType == TONEMAP_GT)
    {
        result.rgb = GtTonemap(color.rgb);
    }
    else if (TonemapType == TONEMAP_ACES)
    {
        result.rgb = ACESTonemap(color.rgb);
    }
    
    return result;
}

float4 ApplyOETF(float4 color)
{
    float4 result = 0;
    
    if (ColorSpace == COLOR_SPACE_BT709)
    {
         result.rgb = OETF_BT709(color.rgb);
    }
    else if (ColorSpace == COLOR_SPACE_BT2100_PQ)
    {
        result.rgb = OETF_BT2100_PQ(color.rgb);
    }
    return result;
}

float4 main(const VSOutput input) : SV_Target0
{
    // テクスチャカラーを取得
    Texture2D ColorMap = ResourceDescriptorHeap[InputTexIdx];
    float4 result = ColorMap.Sample(ColorSmp, input.TexCoord);
    
    // 色空間を変換
    result = ColorSpaceConvert(result);
    
    // トーンマッピング
    result = Tonemapping(result);
    
    // OETF適用
    result = ApplyOETF(result);
    
    return result;
}