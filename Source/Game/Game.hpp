#pragma once

#include "../Util/SceneBase.hpp"

#include "../Obj/ObjBase.h"
#include "../Obj/Chara/Chara.h"

#include "../Util/PostPass.hpp"
#include "../Util/EffekseerEffectHandle.hpp"

#include "GameBackGround.hpp"

class Game :public SceneBase {
	Util::EffectControl										m_Effect;
	Chara* m_pChara{};
	std::unique_ptr<BackGround> m_backGround;
	// カメラ・マウス・フレーム再生状態
	bool m_IsCameraRotating = false;
	float m_XRad = 0.f, m_YRad = 0.f;

	Util::VECTOR3D m_EffectPos;
public:
	Game() {}
	virtual ~Game() {}
public:
	void Load() override {
		m_pChara = ObjectPool::Instance()->AcquireOrCreate<Chara>(ObjectType::Chara, "data/Model/Main/model.mv1");
		//マップロード
		m_backGround = std::make_unique<BackGround>();
		m_backGround->Load();

		m_pChara->SetBackGround(m_backGround.get());
		m_pChara->SetEffectControl(&m_Effect);
	}
	void StartUpdate() override {
		m_Effect.Init();				//
		m_pChara->Init();
		Util::KeyParam::Instance()->SetFixedMouse(true);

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
		Util::KeyParam::Instance()->SetFixedMouse(DxLib::GetWindowActiveFlag());

		m_backGround->Update(m_Camera3D.GetCameraForDraw().GetCamPos());
		ObjectPool::Instance()->Update();
		//カメラ更新
		{
			Util::Matrix4x4 CamMat = m_pChara->GetCamMat();
			m_Camera3D.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			//m_Camera3D.SetCamPos(CamMat.pos() - Util::VECTOR3D::right() * (2.f * Scale3DRate), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			m_Camera3D.SetCamInfo(Util::deg2rad((90.f - m_pChara->GetGunReverseFov()) * 120.f / 90.f), Scale3DRate * 0.03f, Scale3DRate * 50.f);
			auto CamShake = m_pChara->PopCamShake();
			if (CamShake.first > 0.f) {
				m_Camera3D.SetCamShake(CamShake.first, CamShake.second);
			}
		}
		{
			if (true) {
				if (!m_Effect.IsPlayLoopEffect((Util::EffectControl::EffectID)Effect::ef_dust)) {
					this->m_EffectPos = m_Camera3D.GetCameraForDraw().GetCamPos();
					m_Effect.SetLoop((Util::EffectControl::EffectID)Effect::ef_dust, this->m_EffectPos);
				}
				else {
					Util::Easing(&this->m_EffectPos, m_Camera3D.GetCameraForDraw().GetCamPos(), 0.95f);
					m_Effect.Update_LoopEffect((Util::EffectControl::EffectID)Effect::ef_dust, this->m_EffectPos, Util::VECTOR3D::forward(), 0.5f);
					m_Effect.SetEffectColor((Util::EffectControl::EffectID)Effect::ef_dust, 255, 255, 255, 255);
				}
			}
			else {
				if (m_Effect.IsPlayLoopEffect((Util::EffectControl::EffectID)Effect::ef_dust)) {
					m_Effect.StopEffect((Util::EffectControl::EffectID)Effect::ef_dust);
				}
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
		m_Effect.Update();				//

		clsDx();
		printfDx("fps %5.2f\n", GetFPS());
		printfDx("ammo %d / %d\n", m_pChara->m_AmmoCount, m_pChara->GetAmmoLimit());
	}
	void DrawBG() override {
		m_backGround->DrawBG();
	}
	void Draw() override {
		ObjectPool::Instance()->Draw();
		m_backGround->Draw();
		ObjectPool::Instance()->DrawFront();
	}
	void DrawShadow() override {
		ObjectPool::Instance()->Draw();
		m_backGround->DrawShadow();
		DxLib::SetDrawAlphaTest(DX_CMP_GREATER, 254);
		ObjectPool::Instance()->DrawFront();
		DxLib::SetDrawAlphaTest(-1, 0);
	}
	void DrawShadowRigid() override {
		m_backGround->DrawShadowRigid();
	}
	void Dispose() override {
		m_Effect.Dispose();
		m_backGround->waveTex.Dispose();
		ObjectPool::Instance()->Sub(m_pChara);
		m_pChara = nullptr;
	}
};
