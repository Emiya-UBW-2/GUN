set NowDir=%CD%
cd %~dp0

ShaderCompiler.exe /Tps_5_0 PS_lens.hlsl
ShaderCompiler.exe /Tps_5_0 PS_SSR.hlsl
ShaderCompiler.exe /Tps_5_0 PS_CubeMap.hlsl
ShaderCompiler.exe /Tps_5_0 PS_SSAO.hlsl
ShaderCompiler.exe /Tps_5_0 PS_DoF.hlsl
ShaderCompiler.exe /Tps_5_0 PS_BlackOut.hlsl
ShaderCompiler.exe /Tps_5_0 PS_FXAA.hlsl
ShaderCompiler.exe /Tps_5_0 PS_GodRay.hlsl
ShaderCompiler.exe /Tps_5_0 PS_Depth.hlsl
ShaderCompiler.exe /Tps_5_0 PS_Decal.hlsl
ShaderCompiler.exe /Tps_5_0 PS_ToneMapping.hlsl

pause

cd %NowDir%