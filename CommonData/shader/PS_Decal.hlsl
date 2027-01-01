// ピクセルシェーダー入力（DrawPrimitive2DToShaderの標準形式）
struct PS_INPUT
{
    float4 Position : SV_POSITION; // 座標
    float4 DiffuseColor : COLOR0; // ディフューズカラー
    float4 SpecularColor : COLOR1; // スペキュラカラー
    float2 TextureCoord0 : TEXCOORD0; // テクスチャ座標０
    float2 TextureCoord1 : TEXCOORD1; // テクスチャ座標１
};

// 定数バッファピクセルシェーダー基本パラメータ
struct DX_D3D11_PS_CONST_BUFFER_BASE
{
    float4 FactorColor; // アルファ値等

    float MulAlphaColor; // カラーにアルファ値を乗算するかどうか( 0.0f:乗算しない  1.0f:乗算する )
    float AlphaTestRef; // アルファテストで使用する比較値
    float2 Padding1;

    int AlphaTestCmpMode; // アルファテスト比較モード( DX_CMP_NEVER など )
    int3 Padding2;

    float4 IgnoreTextureColor; // テクスチャカラー無視処理用カラー
};

// 基本パラメータ
cbuffer cbD3D11_CONST_BUFFER_PS_BASE : register(b1)
{
    DX_D3D11_PS_CONST_BUFFER_BASE g_Base;
};

// プログラムとのやり取りのために使うレジスタ1
cbuffer cbMULTIPLYCOLOR_CBUFFER1 : register(b2)
{
    float2 dispsize;
}

// 定数バッファ（C++側から送信）
cbuffer DecalConstants : register(b3)
{
    float4x4 g_InvView; // カメラの View 逆行列
    float4x4 g_DecalInvWorld; // デカールボックスのワールド変換逆行列
    float4 g_CameraPos; // カメラのワールド座標 (xyz)
    float4 g_DecalColor; // デカールの色・アルファ倍率
};

// カメラパラメータ（register(b4)）
cbuffer CameraParam : register(b4)
{
    float g_TanHalfFov;
    float3 g_CamPadding;
};

SamplerState g_Tex1Sampler : register(s0); // ディフューズマップサンプラ
Texture2D g_Tex1Texture : register(t0); // ディフューズマップテクスチャ

SamplerState g_Tex2Sampler : register(s1); // ディフューズマップサンプラ
Texture2D g_Tex2Texture : register(t1); // ディフューズマップテクスチャ

float4 main(PS_INPUT PSInput) : SV_TARGET
{
    float2 T2 = PSInput.TextureCoord0;

    // 1. 深度テクスチャから深度値を取得
    float depthVal = g_Tex2Texture.Sample(g_Tex2Sampler, clamp(float2(T2.x, 1.0f - T2.y), 0.0001f, 0.9999f)).r;

    // 背景（天空など距離が極端に大きい、または0以下の場合）はスキップ
    if (depthVal <= 0.001f || depthVal > 100000.0f)
    {
        discard;
    }

    // 2. スクリーンUV (0〜1) を NDC空間 (-1〜1, Yは上が+1) に変換
    float2 ndc;
    ndc.x = T2.x * 2.0f - 1.0f;
    ndc.y = T2.y * 2.0f - 1.0f;

    // 3. アスペクト比とFOVからビュー空間のレイ方向(Z=1平面上の点)を計算
    float aspect = dispsize.x / dispsize.y;
    float3 viewRay = float3(ndc.x * aspect * g_TanHalfFov, ndc.y * g_TanHalfFov, 1.0f);

    // ビュー空間座標を復元（※直線距離の場合は normalize(viewRay) * depthVal に変更）
    float3 viewPos = viewRay * depthVal;

    // ビュー逆行列でワールド座標へ変換
    float3 worldPos = mul(g_InvView, float4(viewPos, 1.0f)).xyz;

    // 4. ワールド座標をデカールのローカル空間 (-0.5 〜 +0.5 の立方体) に変換
    float4 localPos = mul(g_DecalInvWorld, float4(worldPos, 1.0f));

    // 投影ボックス（-0.5 〜 +0.5）の範囲外なら描画しない
    clip(0.5f - abs(localPos.xyz));

    // 5. ローカル座標 (-0.5 〜 +0.5) を UV (0.0 〜 1.0) に変換
    // ※Z軸のプラス方向に向かって投影する設定（Xが横、Yが縦）
    float2 decalUV;
    decalUV.x = localPos.x + 0.5f;
    decalUV.y = 0.5f - localPos.y; // DirectXのUV(上が0)に合わせてY反転

    // 6. デカール画像の色を取得して出力
    float4 texColor = g_Tex1Texture.Sample(g_Tex1Sampler, decalUV);
    return texColor * g_DecalColor;
}
