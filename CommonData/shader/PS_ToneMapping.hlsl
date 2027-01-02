struct PS_INPUT
{
    float4 Position : SV_POSITION;
    float4 DiffuseColor : COLOR0;
    float4 SpecularColor : COLOR1;
    float2 TextureCoord0 : TEXCOORD0;
    float2 TextureCoord1 : TEXCOORD1;
};

struct PS_OUTPUT
{
    float4 color0 : SV_TARGET0;
};

cbuffer cbD3D11_CONST_BUFFER_PS_BASE : register(b1)
{
    float4 FactorColor;
    float MulAlphaColor;
    float AlphaTestRef;
    float2 Padding1;
    int AlphaTestCmpMode;
    int3 Padding2;
    float4 IgnoreTextureColor;
};

cbuffer cbMULTIPLYCOLOR_CBUFFER2 : register(b3)
{
    float4 g_ToneParam;
};

SamplerState g_ColorSampler : register(s0);
Texture2D g_ColorTexture : register(t0);

float3 ACESFilm(float3 x)
{
    float a = 2.51f;
    float b = 0.03f;
    float c = 2.43f;
    float d = 0.59f;
    float e = 0.14f;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0f, 1.0f);
}

PS_OUTPUT main(PS_INPUT PSInput)
{
    float2 UV = PSInput.TextureCoord0;
    UV.y = 1.0f - UV.y;

    PS_OUTPUT PSOutput;
    float4 texColor = g_ColorTexture.Sample(g_ColorSampler, UV);

    // 1. リニア変換
    float3 linearColor = pow(max(texColor.rgb, float3(0.0001f, 0.0001f, 0.0001f)), 2.2f);

    // 2. 露出適用
    linearColor *= g_ToneParam.x;

    // 3. ACESトーンマッピング
    float3 mapped = ACESFilm(linearColor * 1.2f);

    // 4. ガンマ戻し
    PSOutput.color0.rgb = pow(mapped, 1.0f / 2.2f);
    PSOutput.color0.a = texColor.a;

    return PSOutput;
}
