#pragma once

#include "../Util/SceneBase.hpp"

#include "../Util/Key.hpp"
#include "../Chara.h"

#include "Event.hpp"


class Game :public SceneBase {
	std::unique_ptr<EventManager> eventManager;

	Chara chara;
	std::array<Ammo, 4> ammo;
	std::array<Util::Matrix4x4, 4> m_ammoEasingMat;
	Draw::MV1 m_Map;
public:
	Game() {}
	virtual ~Game() {}
public:
	void Load() override {
		// 各モデルおよびリグの初期化・ロード
		chara.Load("data/Model/Main/model.pmx");
		chara.gun.Load("data/Model/Mod870/model.pmx");
		for (auto& a : ammo) {
			a.Load("data/Model/Ammo/model.pmx");
		}
		//マップロード
		Draw::MV1::Load("data/Model/Map/model.pmx", &m_Map);
		m_Map.SetMaterialDrawAlphaTestAll(true, DX_CMP_GREATER, 128);
		//
		eventManager = std::make_unique<EventManager>(chara);
	}
	void StartUpdate() override {
		eventManager->SetCharaMotion(CharaAnim::Ready);
	}
	void Update() override {
		{
			//FPS
			Util::Matrix4x4 CamMat = chara.GetCamMat();
			m_Camera3DInfo.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), Util::VECTOR3D::up());
			m_Camera3DInfo.SetCamInfo(Util::deg2rad(90), 12.5f * 0.03f, 12.5f * 50.f);
		}

		if (eventManager->GetNowEvent()) {
			eventManager->Update();
			//モデルに反映
			{
				// キャラクター更新
				chara.CalcADS(eventManager->GetNowEvent()->GetAnimType() == CharaAnim::ADS);
				chara.ApplyFrame(eventManager->GetNowEvent()->GetCharaMotion(), eventManager->GetCurrentFrame());
				//弾の座標を渡す
				for (auto& a : ammo) {
					std::string Name = "AmmoMat" + std::to_string(&a - &ammo.front());
					auto& easing = m_ammoEasingMat.at(&a - &ammo.front());
					Util::Easing(&easing, eventManager->GetNowEvent()->GetCharaMotion().m_motionList.GetNow(Name, eventManager->GetCurrentFrame()).GetLocalMatrix(), 0.75f);
					a.model.SetMatrix(easing * chara.gun.model.GetMatrix());
				}
			}
		}
	}
	void Draw() override {
		// 3Dモデル描画
		m_Map.DrawModel();
		for (const auto& a : ammo) { a.model.DrawModel(); }
		chara.gun.model.DrawModel();
		chara.model.DrawModel();

		clsDx();
		printfDx("fps %5.2f\n", GetFPS());
	}
	void Dispose() override {
	}
};
