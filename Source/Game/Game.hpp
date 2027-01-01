#pragma once

#include "../Util/SceneBase.hpp"

#include "../Obj/ObjBase.h"
#include "../Obj/Chara/Chara.h"
#include "../Obj/BreakableObject.h"

#include "../Util/PostPass.hpp"
#include "../Util/EffekseerEffectHandle.hpp"

#include "GameBackGround.hpp"

class Game :public SceneBase {
	Util::EffectControl										m_Effect;
	Chara* m_pChara{};
	Util::Character chara;
	std::unique_ptr<BackGround> m_backGround;
	// カメラ・マウス・フレーム再生状態
	bool m_IsCameraRotating = false;
	float m_XRad = 0.f, m_YRad = 0.f;

	Util::VECTOR3D m_EffectPos;

	Util::GraphHandle decal;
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

		decal.Load("data/HitGround.png");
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

		chara.pos = m_pChara->model.GetMatrix().pos();
		chara.prevPos = chara.pos;

		Util::PostPassEffect::DecalParam param;
		param.pDecal = &decal;
		param.WorldMat = 
			Util::Matrix4x4::GetScale(Util::VECTOR3D::vget(0.1f, 0.1f, 1.0f) * Scale3DRate) *
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad(90.0f)) *
			Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0.0f, 0.0f, 0.0f));
		param.color = GetColorF(1.0f, 1.0f, 1.0f, 1.0f);
		PostPassParts->AddDecalParam(param);
	}
	void UpdateSub() override;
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
