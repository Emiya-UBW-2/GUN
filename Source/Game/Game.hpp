#pragma once

#include "../Util/SceneBase.hpp"

#include "../Obj/Obj.h"
#include "../Obj/Chara.h"

class Game :public SceneBase {
	Chara chara;
	Draw::MV1 m_Map;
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
	}
	void Update() override {
		{
			//FPS
			Util::Matrix4x4 CamMat = chara.GetCamMat();
			m_Camera3DInfo.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), Util::VECTOR3D::up());
			m_Camera3DInfo.SetCamInfo(Util::deg2rad(90), 12.5f * 0.03f, 12.5f * 50.f);
		}

		// キャラクター更新
		chara.Update();
	}
	void Draw() override {
		m_Map.DrawModel();
		chara.Draw();
		//
		clsDx();
		printfDx("fps %5.2f\n", GetFPS());
	}
	void Dispose() override {
	}
};
