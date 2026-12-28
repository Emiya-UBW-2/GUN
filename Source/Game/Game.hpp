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
	}
	void UpdateSub() override {
		// キャラクター更新
		chara.Update();
		//カメラ更新
		{
			//FPS
			Util::Matrix4x4 CamMat = chara.GetCamMat();
			m_Camera3D.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			m_Camera3D.SetCamInfo(Util::deg2rad(90), 12.5f * 0.03f, 12.5f * 50.f);

			//m_Camera3D.SetCamShake(1.f, 0.01f * 12.5f);

			if(false) {
				if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Cancel)) {
					m_IsCameraRotating = true;
				}
				if (Util::KeyParam::Instance()->GetMenuKeyRelease(Util::EnumMenu::Cancel)) {
					m_IsCameraRotating = false;
				}

				int mouseX = 0, mouseY = 0;
				DxLib::GetMousePoint(&mouseX, &mouseY);
				if (m_IsCameraRotating) {
					m_YRad += Util::deg2rad(mouseX - m_PrevMouseX);
					m_XRad = std::clamp(m_XRad + Util::deg2rad(mouseY - m_PrevMouseY), Util::deg2rad(-45.f), Util::deg2rad(45.f));
				}
				m_PrevMouseX = mouseX;
				m_PrevMouseY = mouseY;

				Util::Matrix4x4 cameraBaseMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), m_XRad) * Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), m_YRad);
				Util::VECTOR3D target = Util::VECTOR3D::vget(0, 15, 0);
				m_Camera3D.SetCamPos(target + Util::Matrix4x4::Vtrans(Util::VECTOR3D::vget(0, 0, -25), cameraBaseMat), target, Util::VECTOR3D::up());
				m_Camera3D.SetCamInfo(Util::deg2rad(45), 12.5f * 0.01f, 12.5f * 70.f);
			}
		}
	}
	void Draw() override {
		m_Map.DrawModel();
		chara.Draw();
		//
		clsDx();
		printfDx("fps %5.2f\n", GetFPS());

		DrawLine(1280 / 2, 0, 1280 / 2, 720, GetColor(0, 255, 0));
		DrawLine(0, 720 / 2, 1280, 720 / 2, GetColor(0, 255, 0));
	}
	void Dispose() override {
	}
};
