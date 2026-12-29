#pragma once

#include "../Util/SceneBase.hpp"

#include "../Obj/Obj.h"
#include "../Obj/Chara.h"

#include "../Util/PostPass.hpp"

class Game :public SceneBase {
	Chara chara;
	Util::MV1 m_SkyBox;
	Util::MV1 m_Map;


	// カメラ・マウス・フレーム再生状態
	int m_PrevMouseX = 0, m_PrevMouseY = 0;
	bool m_IsCameraRotating = false;
	float m_XRad = 0.f, m_YRad = 0.f;
public:
	Game() {}
	virtual ~Game() {}
public:
	void Load() override {
		chara.LoadChara();
		//マップロード
		Util::MV1::Load("data/Model/Map/model.mv1", &m_Map);
		m_Map.SetMaterialDrawAlphaTestAll(true, DX_CMP_GREATER, 128);
		Util::MV1::Load("data/Model/SkyBox/model.mv1", &m_SkyBox);
	}
	void StartUpdate() override {
		chara.Init();
		Util::KeyParam::Instance()->SetFixedMouse(true);
		Util::KeyParam::Instance()->SetFixedMouse(false);

		Util::VECTOR3D LightVec = Util::VECTOR3D::vget(-0.3f, -0.5f, -0.3f).normalized();

		auto* PostPassParts = Util::PostPassEffect::Instance();
		PostPassParts->SetShadowScale(0.1f);
		PostPassParts->SetAmbientLight(LightVec);

		//DoF
		PostPassParts->SetDoFNearFar(
			(Scale3DRate * 0.35f), Scale3DRate * 5.0f,
			(Scale3DRate * 0.15f), Scale3DRate * 30.0f);

		PostPassParts->SetGodRayPer(0.5f);


		SetLightEnable(true);
		SetLightDirection(LightVec.get());

		SetLightAmbColor(GetColorF(1.f, 1.f, 1.f, 1.0f));
		SetLightDifColor(GetColorF(1.0f, 1.0f, 1.0f, 1.0f));
	}
	void UpdateSub() override {
		// キャラクター更新
		chara.Update();
		//カメラ更新
		{
			Util::Matrix4x4 CamMat = chara.GetCamMat();
			m_Camera3D.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			m_Camera3D.SetCamInfo(Util::deg2rad((120.f - chara.GetGunReverseFov()) * 90.f / 90.f), Scale3DRate * 0.03f, Scale3DRate * 50.f);
			auto CamShake = chara.PopCamShake();
			if (CamShake.first > 0.f) {
				m_Camera3D.SetCamShake(CamShake.first, CamShake.second);
			}
		}
		// 影をセット
		auto* PostPassParts = Util::PostPassEffect::Instance();
		//PostPassParts->SetShadowFarChange();
		//
		{
			PostPassParts->SetScopeParam().m_IsActive = false;
			PostPassParts->SetScopeParam().m_Radius = false;
			PostPassParts->SetScopeParam().m_Zoom = 4.f;
			PostPassParts->SetScopeParam().m_Xpos = 0.f;
			PostPassParts->SetScopeParam().m_Ypos = static_cast<float>(kWindowHeight) - 0.f;
		}
		clsDx();
		printfDx("fps %5.2f\n", GetFPS());
	}
	void DrawBG() override {
		SetUseLighting(false);
		m_SkyBox.DrawModel();
		SetUseLighting(true);
	}
	void Draw() override {
		m_Map.DrawModel();
		chara.Draw();

		//

		//DrawLine(1280 / 2, 720 / 2, 1280 / 2, 720, GetColor(0, 255, 0));
	}
	void Dispose() override {
	}
};
