#pragma once

#include "../Util/SceneBase.hpp"

#include "../Obj/Obj.h"
#include "../Obj/Chara.h"

class Game :public SceneBase {
	Chara chara;
	Draw::MV1 m_Map;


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
		Draw::MV1::Load("data/Model/Map/model.pmx", &m_Map);
		m_Map.SetMaterialDrawAlphaTestAll(true, DX_CMP_GREATER, 128);
	}
	void StartUpdate() override {
		chara.Init();
		Util::KeyParam::Instance()->SetFixedMouse(true);
	}
	void UpdateSub() override {
		// キャラクター更新
		chara.Update();
		//カメラ更新
		{
			Util::Matrix4x4 CamMat = chara.GetCamMat();
			m_Camera3D.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			m_Camera3D.SetCamInfo(Util::deg2rad((90.f - chara.GetGunReverseFov()) * 90.f / 90.f), 12.5f * 0.03f, 12.5f * 50.f);
			auto CamShake = chara.PopCamShake();
			if (CamShake.first > 0.f) {
				m_Camera3D.SetCamShake(CamShake.first, CamShake.second);
			}
		}
	}
	void Draw() override {
		m_Map.DrawModel();
		chara.Draw();
		//
		clsDx();
		printfDx("fps %5.2f\n", GetFPS());

		DrawLine(1280 / 2, 720 / 2, 1280 / 2, 720, GetColor(0, 255, 0));
	}
	void Dispose() override {
	}
};
