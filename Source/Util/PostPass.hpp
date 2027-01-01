#pragma once

#pragma warning(disable:4464)
#pragma warning(disable:4505)
#pragma warning(disable:4514)
#pragma warning(disable:4668)
#pragma warning(disable:4710)
#pragma warning(disable:4711)
#pragma warning(disable:5039)
#pragma warning(disable:5045)
#define NOMINMAX
#pragma warning( push, 3 )
#include "DxLib.h"
#include <array>
#include <functional>
#include <memory>
#pragma warning( pop )

#include "Enum.hpp"

#include "Util.hpp"
#include "Algorithm.hpp"
#include "Camera.hpp"
#include "ImageDraw.hpp"

static const int kShadowLevel = 3;
static const int kReflectionLevel = 3;
static const bool kSilhouette = false;
static const bool kGodRay = true;
static const bool kFXAA = true;
static const bool kSSAO = true;
static const bool kDoF = true;
static const bool kBloom = true;
static const bool kDistortion = true;
static const bool kScreenEffect = true;

/*

static const int kShadowLevel = 0;
static const int kReflectionLevel = 0;
static const bool kSilhouette = false;
static const bool kGodRay = false;
static const bool kFXAA = false;
static const bool kSSAO = false;
static const bool kDoF = false;
static const bool kBloom = false;
static const bool kDistortion = false;
static const bool kScreenEffect = false;

static const int kShadowLevel = 3;
static const int kReflectionLevel = 3;
static const bool kSilhouette = false;
static const bool kGodRay = true;
static const bool kFXAA = true;
static const bool kSSAO = true;
static const bool kDoF = true;
static const bool kBloom = true;
static const bool kDistortion = true;
static const bool kScreenEffect = true;

*/

namespace Util {
	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	// シェーダーを使用する際の補助クラス
	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	class Shader2DController {
	public:
		// 2Dにシェーダーを適用する際に使用する画面サイズの頂点情報
		class ScreenVertex {
			DxLib::VERTEX2DSHADER Screen_vertex[6] = {};
		public:
			// 頂点データの取得
			const auto* GetScreenVertex(void) const noexcept { return Screen_vertex; }
			// 頂点データの準備
			void			SetScreenVertex(int dispx, int dispy) noexcept {
				int xp1 = 0;
				int yp1 = dispy;
				int xp2 = dispx;
				int yp2 = 0;
				Screen_vertex[0].pos = DxLib::VGet(static_cast<float>(xp1), static_cast<float>(yp1), 0.0f);
				Screen_vertex[1].pos = DxLib::VGet(static_cast<float>(xp2), static_cast<float>(yp1), 0.0f);
				Screen_vertex[2].pos = DxLib::VGet(static_cast<float>(xp1), static_cast<float>(yp2), 0.0f);
				Screen_vertex[3].pos = DxLib::VGet(static_cast<float>(xp2), static_cast<float>(yp2), 0.0f);
				Screen_vertex[0].dif = DxLib::GetColorU8(255, 255, 255, 255);
				Screen_vertex[1].dif = DxLib::GetColorU8(255, 255, 255, 255);
				Screen_vertex[2].dif = DxLib::GetColorU8(255, 255, 255, 255);
				Screen_vertex[3].dif = DxLib::GetColorU8(255, 255, 255, 255);
				Screen_vertex[0].u = 0.0f; Screen_vertex[0].v = 0.0f;
				Screen_vertex[1].u = 1.0f; Screen_vertex[1].v = 0.0f;
				Screen_vertex[2].u = 0.0f; Screen_vertex[3].v = 1.0f;
				Screen_vertex[3].u = 1.0f; Screen_vertex[2].v = 1.0f;

				Screen_vertex[0].rhw = 1.0f;
				Screen_vertex[1].rhw = 1.0f;
				Screen_vertex[2].rhw = 1.0f;
				Screen_vertex[3].rhw = 1.0f;

				Screen_vertex[0].spc = DxLib::GetColorU8(0, 0, 0, 0);
				Screen_vertex[1].spc = DxLib::GetColorU8(0, 0, 0, 0);
				Screen_vertex[2].spc = DxLib::GetColorU8(0, 0, 0, 0);
				Screen_vertex[3].spc = DxLib::GetColorU8(0, 0, 0, 0);

				Screen_vertex[0].u = 0.0f; Screen_vertex[0].v = 0.0f;
				Screen_vertex[1].u = 1.0f; Screen_vertex[1].v = 0.0f;
				Screen_vertex[2].u = 0.0f; Screen_vertex[3].v = 1.0f;
				Screen_vertex[3].u = 1.0f; Screen_vertex[2].v = 1.0f;

				Screen_vertex[0].su = 0.0f; Screen_vertex[0].sv = 0.0f;
				Screen_vertex[1].su = 1.0f; Screen_vertex[1].sv = 0.0f;
				Screen_vertex[2].su = 0.0f; Screen_vertex[3].sv = 1.0f;
				Screen_vertex[3].su = 1.0f; Screen_vertex[2].sv = 1.0f;

				Screen_vertex[4] = Screen_vertex[2];
				Screen_vertex[5] = Screen_vertex[1];
			}
		};
		// 影用の深度記録画像を作成した際のカメラのビュー行列と射影行列
		struct LIGHTCAMERA_MATRIX {
			DxLib::MATRIX ViewMatrix;
			DxLib::MATRIX ProjectionMatrix;
		};
		//
		struct DecalCB {
			MATRIX InvViewProj;
			MATRIX DecalInvWorld;
			FLOAT4 CameraPos;
			FLOAT4 DecalColor;
		};
	private:
		// シェーダーハンドル
		int					m_Shaderhandle{ InvalidID };
		// シェーダーに渡す追加パラメーターを配するハンドル
		std::array<int, 3>	m_LightCameraMatrixHandle{};	// 影用の深度記録画像を作成した際のカメラのビュー行列と射影行列を設定するための定数バッファ
		int					m_ShaderSendDispSizeHandle{ InvalidID };
		int					m_ShaderSendDecalCBHandle{ InvalidID };
		std::array<int, 3>	m_Shadercbhandle{};
		ScreenVertex		m_ScreenVertex;					// 頂点データ
	public:
		Shader2DController(void) noexcept {
			// シェーダーハンドル
			this->m_Shaderhandle = InvalidID;
			// シェーダーに渡す追加パラメーターを配するハンドル
			this->m_ShaderSendDispSizeHandle = InvalidID;
			this->m_ShaderSendDecalCBHandle = InvalidID;
			for (auto& h : this->m_Shadercbhandle) {
				h = InvalidID;
			}
		}
		~Shader2DController(void) noexcept {
			Dispose();
		}
	public:
		// 初期化
		void			Init(const char* Shader) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			// ピクセルシェーダ―周り
			this->m_ShaderSendDispSizeHandle = DxLib::CreateShaderConstantBuffer(sizeof(float) * 4);
			this->m_ShaderSendDecalCBHandle = DxLib::CreateShaderConstantBuffer(sizeof(DecalCB));
			for (auto& h : this->m_Shadercbhandle) {
				h = DxLib::CreateShaderConstantBuffer(sizeof(float) * 4);
			}
			this->m_Shaderhandle = DxLib::LoadPixelShader(Shader);
			// 影用の深度記録画像を作成した際のカメラのビュー行列と射影行列を設定するための定数バッファの作成
			for (auto& h : this->m_LightCameraMatrixHandle) {
				h = DxLib::CreateShaderConstantBuffer(sizeof(LIGHTCAMERA_MATRIX));
			}
		}
		// 後始末
		void			Dispose(void) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			// ピクセルシェーダ―周り
			DxLib::DeleteShaderConstantBuffer(this->m_ShaderSendDispSizeHandle);
			DxLib::DeleteShaderConstantBuffer(this->m_ShaderSendDecalCBHandle);
			for (auto& h : this->m_Shadercbhandle) {
				DxLib::DeleteShaderConstantBuffer(h);
			}
			DxLib::DeleteShader(this->m_Shaderhandle);
		}
	public:
		// ピクセルシェーダ―のSlot番目のレジスタに情報をセット(Slot>=4)
		void			SetCameraMatrix(int Slot, const Util::Matrix4x4& View, const Util::Matrix4x4& Projection) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			auto& BufferHandle = this->m_LightCameraMatrixHandle[static_cast<size_t>(Slot - 4)];
			if (BufferHandle == InvalidID) { return; }
			// 設定したカメラのビュー行列と射影行列を取得しておく
			LIGHTCAMERA_MATRIX* LightCameraMatrixConst = (LIGHTCAMERA_MATRIX*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);
			LightCameraMatrixConst->ViewMatrix = View.get();
			LightCameraMatrixConst->ProjectionMatrix = Projection.get();

			DxLib::UpdateShaderConstantBuffer(BufferHandle);
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_PIXEL, Slot);		// 影用深度記録画像を描画したときのカメラのビュー行列と射影行列を定数に設定する
		}
		// ピクセルシェーダ―の2番目のレジスタに画面サイズの情報をセット
		void			SetDispSize(int dispx, int dispy) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			if (this->m_ShaderSendDispSizeHandle == -1) { return; }
			auto& BufferHandle = this->m_ShaderSendDispSizeHandle;
			if (BufferHandle == InvalidID) { return; }
			DxLib::FLOAT2* dispsize = (DxLib::FLOAT2*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);	// ピクセルシェーダー用の定数バッファのアドレスを取得
			dispsize->u = static_cast<float>(dispx);
			dispsize->v = static_cast<float>(dispy);
			DxLib::UpdateShaderConstantBuffer(BufferHandle);									// ピクセルシェーダー用の定数バッファを更新して書き込んだ内容を反映する
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_PIXEL, 2);				// ピクセルシェーダー用の定数バッファを定数バッファレジスタ2にセット
			this->m_ScreenVertex.SetScreenVertex(dispx, dispy);
		}
		void			SetPixelDecalCB(Util::Matrix4x4 invViewProj, Util::Matrix4x4 decalInvWorld, Util::VECTOR3D camPos, COLOR_F color) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			auto& BufferHandle = this->m_ShaderSendDecalCBHandle;
			if (BufferHandle == InvalidID) { return; }
			DecalCB* cb = (DecalCB*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);	// ピクセルシェーダー用の定数バッファのアドレスを取得
			cb->InvViewProj = invViewProj.get();
			cb->DecalInvWorld = decalInvWorld.get();
			cb->CameraPos = F4Get(camPos.x, camPos.y, camPos.z, 1.0f);
			cb->DecalColor = F4Get(color.r, color.g, color.b, color.a);
			DxLib::UpdateShaderConstantBuffer(BufferHandle);									// ピクセルシェーダー用の定数バッファを更新して書き込んだ内容を反映する
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_PIXEL, 3);				// ピクセルシェーダー用の定数バッファを定数バッファレジスタ2にセット
		}
		// ピクセルシェーダ―のSlot番目のレジスタに情報をセット(Slot>=3)
		void			SetParam(int Slot, float param1, float param2, float param3, float param4) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			auto& BufferHandle = this->m_Shadercbhandle[static_cast<size_t>(Slot - 3)];
			if (BufferHandle == InvalidID) { return; }
			DxLib::FLOAT4* f4 = (DxLib::FLOAT4*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);				// ピクセルシェーダー用の定数バッファのアドレスを取得
			f4->x = param1;
			f4->y = param2;
			f4->z = param3;
			f4->w = param4;
			DxLib::UpdateShaderConstantBuffer(BufferHandle);											// ピクセルシェーダー用の定数バッファを更新して書き込んだ内容を反映する
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_PIXEL, Slot);					// ピクセルシェーダー用の定数バッファを定数バッファレジスタ3にセット
		}
		// 3D空間に適用する場合の関数(引数に3D描画のラムダ式を代入)
		void			Draw(void) const noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			DxLib::SetUsePixelShader(this->m_Shaderhandle);											// 使用するピクセルシェーダーをセット
			DxLib::MV1SetUseOrigShader(TRUE);
			DxLib::DrawPolygon2DToShader(this->m_ScreenVertex.GetScreenVertex(), 2);
			DxLib::MV1SetUseOrigShader(FALSE);
			DxLib::SetUsePixelShader(InvalidID);
		}
	};
	class ShaderController {
	public:
		// 影用の深度記録画像を作成した際のカメラのビュー行列と射影行列
		struct LIGHTCAMERA_MATRIX {
			DxLib::MATRIX ViewMatrix;
			DxLib::MATRIX ProjectionMatrix;
		};
		// DXLIBから引っ張ってきたシェーダー用の定義
		typedef float DX_D3D11_SHADER_FLOAT4[4];
		//
		struct DX_D3D11_GS_CONST_BUFFER_BASE {
			DX_D3D11_SHADER_FLOAT4		ProjectionMatrix[4]{};											// ビュー　→　プロジェクション行列
			DX_D3D11_SHADER_FLOAT4		ViewMatrix[3]{};												// ワールド　→　ビュー行列
		};
	private:
		// シェーダーハンドル
		int					m_VertexShaderhandle{ InvalidID };
		int					m_GeometryShaderhandle{ InvalidID };
		int					m_PixelShaderhandle{ InvalidID };
		// シェーダーに渡す追加パラメーターを配するハンドル
		std::array<int, 3>	m_LightCameraMatrixHandle{};	// 影用の深度記録画像を作成した際のカメラのビュー行列と射影行列を設定するための定数バッファ
		std::array<int, 4>	m_VertexShadercbhandle{};
		int					m_GeometryShaderMatcbhandle{ InvalidID };
		int					m_GeometryShaderParamHandle{ InvalidID };
		int					m_PixelShaderSendDispSizeHandle{ InvalidID };
		std::array<int, 3>	m_PixelShadercbhandle{};
	public:
		ShaderController(void) noexcept {
			// シェーダーハンドル
			this->m_VertexShaderhandle = InvalidID;
			this->m_GeometryShaderhandle = InvalidID;
			this->m_PixelShaderhandle = InvalidID;
			// シェーダーに渡す追加パラメーターを配するハンドル
			for (auto& h : this->m_VertexShadercbhandle) {
				h = InvalidID;
			}
			this->m_GeometryShaderMatcbhandle = InvalidID;
			this->m_GeometryShaderParamHandle = InvalidID;
			this->m_PixelShaderSendDispSizeHandle = InvalidID;
			for (auto& h : this->m_PixelShadercbhandle) {
				h = InvalidID;
			}
		}
		~ShaderController(void) noexcept {
			Dispose();
		}
	public:
		// 初期化
		void			Init(const char* VertexShader, const char* PixelShader) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			// 頂点シェーダー周り
			for (auto& h : this->m_VertexShadercbhandle) {
				h = DxLib::CreateShaderConstantBuffer(sizeof(float) * 4);
			}
			this->m_VertexShaderhandle = DxLib::LoadVertexShader(VertexShader);
			// ピクセルシェーダ―周り
			this->m_PixelShaderSendDispSizeHandle = DxLib::CreateShaderConstantBuffer(sizeof(float) * 4);
			for (auto& h : this->m_PixelShadercbhandle) {
				h = DxLib::CreateShaderConstantBuffer(sizeof(float) * 4);
			}
			this->m_PixelShaderhandle = DxLib::LoadPixelShader(PixelShader);
			// 影用の深度記録画像を作成した際のカメラのビュー行列と射影行列を設定するための定数バッファの作成
			for (auto& h : this->m_LightCameraMatrixHandle) {
				h = DxLib::CreateShaderConstantBuffer(sizeof(LIGHTCAMERA_MATRIX));
			}
		}
		void			AddGeometryShader(const char* GeometryShader) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			this->m_GeometryShaderMatcbhandle = DxLib::CreateShaderConstantBuffer(sizeof(DX_D3D11_GS_CONST_BUFFER_BASE));
			this->m_GeometryShaderParamHandle = DxLib::CreateShaderConstantBuffer(sizeof(float) * 8);
			this->m_GeometryShaderhandle = DxLib::LoadGeometryShader(GeometryShader);
		}
		// 後始末
		void			Dispose(void) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			// 頂点シェーダー周り
			for (auto& h : this->m_LightCameraMatrixHandle) {
				DxLib::DeleteShaderConstantBuffer(h);
			}
			for (auto& h : this->m_VertexShadercbhandle) {
				DxLib::DeleteShaderConstantBuffer(h);
			}
			DxLib::DeleteShader(this->m_VertexShaderhandle);
			// 
			DxLib::DeleteShaderConstantBuffer(this->m_GeometryShaderMatcbhandle);
			DxLib::DeleteShader(this->m_GeometryShaderhandle);
			// ピクセルシェーダ―周り
			DxLib::DeleteShaderConstantBuffer(this->m_PixelShaderSendDispSizeHandle);
			for (auto& h : this->m_PixelShadercbhandle) {
				DxLib::DeleteShaderConstantBuffer(h);
			}
			DxLib::DeleteShader(this->m_PixelShaderhandle);
		}
	public:
		// 頂点シェーダ―のSlot番目のレジスタに情報をセット(Slot>=4)
		void			SetVertexCameraMatrix(int Slot, const Util::Matrix4x4& View, const Util::Matrix4x4& Projection) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			auto& BufferHandle = this->m_LightCameraMatrixHandle[static_cast<size_t>(Slot - 4)];
			// 設定したカメラのビュー行列と射影行列を取得しておく
			LIGHTCAMERA_MATRIX* LightCameraMatrixConst = (LIGHTCAMERA_MATRIX*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);
			LightCameraMatrixConst->ViewMatrix = View.get();
			LightCameraMatrixConst->ProjectionMatrix = Projection.get();

			DxLib::UpdateShaderConstantBuffer(BufferHandle);
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_VERTEX, Slot);		// 影用深度記録画像を描画したときのカメラのビュー行列と射影行列を定数に設定する
		}
		// 頂点シェーダ―のSlot番目のレジスタに情報をセット(Slot>=4)
		void			SetVertexParam(int Slot, float param1, float param2, float param3, float param4) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			auto& BufferHandle = this->m_VertexShadercbhandle[static_cast<size_t>(Slot - 4)];
			DxLib::FLOAT4* f4 = (DxLib::FLOAT4*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);		// 頂点シェーダー用の定数バッファのアドレスを取得
			f4->x = param1;
			f4->y = param2;
			f4->z = param3;
			f4->w = param4;
			DxLib::UpdateShaderConstantBuffer(BufferHandle);								// 頂点シェーダー用の定数バッファを更新して書き込んだ内容を反映する
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_VERTEX, Slot);		// 頂点シェーダーの定数バッファを定数バッファレジスタ４にセット
		}
		// シェーダ―のSlot番目のレジスタに情報をセット(Slot>=4)
		void			SetGeometryCONSTBUFFER(int Slot, const DxLib::MATRIX* ViewMatrix, const DxLib::MATRIX* ProjectionMatrix) const noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			if (this->m_GeometryShaderhandle == InvalidID) { return; }
			auto& BufferHandle = this->m_GeometryShaderMatcbhandle;
			DX_D3D11_GS_CONST_BUFFER_BASE* LightCameraMatrixConst = (DX_D3D11_GS_CONST_BUFFER_BASE*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);

			// ビュー変換用行列をセットする
			LightCameraMatrixConst->ViewMatrix[0][0] = ViewMatrix->m[0][0];
			LightCameraMatrixConst->ViewMatrix[0][1] = ViewMatrix->m[1][0];
			LightCameraMatrixConst->ViewMatrix[0][2] = ViewMatrix->m[2][0];
			LightCameraMatrixConst->ViewMatrix[0][3] = ViewMatrix->m[3][0];
			LightCameraMatrixConst->ViewMatrix[1][0] = ViewMatrix->m[0][1];
			LightCameraMatrixConst->ViewMatrix[1][1] = ViewMatrix->m[1][1];
			LightCameraMatrixConst->ViewMatrix[1][2] = ViewMatrix->m[2][1];
			LightCameraMatrixConst->ViewMatrix[1][3] = ViewMatrix->m[3][1];
			LightCameraMatrixConst->ViewMatrix[2][0] = ViewMatrix->m[0][2];
			LightCameraMatrixConst->ViewMatrix[2][1] = ViewMatrix->m[1][2];
			LightCameraMatrixConst->ViewMatrix[2][2] = ViewMatrix->m[2][2];
			LightCameraMatrixConst->ViewMatrix[2][3] = ViewMatrix->m[3][2];
			// 投影変換用行列をセットする
			LightCameraMatrixConst->ProjectionMatrix[0][0] = ProjectionMatrix->m[0][0];
			LightCameraMatrixConst->ProjectionMatrix[0][1] = ProjectionMatrix->m[1][0];
			LightCameraMatrixConst->ProjectionMatrix[0][2] = ProjectionMatrix->m[2][0];
			LightCameraMatrixConst->ProjectionMatrix[0][3] = ProjectionMatrix->m[3][0];
			LightCameraMatrixConst->ProjectionMatrix[1][0] = ProjectionMatrix->m[0][1];
			LightCameraMatrixConst->ProjectionMatrix[1][1] = ProjectionMatrix->m[1][1];
			LightCameraMatrixConst->ProjectionMatrix[1][2] = ProjectionMatrix->m[2][1];
			LightCameraMatrixConst->ProjectionMatrix[1][3] = ProjectionMatrix->m[3][1];
			LightCameraMatrixConst->ProjectionMatrix[2][0] = ProjectionMatrix->m[0][2];
			LightCameraMatrixConst->ProjectionMatrix[2][1] = ProjectionMatrix->m[1][2];
			LightCameraMatrixConst->ProjectionMatrix[2][2] = ProjectionMatrix->m[2][2];
			LightCameraMatrixConst->ProjectionMatrix[2][3] = ProjectionMatrix->m[3][2];
			LightCameraMatrixConst->ProjectionMatrix[3][0] = ProjectionMatrix->m[0][3];
			LightCameraMatrixConst->ProjectionMatrix[3][1] = ProjectionMatrix->m[1][3];
			LightCameraMatrixConst->ProjectionMatrix[3][2] = ProjectionMatrix->m[2][3];
			LightCameraMatrixConst->ProjectionMatrix[3][3] = ProjectionMatrix->m[3][3];

			DxLib::UpdateShaderConstantBuffer(BufferHandle);
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_GEOMETRY, Slot);		// 影用深度記録画像を描画したときのカメラのビュー行列と射影行列を定数に設定する
		}

		void SetGeometryParam(int Slot, const Util::VECTOR3D& camPos, float time, float windDirX, float windDirZ, float windPower, float width, float height) const noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			if (this->m_GeometryShaderhandle == InvalidID) { return; }
			float* f = (float*)DxLib::GetBufferShaderConstantBuffer(this->m_GeometryShaderParamHandle);
			f[0] = camPos.x;
			f[1] = camPos.y;
			f[2] = camPos.z;
			f[3] = time;
			f[4] = windDirX;
			f[5] = windDirZ;
			f[6] = windPower;
			f[7] = width;
			// 高さなどさらに必要な場合は sizeof(float) * 12 に拡張してください
			DxLib::UpdateShaderConstantBuffer(this->m_GeometryShaderParamHandle);
			DxLib::SetShaderConstantBuffer(this->m_GeometryShaderParamHandle, DX_SHADERTYPE_GEOMETRY, Slot);
		}
		// ピクセルシェーダ―のSlot番目のレジスタに情報をセット(Slot>=4)
		void			SetPixelCameraMatrix(int Slot, const Util::Matrix4x4& View, const Util::Matrix4x4& Projection) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			auto& BufferHandle = this->m_LightCameraMatrixHandle[static_cast<size_t>(Slot - 4)];
			// 設定したカメラのビュー行列と射影行列を取得しておく
			LIGHTCAMERA_MATRIX* LightCameraMatrixConst = (LIGHTCAMERA_MATRIX*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);
			LightCameraMatrixConst->ViewMatrix = View.get();
			LightCameraMatrixConst->ProjectionMatrix = Projection.get();

			DxLib::UpdateShaderConstantBuffer(BufferHandle);
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_PIXEL, Slot);		// 影用深度記録画像を描画したときのカメラのビュー行列と射影行列を定数に設定する
		}
		// ピクセルシェーダ―の2番目のレジスタに画面サイズの情報をセット
		void			SetPixelDispSize(int dispx, int dispy) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			auto& BufferHandle = this->m_PixelShaderSendDispSizeHandle;
			DxLib::FLOAT2* dispsize = (DxLib::FLOAT2*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);	// ピクセルシェーダー用の定数バッファのアドレスを取得
			dispsize->u = static_cast<float>(dispx);
			dispsize->v = static_cast<float>(dispy);
			DxLib::UpdateShaderConstantBuffer(BufferHandle);									// ピクセルシェーダー用の定数バッファを更新して書き込んだ内容を反映する
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_PIXEL, 2);				// ピクセルシェーダー用の定数バッファを定数バッファレジスタ2にセット
		}
		// ピクセルシェーダ―のSlot番目のレジスタに情報をセット(Slot>=3)
		void			SetPixelParam(int Slot, float param1, float param2, float param3, float param4) noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			auto& BufferHandle = this->m_PixelShadercbhandle[static_cast<size_t>(Slot - 3)];
			DxLib::FLOAT4* f4 = (DxLib::FLOAT4*)DxLib::GetBufferShaderConstantBuffer(BufferHandle);				// ピクセルシェーダー用の定数バッファのアドレスを取得
			f4->x = param1;
			f4->y = param2;
			f4->z = param3;
			f4->w = param4;
			DxLib::UpdateShaderConstantBuffer(BufferHandle);											// ピクセルシェーダー用の定数バッファを更新して書き込んだ内容を反映する
			DxLib::SetShaderConstantBuffer(BufferHandle, DX_SHADERTYPE_PIXEL, Slot);					// ピクセルシェーダー用の定数バッファを定数バッファレジスタ3にセット
		}
		// 3D空間に適用する場合の関数(引数に3D描画のラムダ式を代入)
		void			Draw_lamda(std::function<void()> doing) const noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) {
				doing();
				return;
			}
			DxLib::SetUseVertexShader(this->m_VertexShaderhandle);											// 使用する頂点シェーダーをセット
			DxLib::SetUsePixelShader(this->m_PixelShaderhandle);											// 使用するピクセルシェーダーをセット
			DxLib::SetUseGeometryShader(this->m_GeometryShaderhandle);										// 使用するジオメトリシェーダーをセット
			DxLib::MV1SetUseOrigShader(TRUE);
			doing();
			DxLib::MV1SetUseOrigShader(FALSE);
			DxLib::SetUseVertexShader(InvalidID);
			DxLib::SetUsePixelShader(InvalidID);
			DxLib::SetUseGeometryShader(InvalidID);
			if (this->m_GeometryShaderhandle != InvalidID) {
				DxLib::SetShaderConstantBuffer(InvalidID, DX_SHADERTYPE_GEOMETRY, 4);
				DxLib::SetShaderConstantBuffer(InvalidID, DX_SHADERTYPE_GEOMETRY, 5);
			}
			DxLib::SetShaderConstantBuffer(InvalidID, DX_SHADERTYPE_VERTEX, 4);
			DxLib::SetShaderConstantBuffer(InvalidID, DX_SHADERTYPE_VERTEX, 5);

		}
		void DrawPrimitive_lamda(std::function<void()> doing) const noexcept {
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) {
				doing();
				return;
			}
			DxLib::SetUseVertexShader(this->m_VertexShaderhandle);
			DxLib::SetUsePixelShader(this->m_PixelShaderhandle);
			doing();
			DxLib::SetUseVertexShader(InvalidID);
			DxLib::SetUsePixelShader(InvalidID);
			DxLib::SetShaderConstantBuffer(InvalidID, DX_SHADERTYPE_VERTEX, 4);
			DxLib::SetShaderConstantBuffer(InvalidID, DX_SHADERTYPE_VERTEX, 5);
		}
	};
	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	//スクリーンバッファのつかいまわし
	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	class PostPassScreenBufferPool : public Util::SingletonBase<PostPassScreenBufferPool> {
	private:
		friend class Util::SingletonBase<PostPassScreenBufferPool>;
	private:
		class PostPassScreenBuffer {
			static const int			m_Size = 3;
		private:
			std::array<Util::ScreenHandle, m_Size>	m_Screen{};
			int										m_xSize{};
			int										m_ySize{};
			int										m_ZBufferBitDepth{};
			int										m_UsedLocal{};
			int										m_Used{};
			int										m_UnUseFrame{};
			bool									m_isTrans{};
			bool									m_isDepth{};
			char		padding[6]{};
		public:
			PostPassScreenBuffer(int xsize, int ysize, bool trans, bool isDepth = false, int ZBufferBitDepth = InvalidID) noexcept {
				this->m_xSize = xsize;
				this->m_ySize = ysize;
				this->m_isTrans = trans;
				this->m_isDepth = isDepth;
				this->m_ZBufferBitDepth = ZBufferBitDepth;
				int PrevZBufferBitDepth{};
				if (this->m_ZBufferBitDepth != InvalidID) {
					PrevZBufferBitDepth = DxLib::GetCreateDrawValidGraphZBufferBitDepth();
					DxLib::SetCreateDrawValidGraphZBufferBitDepth(this->m_ZBufferBitDepth);
				}
				for (auto& s : this->m_Screen) {
					if (this->m_isDepth) {
						s.MakeDepth(this->m_xSize, this->m_ySize);
					}
					else {
						s.Make(this->m_xSize, this->m_ySize, this->m_isTrans);
					}
				}
				if (this->m_ZBufferBitDepth != InvalidID) {
					DxLib::SetCreateDrawValidGraphZBufferBitDepth(PrevZBufferBitDepth);
				}
				this->m_Used = 0;
				this->m_UnUseFrame = 0;
				ResetUseCount();
			}
			PostPassScreenBuffer(const PostPassScreenBuffer&) = delete;
			PostPassScreenBuffer(PostPassScreenBuffer&&) = delete;
			PostPassScreenBuffer& operator=(const PostPassScreenBuffer&) = delete;
			PostPassScreenBuffer& operator=(PostPassScreenBuffer&&) = delete;
			~PostPassScreenBuffer(void) noexcept {
				for (auto& s : this->m_Screen) {
					s.Dispose();
				}
			}
		public:
			const Util::ScreenHandle* PopBlankScreen(void) noexcept {
				if (this->m_UsedLocal >= this->m_Size) {
					MessageBox(NULL, "None Blank PostPassScreenBuffer", "", MB_OK);
					exit(InvalidID);
				}
				auto* Ret = &this->m_Screen[static_cast<size_t>(this->m_UsedLocal)];
				++this->m_Used;
				++this->m_UsedLocal;
				return Ret;
			}
			bool IsActive(void) const noexcept {
				return this->m_UnUseFrame <= 5;//5フレーム以上使われていない
			}
			bool Equal(int xsize, int ysize, bool trans, bool isDepth, int ZBufferBitDepth) const noexcept {
				return (
					(this->m_xSize == xsize) &&
					(this->m_ySize == ysize) &&
					(this->m_isTrans == trans) &&
					(this->m_isDepth == isDepth) &&
					this->m_ZBufferBitDepth == ZBufferBitDepth
					);
			}
			void ResetUseCount(void) noexcept {
				this->m_UsedLocal = 0;
			}
		public:
			void Update(void) noexcept {
				if (this->m_Used != 0) {
					this->m_Used = 0;
					this->m_UnUseFrame = 0;
				}
				else {
					++this->m_UnUseFrame;
				}
				ResetUseCount();
			}
		};
	private:
		std::vector<std::unique_ptr<PostPassScreenBuffer>>	m_ScreenBuffer;		// 描画スクリーン
	private:
		PostPassScreenBufferPool(void) noexcept {}
		PostPassScreenBufferPool(const PostPassScreenBufferPool&) = delete;
		PostPassScreenBufferPool(PostPassScreenBufferPool&&) = delete;
		PostPassScreenBufferPool& operator=(const PostPassScreenBufferPool&) = delete;
		PostPassScreenBufferPool& operator=(PostPassScreenBufferPool&&) = delete;
		virtual ~PostPassScreenBufferPool(void) noexcept {}
	public:
		const std::unique_ptr<PostPassScreenBuffer>& GetBlankScreen(int xsize, int ysize, bool trans, bool isDepth = false, int ZBufferBitDepth = InvalidID) noexcept {
			auto Find = std::find_if(this->m_ScreenBuffer.begin(), this->m_ScreenBuffer.end(), [&](const std::unique_ptr<PostPassScreenBuffer>& tgt) {
				return  tgt->Equal(xsize, ysize, trans, isDepth, ZBufferBitDepth);
				});
			if (Find != this->m_ScreenBuffer.end()) {
				return (*Find);
			}
			this->m_ScreenBuffer.emplace_back(std::make_unique<PostPassScreenBuffer>(xsize, ysize, trans, isDepth, ZBufferBitDepth));
			return this->m_ScreenBuffer.back();
		}
		void ResetUseCount(int xsize, int ysize, bool trans, bool isDepth = false, int ZBufferBitDepth = InvalidID) noexcept {
			for (auto& s : this->m_ScreenBuffer) {
				if (s->Equal(xsize, ysize, trans, isDepth, ZBufferBitDepth)) {
					s->ResetUseCount();
				}
			}
		}
	public:
		void FirstUpdate(void) noexcept {
			for (auto& s : this->m_ScreenBuffer) {
				s->Update();
			}
			//使われていないスクリーンバッファは消す
			for (size_t loop = 0, max = this->m_ScreenBuffer.size(); loop < max; ++loop) {
				auto& s = this->m_ScreenBuffer[loop];
				if (!s->IsActive()) {
					s.reset();
					std::swap(s, this->m_ScreenBuffer.back());
					this->m_ScreenBuffer.pop_back();
					--loop;
					--max;
				}
			}
		}
	};
	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	//ポストプロセス
	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	class PostPassEffect : public Util::SingletonBase<PostPassEffect> {
	private:
		friend class Util::SingletonBase<PostPassEffect>;
	public:
		class Gbuffer {
		public:
			Gbuffer(void) noexcept {}
			Gbuffer(const Gbuffer&) = delete;
			Gbuffer(Gbuffer&&) = delete;
			Gbuffer& operator=(const Gbuffer&) = delete;
			Gbuffer& operator=(Gbuffer&&) = delete;
			virtual ~Gbuffer(void) noexcept {}
		private:
			Util::ScreenHandle			m_ColorScreen;	// そのまま透過なしにしたスクリーン
			Util::ScreenHandle			m_NormalScreen;	// 法線のGバッファ
			Util::ScreenHandle			m_DepthScreen;	// 深度のGバッファ
		public:
			const auto& GetColorBuffer(void) const noexcept { return this->m_ColorScreen; }
			const auto& GetNormalBuffer(void) const noexcept { return this->m_NormalScreen; }
			const auto& GetDepthBuffer(void) const noexcept { return this->m_DepthScreen; }
		public:
			void		Load(int xsize, int ysize) noexcept {
				auto Prev = DxLib::GetCreateDrawValidGraphZBufferBitDepth();
				DxLib::SetCreateDrawValidGraphZBufferBitDepth(24);
				this->m_ColorScreen.Make(xsize, ysize, false);
				this->m_NormalScreen.Make(xsize, ysize, false);
				this->m_DepthScreen.MakeDepth(xsize, ysize);
				DxLib::SetCreateDrawValidGraphZBufferBitDepth(Prev);
			}
			void		Dispose(void) noexcept {
				this->m_ColorScreen.Dispose();
				this->m_NormalScreen.Dispose();
				this->m_DepthScreen.Dispose();
			}
			void		Reset(void) noexcept {
				this->m_ColorScreen.SetDraw_Screen();
				this->m_NormalScreen.SetDraw_Screen();
				this->m_NormalScreen.FillGraph(128, 128, 255);
				this->m_DepthScreen.SetDraw_Screen();
				this->m_DepthScreen.FillGraph(255, 0, 0);
			}
		};
	public:
		// ベース
		class PostPassBase {
		protected:
			bool	m_PrevActive{ false };
			char		padding[7]{};
		public:
			PostPassBase(void) noexcept {}
			virtual ~PostPassBase(void) noexcept {}
		protected:
			virtual void Load_Sub(void) noexcept {}
			virtual void Dispose_Sub(void) noexcept {}
			virtual bool IsActive_Sub(void) noexcept { return true; }
			virtual void SetEffect_Sub(Util::ScreenHandle*, Gbuffer*, const Camera::Camera3DInfo&) noexcept {}
		public:
			bool IsActive(void) noexcept { return IsActive_Sub(); }
			void UpdateActive(bool active) noexcept {
				if (this->m_PrevActive != active) {
					this->m_PrevActive = active;
					if (active) {
						Load_Sub();
					}
					else {
						Dispose_Sub();
					}
				}
			}
			void SetEffect(Util::ScreenHandle* TargetGraph, Gbuffer* pGbuffer, const Camera::Camera3DInfo& CameraForDraw) noexcept {
				if (IsActive()) {
					SetEffect_Sub(TargetGraph, pGbuffer, CameraForDraw);
				}
			}
		};
	private:
		//
		class ShadowDraw {
			static const int EXTEND = 2;
		private:
			Util::ScreenHandle			m_BaseShadowHandle;
			Util::ScreenHandle			m_DepthBaseScreenHandle;
			Util::ScreenHandle			m_DepthScreenHandle;
			Util::ScreenHandle			m_DepthFarScreenHandle;

			ShaderController			m_Shader;
			ShaderController			m_ShaderRigid;
			Util::VECTOR3D				m_ShadowVec{ Util::VECTOR3D::up() };
			float						m_Scale{ 1.f };

			bool						m_PrevShadow{ false };
			char		padding[7]{};

			std::array<Util::Matrix4x4, 2>	m_CamViewMatrix{};
			std::array<Util::Matrix4x4, 2>	m_CamProjectionMatrix{};
		public:
			ShadowDraw(void) noexcept {
				this->m_PrevShadow = false;
				UpdateActive();
			}
			ShadowDraw(const ShadowDraw&) = delete;
			ShadowDraw(ShadowDraw&&) = delete;
			ShadowDraw& operator=(const ShadowDraw&) = delete;
			ShadowDraw& operator=(ShadowDraw&&) = delete;
			~ShadowDraw(void) noexcept {
				if (this->m_PrevShadow) {
					Dispose();
				}
			}
		private:
			void SetupCam(Util::VECTOR3D Center, float scale) const noexcept {
				DxLib::ClearDrawScreen();
				DxLib::SetupCamera_Ortho(30.f * scale);						// カメラのタイプを正射影タイプにセット、描画範囲も指定
				DxLib::SetCameraNearFar(0.05f * scale, 60.f * scale);		// 描画する奥行き範囲をセット
				// カメラの位置と注視点はステージ全体が見渡せる位置
				auto Vec = this->m_ShadowVec;
				if (Vec.x == 0.f && Vec.z == 0.f) {
					Vec.z = (0.1f);
				}
				DxLib::SetCameraPositionAndTarget_UpVecY((Center - Vec.normalized() * (30.f * scale)).get(), Center.get());
			}
			void			Init(void) noexcept {
				int xsizeEx = kWindowWidth / EXTEND;
				int ysizeEx = kWindowHeight / EXTEND;

				auto Prev = DxLib::GetCreateDrawValidGraphZBufferBitDepth();
				DxLib::SetCreateDrawValidGraphZBufferBitDepth(24);

				this->m_BaseShadowHandle.Make(xsizeEx, ysizeEx, TRUE);
				int size = 2 << 10;
				this->m_DepthBaseScreenHandle.Make(size, size, FALSE);			// 深度バッファ用の作成
				this->m_DepthScreenHandle.MakeDepth(size, size);					// 深度バッファの作成
				this->m_DepthFarScreenHandle.MakeDepth(size, size);				// 深度バッファの作成

				DxLib::SetCreateDrawValidGraphZBufferBitDepth(Prev);

				this->m_Shader.Init("CommonData/shader/VS_SoftShadow.vso", "CommonData/shader/PS_SoftShadow.pso");
				this->m_ShaderRigid.Init("CommonData/shader/VS_SoftShadow_Rigid.vso", "CommonData/shader/PS_SoftShadow.pso");
			}
			void			Dispose(void) noexcept {
				this->m_BaseShadowHandle.Dispose();
				this->m_DepthBaseScreenHandle.Dispose();
				this->m_DepthScreenHandle.Dispose();
				this->m_DepthFarScreenHandle.Dispose();
				this->m_Shader.Dispose();
				this->m_ShaderRigid.Dispose();
			}
		public:
			const auto& GetCamViewMatrix(bool isFar) const noexcept { return this->m_CamViewMatrix[static_cast<size_t>(isFar ? 1 : 0)]; }
			const auto& GetCamProjectionMatrix(bool isFar) const noexcept { return this->m_CamProjectionMatrix[static_cast<size_t>(isFar ? 1 : 0)]; }
			const auto& GetDepthScreen(void) const noexcept { return this->m_DepthScreenHandle; }
			const auto& GetDepthFarScreen(void) const noexcept { return this->m_DepthFarScreenHandle; }//未使用
		public:
			void			SetVec(const Util::VECTOR3D& Vec) noexcept { this->m_ShadowVec = Vec; }
			void			SetDraw(std::function<void()> doing_rigid, std::function<void()> doing, const Camera::Camera3DInfo& CameraForDraw) noexcept {
				Camera::Camera3DInfo tmp_cam = CameraForDraw;

				this->m_BaseShadowHandle.SetUseTextureToShader(0);				// 影用深度記録画像をテクスチャにセット
				this->m_DepthScreenHandle.SetUseTextureToShader(1);
				this->m_DepthFarScreenHandle.SetUseTextureToShader(2);
				// 影の結果を出力
				tmp_cam.SetCamInfo(tmp_cam.GetCamFov(), 0.01f * Scale3DRate, 30.f * Scale3DRate);
				this->m_BaseShadowHandle.SetDraw_Screen();
				tmp_cam.FlipCamInfo();
				{
					const float ShadowLevel = static_cast<float>(kShadowLevel);
					this->m_Shader.SetPixelParam(3, ShadowLevel, this->m_Scale * 450.f, 1.f, 1.5f);
					this->m_Shader.SetVertexCameraMatrix(4, GetCamViewMatrix(false), GetCamProjectionMatrix(false));
					this->m_Shader.SetVertexCameraMatrix(5, GetCamViewMatrix(true), GetCamProjectionMatrix(true));
					this->m_Shader.Draw_lamda(doing);
					this->m_ShaderRigid.SetPixelParam(3, ShadowLevel, this->m_Scale * 450.f, 1.f, 1.5f);
					this->m_ShaderRigid.SetVertexCameraMatrix(4, GetCamViewMatrix(false), GetCamProjectionMatrix(false));
					this->m_ShaderRigid.SetVertexCameraMatrix(5, GetCamViewMatrix(true), GetCamProjectionMatrix(true));
					this->m_ShaderRigid.Draw_lamda(doing_rigid);
				}
				DxLib::SetUseTextureToShader(1, InvalidID);				// 使用テクスチャの設定を解除
				DxLib::SetUseTextureToShader(2, InvalidID);				// 使用テクスチャの設定を解除
				// 後処理
				this->m_BaseShadowHandle.GraphBlend(this->m_DepthBaseScreenHandle, 255, DX_GRAPH_BLEND_RGBA_SELECT_MIX,
					DX_RGBA_SELECT_SRC_G, DX_RGBA_SELECT_SRC_G, DX_RGBA_SELECT_SRC_G, DX_RGBA_SELECT_SRC_R);
			}
			void			SetActive(bool shadow) noexcept {
				if (this->m_PrevShadow != shadow) {
					this->m_PrevShadow = shadow;
					if (shadow) {
						Init();
					}
					else {
						Dispose();
					}
				}
			}
			bool			UpdateActive(void) noexcept {
				bool shadow = kShadowLevel > 0;
				if (this->m_PrevShadow != shadow) {
					SetActive(shadow);
					if (shadow) {
						return true;
					}
				}
				return false;
			}
		public:
			void			Update(std::function<void()> Shadowdoing, Util::VECTOR3D Center, float Scale) noexcept {
				this->m_Scale = Scale;
				// 影用の深度記録画像の準備を行う
				this->m_DepthBaseScreenHandle.SetRenderTargetToShader(0);
				DxLib::SetRenderTargetToShader(1, InvalidID);
				this->m_DepthScreenHandle.SetRenderTargetToShader(2);
				{
					SetupCam(Center, this->m_Scale * Scale3DRate);
					this->m_CamViewMatrix[0] = DxLib::GetCameraViewMatrix();
					this->m_CamProjectionMatrix[0] = DxLib::GetCameraProjectionMatrix();
					Shadowdoing();
				}
				DxLib::SetRenderTargetToShader(0, InvalidID);
				DxLib::SetRenderTargetToShader(1, InvalidID);
				DxLib::SetRenderTargetToShader(2, InvalidID);
			}
			void			UpdateFar(std::function<void()> Shadowdoing, Util::VECTOR3D Center, float Scale) noexcept {
				// 影用の深度記録画像の準備を行う
				this->m_DepthBaseScreenHandle.SetRenderTargetToShader(0);
				DxLib::SetRenderTargetToShader(1, InvalidID);
				this->m_DepthFarScreenHandle.SetRenderTargetToShader(2);
				{
					SetupCam(Center, Scale * Scale3DRate);
					this->m_CamViewMatrix[1] = DxLib::GetCameraViewMatrix();
					this->m_CamProjectionMatrix[1] = DxLib::GetCameraProjectionMatrix();
					Shadowdoing();
				}
				DxLib::SetRenderTargetToShader(0, InvalidID);
				DxLib::SetRenderTargetToShader(1, InvalidID);
				DxLib::SetRenderTargetToShader(2, InvalidID);
			}
			void			Draw(void) noexcept {
				DxLib::SetDrawBlendMode(DX_BLENDMODE_ALPHA, 128);
				this->m_BaseShadowHandle.DrawExtendGraph(0, 0, kWindowWidth, kWindowHeight, true);
				DxLib::SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
				//this->m_DepthBaseScreenHandle.DrawExtendGraph(0, 0,1080,1080, true);
			}
		};
		//
		struct DoFParam {
			float						m_near{ 0.f };
			float						m_far{ 0.f };
			float						m_near_Max{ 0.f };
			float						m_far_Min{ 0.f };
		public:
			void			Reset(void) noexcept {
				this->m_near = 0.f;
				this->m_far = 0.f;
				this->m_near_Max = 0.f;
				this->m_far_Min = 0.f;
			}
		};
		struct ScopeParam {
			bool						m_IsActive{ false };
			char		padding[3]{};
			float						m_Xpos{ 0.f };
			float						m_Ypos{ 0.f };
			float						m_Radius{ 0.f };
			float						m_Zoom{ 0.f };
		public:
			void			Reset(void) noexcept {
				this->m_IsActive = false;
				this->m_Zoom = 1.f;
			}
		};
		class GodRayParam {
			float						m_GodRayPer{ 0.5f };
			float						m_GodRayPerByPostPass{ 1.f };
		public:
			auto			GetGodRayPerRet(void) const noexcept { return this->m_GodRayPer * this->m_GodRayPerByPostPass; }
			auto			IsActive(void) const noexcept { return this->m_GodRayPer > 0.f; }
		public:
			void			SetGodRayPer(float value) noexcept { this->m_GodRayPer = value; }
			void			SetGodRayPerByPostPass(float value) noexcept {
				Util::Easing(&this->m_GodRayPerByPostPass, value, 0.995f);
			}
		};
		struct ColorParam {
			int							m_InColorPerMin = 20;
			int							m_InColorPerMax = 255;
			float						m_InColorGamma = 1.1f;
		};
	public:
		struct DecalParam {
			bool				m_IsActive{ false };
			const Util::GraphHandle* pDecal{};
			Util::Matrix4x4		WorldMat{};
			Util::Matrix4x4		RotMat{};     // ★拡大再計算用に回転行列を保持
			Util::VECTOR3D		CenterPos{};  // カリング用ワールド座標
			float				CurrentSize{ 1.0f }; // ★現在のサイズ
			float				MaxSize{ 2.0f };     // ★統合時の最大サイズ上限
			float				Radius{ 1.0f };      // カリング用半径
			COLOR_F				color{ 1.0f, 1.0f, 1.0f, 1.0f };
			float				LifeTime{ 15.0f };
			float				MaxLifeTime{ 15.0f };
		};
	private:
		static constexpr size_t kMaxDecalNum = 64; // 最大同時表示数
		std::array<DecalParam, kMaxDecalNum> m_DecalPool{};
		size_t m_DecalCursor{ 0 };

		std::array<std::unique_ptr<PostPassBase>, 16>	m_PostPass;
		//
		std::unique_ptr<ShadowDraw>	m_ShadowDraw;
		float						m_ShadowScale{ 1.f };
		bool						m_ShadowFarChange{ false };
		bool						m_IsActiveGBuffer{ false };
		char		padding[2]{};
		Util::ScreenHandle			m_BufferScreen;	// 描画スクリーン

		Util::ScreenHandle			m_DepthColorScreen;	// 描画スクリーン
		Util::ScreenHandle			m_DepthNormalScreen;	// 描画スクリーン
		Util::ScreenHandle			m_DepthBufferScreen;	// 描画スクリーン
		Util::ScreenHandle			m_DepthBufferScreen2;	// 描画スクリーン
		Gbuffer						m_Gbuffer;
		Camera::Camera3DInfo		m_Camera{};
		ColorParam					m_ColorParam{};
		DoFParam					m_DoFParam{};
		ScopeParam					m_ScopeParam{};
		float						m_BlackOutParamPer{ 0.f };
		float						m_AberrationPower{ 1.f };
		float						m_DistortionPer{ 120.f };
		GodRayParam					m_GodRayParam{};
		Util::VECTOR3D				m_AmbientLightVec{};
		Util::ScreenHandle			m_DepthDiff;
		Shader2DController			m_Shader;
	public:
		const auto&		GetBufferScreen(void) const noexcept { return this->m_BufferScreen; }
		const auto&		GetAmbientLightVec(void) const noexcept { return this->m_AmbientLightVec; }
		const auto&		GetCameraInfo(void) const noexcept { return this->m_Camera; }
		const auto&		GetDecalPool(void) const noexcept { return this->m_DecalPool; }
		const auto&		GetShadowDraw(void) const noexcept { return this->m_ShadowDraw; }
		const auto&		GetDoFParam(void) const noexcept { return this->m_DoFParam; }
		const auto&		GetScopeParam(void) const noexcept { return this->m_ScopeParam; }
		const auto&		GetBlackOutParamPer(void) const noexcept { return this->m_BlackOutParamPer; }
		const auto&		GetGodRayParam(void) const noexcept { return this->m_GodRayParam; }
		const auto&		GetAberrationPower(void) const noexcept { return this->m_AberrationPower; }
		const auto&		GetDistortionPer(void) const noexcept { return this->m_DistortionPer; }
	public:
		// 弾痕を追加（リングバッファで古いものから自動上書き）
		void AddDecalParam(const Util::GraphHandle* pDecal, const Util::VECTOR3D& hitPos, const Util::VECTOR3D& hitNormal, float size, float lifeSec = 15.0f, COLOR_F color = GetColorF(1.0f, 1.0f, 1.0f, 1.0f)) noexcept {
			if (!pDecal) return;

			Util::VECTOR3D n = hitNormal.normalized();

			// ★近接・同方向の重複チェック（見つかったら既存デカールを拡大して統合）
			for (auto& existing : this->m_DecalPool) {
				if (!existing.m_IsActive) continue;
				if (existing.pDecal != pDecal) continue; // 別素材（木と地面など）は統合しない
				if (existing.LifeTime < 3.0f) continue;  // 消えかけの古い弾痕は新規作成に回す

				// 現在のサイズに応じた統合判定距離（半径の0.6倍以内ならまとめる）
				float mergeDist = existing.CurrentSize * 0.6f;
				if ((existing.CenterPos - hitPos).sqrMagnitude() < mergeDist * mergeDist) {
					Util::VECTOR3D existingNormal = existing.WorldMat.zvec().normalized();
					if (Util::VECTOR3D::Dot(existingNormal, n) > 0.8f) {
						// 1. 中心座標を新しい着弾点の方へ少しだけ寄せる（重心移動）
						existing.CenterPos = Util::Lerp(existing.CenterPos, hitPos, 0.25f);

						// 2. サイズを拡大（例：1発重なるごとに +20% 拡大、最大で元の2.2倍まで）
						existing.CurrentSize = std::min(existing.CurrentSize + size * 0.5f, existing.MaxSize);
						existing.Radius = existing.CurrentSize * 0.8f;

						// 3. 新しいサイズで WorldMat を再構築
						Util::Matrix4x4 scaleMat = Util::Matrix4x4::GetScale(
							Util::VECTOR3D::vget(existing.CurrentSize, existing.CurrentSize, existing.CurrentSize * 0.6f)
						);
						existing.WorldMat = scaleMat * existing.RotMat * Util::Matrix4x4::Mtrans(existing.CenterPos);

						// 4. 寿命をリセットして新鮮な弾痕にする
						existing.LifeTime = std::max(existing.LifeTime, lifeSec);
						return;
					}
				}
			}

			// 新規作成（統合対象がなかった場合）
			Util::VECTOR3D upRef = (std::abs(n.y) > 0.99f) ? Util::VECTOR3D::forward() : Util::VECTOR3D::up();
			Util::Matrix4x4 rotMat =
				Util::Matrix4x4::RotAxis(Util::VECTOR3D::forward(), Util::deg2rad(Util::GetRandf(180.0f))) *
				Util::Matrix4x4::Axis1(upRef, n);

			Util::Matrix4x4 scaleMat = Util::Matrix4x4::GetScale(Util::VECTOR3D::vget(size, size, size));

			auto& slot = this->m_DecalPool[this->m_DecalCursor];
			slot.m_IsActive = true;
			slot.pDecal = pDecal;
			slot.RotMat = rotMat;
			slot.CenterPos = hitPos;
			slot.CurrentSize = size;
			slot.MaxSize = size * 10.f; // 最大2.2倍まで成長
			slot.Radius = size * 0.8f;
			slot.WorldMat = scaleMat * rotMat * Util::Matrix4x4::Mtrans(hitPos);
			slot.color = color;
			slot.LifeTime = lifeSec;
			slot.MaxLifeTime = lifeSec;

			this->m_DecalCursor = (this->m_DecalCursor + 1) % kMaxDecalNum;
		}

		// 毎フレームの寿命更新
		void UpdateDecal() noexcept {
			for (auto& d : this->m_DecalPool) {
				if (!d.m_IsActive) continue;
				d.LifeTime -= 1.0f / 60.0f;
				if (d.LifeTime <= 0.0f) {
					d.m_IsActive = false;
				}
			}
		}


		auto&			SetScopeParam(void) noexcept { return this->m_ScopeParam; }
		void			SetAberrationPower(float value) noexcept { this->m_AberrationPower = value; }
		void			SetDistortionPer(float value) noexcept { this->m_DistortionPer = value; }
		void			SetBlackOutParamPer(float value) noexcept { this->m_BlackOutParamPer = value; }
		void			SetGodRayPerByPostPass(float value) noexcept { this->m_GodRayParam.SetGodRayPerByPostPass(value); }
		void			SetGodRayPer(float value) noexcept { this->m_GodRayParam.SetGodRayPer(value); }
		void			SetShadowScale(float value) noexcept { this->m_ShadowScale = value; }
		// ボケ始める場所を指定(完全にボケるのはニアファーの限度)
		void			SetDoFNearFar(float near_d, float far_d, float near_m, float far_m) noexcept {
			this->m_DoFParam.m_near = near_d;
			this->m_DoFParam.m_far = far_d;
			this->m_DoFParam.m_near_Max = near_m;
			this->m_DoFParam.m_far_Min = far_m;
		}
		//
		void			SetLevelFilter(int inMin, int inMax, float gamma) noexcept {
			this->m_ColorParam.m_InColorPerMin = std::clamp(inMin, 0, 255);
			this->m_ColorParam.m_InColorPerMax = std::clamp(inMax, 0, 255);
			this->m_ColorParam.m_InColorGamma = std::max(1.f, gamma);
		}
		void			ResetAllParams(void) noexcept {
			this->m_ScopeParam.Reset();
			SetAberrationPower(1.f);
			SetDistortionPer(1.f);
			SetBlackOutParamPer(0.f);
			SetGodRayPerByPostPass(0.f);
			SetShadowScale(1.f);
			SetLevelFilter(0, 255, 1.f);
		}
	private:
		PostPassEffect(void) noexcept;
		PostPassEffect(const PostPassEffect&) = delete;
		PostPassEffect(PostPassEffect&&) = delete;
		PostPassEffect& operator=(const PostPassEffect&) = delete;
		PostPassEffect& operator=(PostPassEffect&&) = delete;
		virtual ~PostPassEffect(void) noexcept {
			Dispose();
		}
	private:
		void		Init(void) noexcept {
			PostPassScreenBufferPool::Create();
			//
			this->m_ShadowDraw = std::make_unique<ShadowDraw>();
		}
		void		Dispose(void) noexcept {
			this->m_DepthColorScreen.Dispose();
			this->m_DepthNormalScreen.Dispose();
			this->m_DepthBufferScreen.Dispose();
			this->m_DepthBufferScreen2.Dispose();
			this->m_DepthDiff.Dispose();
			this->m_BufferScreen.Dispose();

			this->m_Shader.Dispose();

			PostPassScreenBufferPool::Release();
			// ポストエフェクト
			for (auto& P : this->m_PostPass) {
				if (!P) { continue; }
				P.reset();
			}
			this->m_ShadowDraw.reset();
		}
	private:
		void		UpdateActiveGBuffer(bool ActiveGBuffer) noexcept {
			if (this->m_IsActiveGBuffer != ActiveGBuffer) {
				this->m_IsActiveGBuffer = ActiveGBuffer;
				if (this->m_IsActiveGBuffer) {
					this->m_Gbuffer.Load(kWindowWidth, kWindowHeight);
				}
				else {
					this->m_Gbuffer.Dispose();
				}
			}
		}
		void		UpdateBuffer(void) noexcept {
			bool ActiveGBuffer = false;
			for (auto& P : this->m_PostPass) {
				if (!P) { continue; }
				if (!P->IsActive()) { continue; }
				ActiveGBuffer = true;
				break;
			}
			UpdateActiveGBuffer(ActiveGBuffer);
			for (auto& P : this->m_PostPass) {
				if (!P) { continue; }
				P->UpdateActive(P->IsActive());
			}
		}
	public:
		//
		void		SetAmbientLight(const Util::VECTOR3D& AmbientLightVec) noexcept {
			this->m_AmbientLightVec = AmbientLightVec;
			this->m_ShadowDraw->SetVec(this->m_AmbientLightVec);
		}
		//
		void		UpdateShadowActive(void) noexcept {
			if (this->m_ShadowDraw->UpdateActive()) {
				SetShadowFarChange();
			}
		}
		void		SetShadowFarChange(void) noexcept { this->m_ShadowFarChange = true; }
		bool		PopShadowFarChange(void) noexcept {
			if (this->m_ShadowFarChange) {
				this->m_ShadowFarChange = false;
				return true;
			}
			return false;
		}
		void		Update_Shadow(std::function<void()> doing, const Util::VECTOR3D& CenterPos, bool IsFar) noexcept {
			// 影用の深度記録画像の準備を行う
			if (!IsFar) {
				this->m_ShadowDraw->Update(doing, CenterPos, this->m_ShadowScale);
			}
			else {
				this->m_ShadowDraw->UpdateFar(doing, CenterPos, this->m_ShadowScale * 3.f);
			}
		}
		void		SetDrawShadow(std::function<void()> setshadowdoing_rigid, std::function<void()> setshadowdoing, const Camera::Camera3DInfo& CameraForDraw) noexcept {
			// 影画像の用意
			this->m_ShadowDraw->SetDraw(setshadowdoing_rigid, setshadowdoing, CameraForDraw);
		}
		void		SetDepthDraw(std::function<void()> done, const Camera::Camera3DInfo& CameraForDraw) noexcept {
			if (!kSilhouette) { return; }
			if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
			this->m_DepthBufferScreen.SetDraw_Screen();
			this->m_DepthBufferScreen.FillGraph(0, 0, 0);
			// カラーバッファを描画対象0に、法線バッファを描画対象1に設定
			this->m_DepthColorScreen.SetRenderTargetToShader(0);
			this->m_DepthNormalScreen.SetRenderTargetToShader(1);
			this->m_DepthBufferScreen.SetRenderTargetToShader(2);
			DxLib::ClearDrawScreenZBuffer();
			CameraForDraw.FlipCamInfo();
			DxLib::SetCameraNearFar(0.1f * Scale3DRate, 50.f * Scale3DRate);
			{
				done();
			}
			DxLib::SetRenderTargetToShader(0, InvalidID);
			DxLib::SetRenderTargetToShader(1, InvalidID);
			DxLib::SetRenderTargetToShader(2, InvalidID);
		}
		//
		void		StartDraw(const Camera::Camera3DInfo& CameraForDraw) noexcept {
			// リセット
			if (this->m_IsActiveGBuffer) {
				this->m_Gbuffer.Reset();
			}
			// カメラ
			this->m_Camera = CameraForDraw;
		}
		void		DrawGBuffer(float near_len, float far_len, std::function<void()> done, const Camera::Camera3DInfo& CameraForDraw) noexcept {
			// カラーバッファを描画対象0に、法線バッファを描画対象1に設定
			this->m_BufferScreen.SetRenderTargetToShader(0);
			if (this->m_IsActiveGBuffer) {
				this->m_Gbuffer.GetNormalBuffer().SetRenderTargetToShader(1);
				this->m_Gbuffer.GetDepthBuffer().SetRenderTargetToShader(2);
			}
			DxLib::ClearDrawScreenZBuffer();
			CameraForDraw.FlipCamInfo();
			DxLib::SetCameraNearFar(near_len, far_len);
			{
				done();
			}
			DxLib::SetRenderTargetToShader(0, InvalidID);
			if (this->m_IsActiveGBuffer) {
				DxLib::SetRenderTargetToShader(1, InvalidID);
				DxLib::SetRenderTargetToShader(2, InvalidID);
			}
		}
		void		EndDraw(const Camera::Camera3DInfo& CameraForDraw) noexcept {
			this->m_BufferScreen.SetDraw_Screen(false);
			auto* ScreenBufferPool = PostPassScreenBufferPool::Instance();

			// 影を落とす前にデカールを表面カラーへ合成する
			if (this->m_IsActiveGBuffer && this->m_PostPass[0] && this->m_PostPass[0]->IsActive()) {
				this->m_Gbuffer.GetColorBuffer().GraphFilterBlt(this->m_BufferScreen, DX_GRAPH_FILTER_DOWN_SCALE, 1);
				this->m_PostPass[0]->SetEffect(&this->m_BufferScreen, &this->m_Gbuffer, CameraForDraw);
			}

			// 影
			if (kShadowLevel > 0) {
				this->m_ShadowDraw->Draw();
			}
			// 色味補正
			this->m_BufferScreen.GraphFilter(DX_GRAPH_FILTER_LEVEL, this->m_ColorParam.m_InColorPerMin, this->m_ColorParam.m_InColorPerMax, static_cast<int>(this->m_ColorParam.m_InColorGamma * 100), 0, 255);
			// ポストプロセス
			ScreenBufferPool->FirstUpdate();
			if (this->m_IsActiveGBuffer) {
				for (size_t loop = 1; loop < this->m_PostPass.size(); ++loop) {
					auto& P = this->m_PostPass[loop];
					if (!P) { continue; }
					if (!P->IsActive()) { continue; }
					this->m_Gbuffer.GetColorBuffer().GraphFilterBlt(this->m_BufferScreen, DX_GRAPH_FILTER_DOWN_SCALE, 1);
					P->SetEffect(&this->m_BufferScreen, &this->m_Gbuffer, CameraForDraw);
				}
			}
			//深度による描画
			{
				if (!kSilhouette) { return; }
				if (DxLib::GetUseDirect3DVersion() != DX_DIRECT3D_11) { return; }
				static const int EXTEND = 4;

				int xsizeEx = kWindowWidth;
				int ysizeEx = kWindowHeight;

				this->m_DepthBufferScreen2.GraphFilterBlt(this->m_Gbuffer.GetDepthBuffer(), DX_GRAPH_FILTER_DOWN_SCALE, EXTEND);

				this->m_DepthDiff.SetDraw_Screen();
				this->m_DepthBufferScreen.SetUseTextureToShader(0);
				this->m_DepthBufferScreen2.SetUseTextureToShader(1);
				{
					this->m_Shader.SetDispSize(xsizeEx, ysizeEx);
					this->m_Shader.Draw();
				}
				DxLib::SetUseTextureToShader(0, InvalidID);				// 使用テクスチャの設定を解除
				DxLib::SetUseTextureToShader(1, InvalidID);				// 使用テクスチャの設定を解除
				this->m_DepthDiff.GraphFilter(DX_GRAPH_FILTER_GAUSS, 16, 1000);
				//pScreenBuffer->GraphFilter(DX_GRAPH_FILTER_BILATERAL_BLUR);
				this->m_BufferScreen.SetDraw_Screen(false);
				{
					SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
					DxLib::SetDrawBright(0, 128, 0);
					this->m_DepthDiff.DrawExtendGraph(0, 0, kWindowWidth, kWindowHeight, true);
					DxLib::SetDrawBright(255, 255, 255);
					SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
				}
			}
		}
	public:
		void		Reset(void) noexcept {
			UpdateActiveGBuffer(false);
			for (auto& P : this->m_PostPass) {
				if (!P) { continue; }
				P->UpdateActive(false);
			}
			this->m_ShadowDraw->SetActive(false);
			UpdateBuffer();
			ResetAllParams();
			UpdateShadowActive();

			this->m_BufferScreen.Dispose();

			{
				auto Prev = DxLib::GetCreateDrawValidGraphZBufferBitDepth();
				DxLib::SetCreateDrawValidGraphZBufferBitDepth(24);
				this->m_BufferScreen.Make(kWindowWidth, kWindowHeight, true);
				DxLib::SetCreateDrawValidGraphZBufferBitDepth(Prev);
			}

			this->m_DepthColorScreen.Dispose();
			this->m_DepthNormalScreen.Dispose();
			this->m_DepthBufferScreen.Dispose();
			this->m_DepthBufferScreen2.Dispose();
			this->m_DepthDiff.Dispose();
			this->m_Shader.Dispose();

			if (kSilhouette) {
				static const int EXTEND = 4;

				int xsizeEx = kWindowWidth / EXTEND;
				int ysizeEx = kWindowHeight / EXTEND;
				auto Prev = DxLib::GetCreateDrawValidGraphZBufferBitDepth();
				DxLib::SetCreateDrawValidGraphZBufferBitDepth(24);
				this->m_DepthColorScreen.Make(xsizeEx, ysizeEx);
				this->m_DepthNormalScreen.Make(xsizeEx, ysizeEx);
				this->m_DepthBufferScreen.MakeDepth(xsizeEx, ysizeEx);
				this->m_DepthBufferScreen2.MakeDepth(xsizeEx, ysizeEx);
				this->m_DepthDiff.Make(kWindowWidth, kWindowHeight, true);
				DxLib::SetCreateDrawValidGraphZBufferBitDepth(Prev);
				this->m_Shader.Init("CommonData/shader/PS_Depth.pso");
			}
		}
	};
};
