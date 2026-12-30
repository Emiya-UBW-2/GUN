#pragma once

#include "../Util/SceneBase.hpp"

#include "../Obj/Obj.h"
#include "../Obj/Chara.h"

#include "../Util/PostPass.hpp"

#include "GameBackGround.hpp"

class Game :public SceneBase {
	Chara* m_pChara{};
	BackGround backGround;
	int WaterCounter{};
	// カメラ・マウス・フレーム再生状態
	bool m_IsCameraRotating = false;
	float m_XRad = 0.f, m_YRad = 0.f;
public:
	Game() {}
	virtual ~Game() {}
public:
	void Load() override {
		m_pChara = ObjectPool::Instance()->AcquireOrCreate<Chara>(ObjectType::Chara, "data/Model/Main/model.mv1");
		//マップロード
		backGround.Load();
	}
	void StartUpdate() override {
		m_pChara->Init();
		Util::KeyParam::Instance()->SetFixedMouse(true);
		Util::KeyParam::Instance()->SetFixedMouse(false);

		Util::VECTOR3D LightVec = Util::VECTOR3D::vget(-0.3f, -0.5f, 0.3f).normalized();

		auto* PostPassParts = Util::PostPassEffect::Instance();
		PostPassParts->SetShadowScale(1.f);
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
		backGround.Update(m_Camera3D.GetCameraForDraw().GetCamPos());
		ObjectPool::Instance()->Update();

		++WaterCounter;
		if (m_pChara->model.GetMatrix().pos().y < 0.58f) {
			if ((WaterCounter % 30) == 0) {
				backGround.waveTex.AddWave(m_pChara->model.GetMatrix().pos(), 2.f, 1.f);
			}
		}

		//脚の位置の水面効果
		if (m_pChara->GetLFootOnGroundSwitchOn()) {
			backGround.waveTex.AddWave(m_pChara->GetBoneWorldMat(CharaBone::LeftLeg3).pos() + m_pChara->GetBoneWorldMat(CharaBone::LeftLeg3).zvec2() * (0.3f * Scale3DRate), 2.f, 1.f);
			backGround.waveTex.AddWave(m_pChara->GetBoneWorldMat(CharaBone::LeftLeg3).pos(), 1.f, 1.f);
		}
		if (m_pChara->GetRFootOnGroundSwitchOn()) {
			backGround.waveTex.AddWave(m_pChara->GetBoneWorldMat(CharaBone::RightLeg3).pos() + m_pChara->GetBoneWorldMat(CharaBone::RightLeg3).zvec2() * (0.3f * Scale3DRate), 2.f, 1.f);
			backGround.waveTex.AddWave(m_pChara->GetBoneWorldMat(CharaBone::RightLeg3).pos(), 1.f, 1.f);
		}

		if (GetRand(100) > 50) {
			backGround.waveTex.AddWave(Util::VECTOR3D::vget(Util::GetRandf(400.f), 0.f, -(300.f + Util::GetRandf(100.f))), 10.f, 0.25f);
		}
		//カメラ更新
		{
			Util::Matrix4x4 CamMat = m_pChara->GetCamMat();
			m_Camera3D.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			//m_Camera3D.SetCamPos(CamMat.pos() + Util::VECTOR3D::right() * (2.f * Scale3DRate), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			m_Camera3D.SetCamInfo(Util::deg2rad((90.f - m_pChara->GetGunReverseFov()) * 90.f / 90.f), Scale3DRate * 0.03f, Scale3DRate * 50.f);
			auto CamShake = m_pChara->PopCamShake();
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
		printfDx("ammo %d / %d\n", m_pChara->m_AmmoCount, m_pChara->GetAmmoLimit());
	}
	void DrawBG() override {
		backGround.DrawBG();
	}
	void Draw() override {
		ObjectPool::Instance()->Draw();
		backGround.Draw();
	}
	void DrawShadow() override {
		ObjectPool::Instance()->Draw();
		backGround.DrawShadow();
	}
	void DrawShadowRigid() override {
		backGround.DrawShadowRigid();
	}
	void Dispose() override {
		backGround.waveTex.Dispose();
		ObjectPool::Instance()->Sub(m_pChara);
		m_pChara = nullptr;
	}
};
