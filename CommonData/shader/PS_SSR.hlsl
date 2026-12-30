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
    float4 color0 : SV_TARGET0;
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

// caminfo.x = レイステップ数 (70.0)
// caminfo.y = Scale3DRate (12.5)
// caminfo.z = tan(FoV / 2)
cbuffer cbMULTIPLYCOLOR_CBUFFER2 : register(b3)
{
    float4 caminfo;
};

cbuffer cbLIGHTCAMERA_MATRIX : register(b4)
{
    matrix g_LightViewMatrix;
    matrix g_LightProjectionMatrix;
};

// テクスチャ
SamplerState g_Register0MapSampler : register(s0); // カラー
Texture2D g_Register0MapTexture : register(t0);

SamplerState g_Register1MapSampler : register(s1); // 法線
Texture2D g_Register1MapTexture : register(t1);

SamplerState g_Register2MapSampler : register(s2); // 深度(R) & 反射率(G)
Texture2D g_Register2MapTexture : register(t2);

SamplerState dynamicCubeMapSampler : register(s3);
TextureCube dynamicCubeMapTexture : register(t3);

float4 GetTexColor0(float2 texCoord, float mipLevel = 0.0f)
{
    return g_Register0MapTexture.SampleLevel(g_Register0MapSampler, texCoord, mipLevel);
}
float4 GetTexColor1(float2 texCoord)
{
    return g_Register1MapTexture.SampleLevel(g_Register1MapSampler, texCoord, 0.0f);
}
float4 GetTexColor2(float2 texCoord)
{
    return g_Register2MapTexture.SampleLevel(g_Register2MapSampler, texCoord, 0.0f);
}

// 端に行くほど・距離が遠いほどぼかすサンプリング関数
float3 SampleBlurredHitColor(float2 hitUV, float blurAmount)
{
    float mipLevel = blurAmount * 4.0f;
    float2 radius = (1.0f / dispsize) * (1.0f + blurAmount * 10.0f);

    float3 col = GetTexColor0(hitUV, mipLevel).rgb * 0.4f;
    col += GetTexColor0(saturate(hitUV + float2(radius.x, radius.y)), mipLevel).rgb * 0.15f;
    col += GetTexColor0(saturate(hitUV + float2(-radius.x, radius.y)), mipLevel).rgb * 0.15f;
    col += GetTexColor0(saturate(hitUV + float2(radius.x, -radius.y)), mipLevel).rgb * 0.15f;
    col += GetTexColor0(saturate(hitUV + float2(-radius.x, -radius.y)), mipLevel).rgb * 0.15f;
    return col;
}

// スクリーンUV(0..1) -> カメラ空間ベクトル(z=1)
float3 DisptoProjNorm(float2 screenUV)
{
    float2 ndc;
    ndc.x = screenUV.x * 2.0f - 1.0f;
    ndc.y = 1.0f - screenUV.y * 2.0f;

    float3 position;
    position.x = ndc.x * caminfo.z * dispsize.x / dispsize.y;
    position.y = ndc.y * caminfo.z;
    position.z = 1.0f;
    return position;
}

// カメラ空間座標 -> スクリーンUV(0..1)
float2 ProjtoDisp(float3 position)
{
    float invZ = 1.0f / max(position.z, 0.0001f);
    float2 proj = position.xy * invZ;

    float2 screenUV;
    screenUV.x = proj.x / caminfo.z * dispsize.y / dispsize.x;
    screenUV.y = proj.y / caminfo.z;

    screenUV.x = (screenUV.x + 1.0f) * 0.5f;
    screenUV.y = (1.0f - screenUV.y) * 0.5f;
    return screenUV;
}

// 深度復元式
float GetViewZ(float2 screenUV)
{
    float depth = GetTexColor2(screenUV).r;
    return depth / (caminfo.y * 0.005f);
}

// スクリーンUV(0..1) -> ビュー空間3D座標
float3 DisptoProj(float2 screenUV)
{
    return DisptoProjNorm(screenUV) * GetViewZ(screenUV);
}

bool Hitcheck(float3 position, float thickness)
{
    if (position.z <= 0.0f)
    {
        return false;
    }

    float2 screenUV = ProjtoDisp(position);
    if (screenUV.x >= 0.0f && screenUV.x <= 1.0f &&
		screenUV.y >= 0.0f && screenUV.y <= 1.0f)
    {
        float depth = GetTexColor2(screenUV).r;
        if (depth <= 0.0f)
        {
            return false;
        }
        float z = depth / (caminfo.y * 0.005f);
        return (position.z > z && position.z < z + thickness);
    }
    return false;
}

float InterleavedGradientNoise(float2 pixelPos)
{
    float3 magic = float3(0.06711056f, 0.00583715f, 52.9829189f);
    return frac(magic.z * frac(dot(pixelPos, magic.xy)));
}

// 視線角度に応じたフレネル反射率（F0: 正面での最低反射率, 1.0: 浅い角度での最大反射率）
float CalcFresnel(float3 viewDir, float3 normal, float F0)
{
    float NdotV = saturate(abs(dot(normal, viewDir)));
    return lerp(F0, 1.0f, pow(1.0f - NdotV, 3.0f));
}

static const int BinarySearchIterations = 14;

float4 applySSR(float3 normal, float2 screenUV, float2 pixelPos, float screenEdgeBlur)
{
    float depth = GetTexColor2(screenUV).r;
    float z = depth / (caminfo.y * 0.005f);

    float4 color = float4(0.0f, 0.0f, 0.0f, 0.0f);
    bool IsCalc = (depth > 0.0f);

    float3 NormPos = DisptoProjNorm(screenUV);
    float3 viewDir = normalize(NormPos);
    float3 delta = reflect(viewDir, normal);

    float steps = max(caminfo.x, 1.0f);
    float baseStride = caminfo.y * 0.65f;
    float strideGrowth = 1.055f;

    float jitter = InterleavedGradientNoise(pixelPos);
    float bias = max(caminfo.y * 0.15f, z * 0.008f);
    float currentStride = baseStride;
    float3 position = NormPos * z + normal * bias + delta * (currentStride * jitter);

    int maxSteps = (int) steps;

	[fastopt]
    for (int i = 0; i < maxSteps; i++)
    {
        if (IsCalc)
        {
            position += delta * currentStride;
            float thickness = max(currentStride * 1.8f, caminfo.y * 1.2f);

            if (position.z <= 0.0f)
            {
                IsCalc = false;
            }
            else if (Hitcheck(position, thickness))
            {
                position -= delta * currentStride;
                float step = currentStride * 0.5f;

				[unroll]
                for (int j = 0; j < BinarySearchIterations; j++)
                {
                    position += delta * step;
                    if (Hitcheck(position, thickness))
                    {
                        position -= delta * step;
                    }
                    step *= 0.5f;
                }

                float2 hitUV = ProjtoDisp(position);
                if (hitUV.x >= 0.0f && hitUV.x <= 1.0f &&
					hitUV.y >= 0.0f && hitUV.y <= 1.0f)
                {
                    float fadeX = saturate(min(hitUV.x, 1.0f - hitUV.x) / 0.06f);
                    float fadeTop = saturate(hitUV.y / 0.02f);
                    float fadeBottom = saturate((1.0f - hitUV.y) / 0.06f);
                    float stepRatio = (float) i / steps;
                    float distFade = saturate((1.0f - stepRatio) / 0.1f);

                    float hitEdgeDist = min(min(hitUV.x, 1.0f - hitUV.x), min(hitUV.y, 1.0f - hitUV.y));
                    float hitEdgeBlur = saturate(1.0f - hitEdgeDist / 0.25f);
                    float blurAmount = saturate(max(screenEdgeBlur, max(hitEdgeBlur, stepRatio * 0.7f)));

                    float3 hitColor = SampleBlurredHitColor(hitUV, blurAmount);
                    color = float4(hitColor, fadeX * fadeTop * fadeBottom * distFade);
                }
                IsCalc = false;
            }

            currentStride *= strideGrowth;
        }
    }

    return color;
}

PS_OUTPUT main(PS_INPUT PSInput)
{
    PS_OUTPUT PSOutput;

    float2 UV = PSInput.TextureCoord0;
    UV.y = 1.0f - UV.y;

    float2 centered = (UV - float2(0.5f, 0.5f)) * float2(2.0f, 1.6f);
    float uvFactor = saturate(length(centered));
    float edgeBlur = uvFactor * uvFactor;
    float edge = max(0.0f, 1.0f - edgeBlur * edgeBlur);

    float rawPer = saturate(GetTexColor2(UV).g);

    PSOutput.color0 = float4(0.0f, 0.0f, 0.0f, 0.0f);

    if (rawPer > 0.0f)
    {
        float3 pos = DisptoProj(UV);
        float3 viewDir = normalize(DisptoProjNorm(UV));

        float2 texelSize = 1.0f / dispsize;
        float3 posR = DisptoProj(UV + float2(texelSize.x, 0.0f));
        float3 posL = DisptoProj(UV - float2(texelSize.x, 0.0f));
        float3 posU = DisptoProj(UV + float2(0.0f, texelSize.y));
        float3 posD = DisptoProj(UV - float2(0.0f, texelSize.y));

        float3 dPdx = (abs(posR.z - pos.z) < abs(pos.z - posL.z)) ? (posR - pos) : (pos - posL);
        float3 dPdy = (abs(posU.z - pos.z) < abs(pos.z - posD.z)) ? (posU - pos) : (pos - posD);

        float3 normal = normalize(cross(dPdy, dPdx));
        
        float3 texnormal = GetTexColor1(UV).xyz;
        texnormal.x = texnormal.x * 2.0f - 1.0f;
        texnormal.y = texnormal.y * 2.0f - 1.0f;
        texnormal.z = texnormal.z * 2.0f - 1.0f;
        
        if (texnormal.r > -1.f || texnormal.g > -1.f || texnormal.b > -1.f)
        {
            normal = texnormal;
        }

        
        if (dot(normal, pos) > 0.0f)
        {
            normal = -normal;
        }

		// 正面で35%以上、浅い角度で100%になるフレネル反射率
        float fresnel = CalcFresnel(viewDir, normal, 0.75f);
        if (rawPer > 0.75f)
        {
            fresnel = lerp(fresnel, 1.f, rawPer / 0.75f);
        }
        float Per = rawPer * edge * fresnel;

		// 1. フォールバック用キューブマップ反射（端ほどボケる）
        float4 lWorldPosition;
        lWorldPosition.xyz = DisptoProjNorm(UV);
        lWorldPosition.w = 0.0f;
        float4 LPPosition1 = mul(g_LightViewMatrix, lWorldPosition);

        lWorldPosition.xyz = normal;
        lWorldPosition.w = 0.0f;
        float4 LPPosition2 = mul(g_LightViewMatrix, lWorldPosition);

        float3 LPPosition3 = reflect(LPPosition1.xyz, LPPosition2.xyz);
        float4 RefColor = dynamicCubeMapTexture.SampleLevel(dynamicCubeMapSampler, LPPosition3, edgeBlur * 4.0f);

		// 2. SSR反射（端ほどボケる）
        float4 ssrColor = applySSR(normal, UV, PSInput.Position.xy, edgeBlur);

        float3 finalColor = lerp(RefColor.rgb, ssrColor.rgb, ssrColor.a);
        PSOutput.color0 = float4(finalColor, Per);
    }

    return PSOutput;
}
