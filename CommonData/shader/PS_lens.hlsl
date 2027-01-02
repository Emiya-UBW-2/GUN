// ピクセルシェーダーの入力
struct PS_INPUT
{
    float4 Position : SV_POSITION; // 座標
    float4 DiffuseColor : COLOR0; // ディフューズカラー
    float4 SpecularColor : COLOR1; // スペキュラカラー
    float2 TextureCoord0 : TEXCOORD0; // テクスチャ座標０
    float2 TextureCoord1 : TEXCOORD1; // テクスチャ座標１
};

// ピクセルシェーダーの出力
struct PS_OUTPUT
{
	float4 color0           : SV_TARGET0;	// 色
};


// 定数バッファピクセルシェーダー基本パラメータ
struct DX_D3D11_PS_CONST_BUFFER_BASE
{
	float4		FactorColor;			// アルファ値等

	float		MulAlphaColor;			// カラーにアルファ値を乗算するかどうか( 0.0f:乗算しない  1.0f:乗算する )
	float		AlphaTestRef;			// アルファテストで使用する比較値
	float2		Padding1;

	int			AlphaTestCmpMode;		// アルファテスト比較モード( DX_CMP_NEVER など )
	int3		Padding2;

	float4		IgnoreTextureColor;	// テクスチャカラー無視処理用カラー
};

// 基本パラメータ
cbuffer cbD3D11_CONST_BUFFER_PS_BASE				: register(b1)
{
	DX_D3D11_PS_CONST_BUFFER_BASE		g_Base;
};

// レジスタ2: 画面サイズ
cbuffer cbMULTIPLYCOLOR_CBUFFER1 : register(b2)
{
	float2	dispsize;
}

// レジスタ3: レンズ基本パラメータ (x:中心X, y:中心Y, z:半径, w:倍率)
cbuffer cbMULTIPLYCOLOR_CBUFFER2 : register(b3)
{
	float4	lenspos;
}

// レジスタ4: x:ズレX(px), y:ズレY(px), z:有効半径スケール, w:シャープネス強度
cbuffer cbMULTIPLYCOLOR_CBUFFER3 : register(b4)
{
    float4 shadowparam;
};


SamplerState g_DiffuseMapSampler            : register(s0);		// ディフューズマップサンプラ
Texture2D    g_DiffuseMapTexture            : register(t0);		// ディフューズマップテクスチャ

//ブラックホールによる屈折の計算を行う関数(ブラックホールの位置、計算対象のピクセル位置)
float2 ZoomCalc(in float2 pixel_pos) {
	float2 pos;
	pos.x = lenspos.x;
	pos.y = lenspos.y;

	float2 out_pos;
	float2 pos_pix_vec = pixel_pos - pos;
	float distance = sqrt(pow(pos_pix_vec.x, 2) + pow(pos_pix_vec.y, 2));//0~0.5
	if (distance >= lenspos.z) {
		out_pos.x = 0;
		out_pos.y = 0;
	}
	else if (distance >= lenspos.z-30.0) 
	{
		float at = (1.f - (distance - (lenspos.z - 30.0))*0.5f / 30.0);
		pos_pix_vec /= lenspos.w*at;
		float2 cpos = pos_pix_vec + pos;
		out_pos.x = (cpos - pixel_pos).x;
		out_pos.y = (cpos - pixel_pos).y;
	}
	else {
		pos_pix_vec /= lenspos.w;
		float2 cpos = pos_pix_vec + pos;
		out_pos.x = (cpos - pixel_pos).x;
		out_pos.y = (cpos - pixel_pos).y;
	}
	return out_pos;
}

// アンシャープマスク（シャープネス強調）付きサンプリング関数
float4 SampleSharpened(float2 uv, float2 texelSize, float sharpness)
{
    float4 center = g_DiffuseMapTexture.Sample(g_DiffuseMapSampler, uv);
    
    // 上下左右の隣接ピクセルを取得
    float3 n = g_DiffuseMapTexture.Sample(g_DiffuseMapSampler, uv + float2(0.0, -texelSize.y)).rgb;
    float3 s = g_DiffuseMapTexture.Sample(g_DiffuseMapSampler, uv + float2(0.0, texelSize.y)).rgb;
    float3 e = g_DiffuseMapTexture.Sample(g_DiffuseMapSampler, uv + float2(texelSize.x, 0.0)).rgb;
    float3 w = g_DiffuseMapTexture.Sample(g_DiffuseMapSampler, uv + float2(-texelSize.x, 0.0)).rgb;

    // 周囲の平均との差分（エッジ成分）を元の色に加算
    float3 blur = (n + s + e + w) * 0.25;
    float3 sharpColor = center.rgb + (center.rgb - blur) * sharpness;

    return float4(max(sharpColor, 0.0), center.a);
}

// main関数
// 既存の ZoomCalc に加えて、ケラレ減光率と色収差付きサンプリングを行う
PS_OUTPUT main(PS_INPUT PSInput)
{
    float2 UV = PSInput.TextureCoord0;
    UV.y = 1.f - UV.y;

    float2 pixel_pos = UV * dispsize;
    float2 pos = lenspos.xy;
    float radius = lenspos.z;

    float dist = distance(pixel_pos, pos);
    // レンズ領域外はそのまま出力
    if (dist >= radius)
    {
        PS_OUTPUT PSOutput;
        PSOutput.color0 = g_DiffuseMapTexture.Sample(g_DiffuseMapSampler, UV);
        return PSOutput;
    }

    // 1. レンズ屈折サンプリング ＋ シャープネス強調
    float2 calc_pos = pixel_pos + ZoomCalc(pixel_pos);
    float4 col = SampleSharpened(calc_pos / dispsize, 1.0 / dispsize, shadowparam.w);

    // 2. ケラレ（シャドウリング）計算（ズレたアイボックス中心基準）
    // ※UV.y = 1.f - UV.y でY反転しているため、Yズレの符号は実際の挙動を見て +/- を合わせてください
    float2 shadowCenter = pos + float2(shadowparam.x, -shadowparam.y);
    float shadowDist = distance(pixel_pos, shadowCenter);
    float effectiveRadius = radius * max(shadowparam.z, 0.1);
    float normShadowDist = shadowDist / effectiveRadius;

    // 0.80 ~ 1.00 で滑らかに黒へ落とす（三日月状の柔らかい影）
    float vignette = 1.0 - smoothstep(0.80, 1.0, normShadowDist);

    // 3. レンズ自体の外周枠（フチ96%〜100%を薄く縁取ってガラスの輪郭を出す）
    float rimFrame = 1.0 - smoothstep(0.95, 1.0, dist / radius);

    PS_OUTPUT PSOutput;
    PSOutput.color0 = float4(col.rgb * vignette * rimFrame, col.a);
    return PSOutput;
}