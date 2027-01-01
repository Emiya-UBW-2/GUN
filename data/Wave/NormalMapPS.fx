// ピクセルシェーダーの入力
struct PS_INPUT
{
    float4 Position : SV_POSITION;
    float4 DiffuseColor : COLOR0;
    float4 SpecularColor : COLOR1;
    float2 TextureCoord0 : TEXCOORD0;
    float2 TextureCoord1 : TEXCOORD1;
};

// ピクセルシェーダーの出力（MRT: 0=法線マップ, 1=コースティクス）
struct PS_OUTPUT
{
    float4 NormalMap : SV_TARGET0; // 法線マップ
    float4 Caustics : SV_TARGET1; // コースティクス（集光模様）
};

cbuffer cbMULTIPLYCOLOR_CBUFFER1 : register(b2)
{
    float2 dispsize;
};

SamplerState g_Sampler : register(s0);
Texture2D g_Texture : register(t0);

PS_OUTPUT main(PS_INPUT PSInput)
{
    float2 UV = PSInput.TextureCoord0;
    UV.y = 1.0f - UV.y;

    // 周囲テクセルの波の高さを取得
    float H0 = g_Texture.Sample(g_Sampler, UV).r;
    float H1 = g_Texture.Sample(g_Sampler, UV, int2(1, 0)).r; // 右
    float H2 = g_Texture.Sample(g_Sampler, UV, int2(0, 1)).r; // 下
    float H3 = g_Texture.Sample(g_Sampler, UV, int2(-1, 0)).r; // 左
    float H4 = g_Texture.Sample(g_Sampler, UV, int2(0, -1)).r; // 上

    // 1. 法線マップの計算（既存処理）
    float tu = 0.5f * (H3 - H1) + 0.5f;
    float tv = 0.5f * (H4 - H2) + 0.5f;

    // 2. コースティクスの計算（波の凸レンズ効果＝高さの2階微分／ラプラシアンによる光の収束）
    // 波の山(H0が周囲より高い)ほど光が集まり明るく光る
    float convergence = (H0 * 4.0f - (H1 + H2 + H3 + H4));
    
    // 集光コントラスト調整（強度とシャープさはお好みで調整）
    float causticIntensity = saturate(convergence * 14.0f);
    causticIntensity = pow(causticIntensity, 1.5f);

    // わずかに青白い水中の光の色味を付与（加算合成・乗算合成どちらでも使いやすいグレースケール寄り）
    float3 causticColor = float3(0.85f, 0.95f, 1.0f) * causticIntensity;

    PS_OUTPUT PSOutput;
    PSOutput.NormalMap = float4(tu, tv, 1.0f, H0);
    PSOutput.Caustics = float4(causticColor, causticIntensity);
    return PSOutput;
}
