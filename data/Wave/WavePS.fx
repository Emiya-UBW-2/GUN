// ピクセルシェーダーの入力
struct PS_INPUT
{
    float4 Position : SV_POSITION;
    float4 DiffuseColor : COLOR0;
    float4 SpecularColor : COLOR1;
    float2 TextureCoord0 : TEXCOORD0;
    float2 TextureCoord1 : TEXCOORD1;
};

// ピクセルシェーダーの出力
struct PS_OUTPUT
{
    float4 color0 : SV_TARGET0; // 色
};

// 定数バッファピクセルシェーダー基本パラメータ
struct DX_D3D11_PS_CONST_BUFFER_BASE
{
    float4 FactorColor;
    float MulAlphaColor;
    float AlphaTestRef;
    float2 Padding1;
    int AlphaTestCmpMode;
    int3 Padding2;
    float4 IgnoreTextureColor;
};

cbuffer cbD3D11_CONST_BUFFER_PS_BASE : register(b1)
{
    DX_D3D11_PS_CONST_BUFFER_BASE g_Base;
};

cbuffer cbMULTIPLYCOLOR_CBUFFER1 : register(b2)
{
    float2 dispsize;
};

//2フレーム前の描画結果
SamplerState g_Prev2Sampler : register(s0);
Texture2D g_Prev2Texture : register(t0);
//1フレーム前の描画結果
SamplerState g_Prev1Sampler : register(s1);
Texture2D g_Prev1Texture : register(t1);

float CalcWave(float2 TexCoords0)
{
    float s2 = 0.2;
    float damping = 0.998; // 減衰率の定数（1.0に近いほど減衰が弱く、波が長く残る）

    float Prev1Center = 2 * g_Prev1Texture.Sample(g_Prev1Sampler, TexCoords0).r;

    float p =
        Prev1Center - g_Prev2Texture.Sample(g_Prev2Sampler, TexCoords0).r +
        s2 * (
            g_Prev1Texture.Sample(g_Prev1Sampler, TexCoords0, int2(-1, 0)).r
            - Prev1Center
            + g_Prev1Texture.Sample(g_Prev1Sampler, TexCoords0, int2(1, 0)).r
            + g_Prev1Texture.Sample(g_Prev1Sampler, TexCoords0, int2(0, -1)).r
            - Prev1Center
            + g_Prev1Texture.Sample(g_Prev1Sampler, TexCoords0, int2(0, 1)).r
        );

    return p * damping;
}

// main関数
PS_OUTPUT main(PS_INPUT PSInput)
{
    float2 UV = PSInput.TextureCoord0;
    UV.y = 1.0f - UV.y;

    PS_OUTPUT PSOutput;
    PSOutput.color0.r = CalcWave(UV);
    PSOutput.color0.b = 0.f;
    PSOutput.color0.a = 0.f;
    PSOutput.color0.a = 1.f;
	// 出力パラメータを返す
    return PSOutput;
}

