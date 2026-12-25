#pragma once

#include "../Util/SceneBase.hpp"

#include "../Util/Key.hpp"
#include "../Chara.h"

class Game :public SceneBase {
	Chara chara;
	std::array<Ammo, 4> ammo;
	Ammo emptyAmmo;
	float m_CurrentFrame = 0.f;
	bool m_IsPlaying = true;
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
		emptyAmmo.Load("data/Model/EmptyAmmo/model.pmx");
		//dat空のモーションデータのロード
		chara.LoadDat("data/anim/base");
		{
			//VMDからの再ベイクが必要な場合に使用する処理（現在はdatファイルから直接ロード）
			//chara.gun.LoadByVMD("data/Model/Mod870/model000.vmd");
			//chara.LoadByVMD("data/Rig/model_rig000.vmd");
			//リファレンスオブジェクトからベイクが必要な場合に使用する処理
			/*
			ReferenceChara referenceChara;
			referenceChara.Setup();
			//BakeFingerAnim(&chara, &referenceChara);
			//BakeUpperBodyMotion(&chara, &referenceChara);
			//BakeArmIk(&chara, &referenceChara);
			//*/
		}
		Draw::MV1::Load("data/Model/Map/model.pmx", &m_Map);
		m_Map.SetMaterialDrawAlphaTestAll(true, DX_CMP_GREATER, 128);
	}
	void StartUpdate() override {
		// ロードしたモーション名とキャラクター側のボーンインデックスを紐付け
		for (auto& track : chara.m_motionList.m_tracks) {
			track.targetId = chara.FindBoneIndexByName(track.name);
		}
	}
	void Update() override {
		{
			//FPS
			Util::Matrix4x4 CamMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad(0)) * chara.GetBoneWorldMat(CharaBone::RightEye);
			m_Camera3DInfo.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), Util::VECTOR3D::up());
			m_Camera3DInfo.SetCamInfo(Util::deg2rad(90), 12.5f * 0.07f, 12.5f * 50.f);
		}

		// 再生フレーム制御
		{
			if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Reset)) {
				m_CurrentFrame = 0.f;
			}
			if (m_IsPlaying) {
				m_CurrentFrame += 30.f / 60.f;
			}
			m_CurrentFrame = std::clamp(m_CurrentFrame, 0.f, static_cast<float>(chara.GetAnimTotalTime()));
		}

		//モデルに反映
		{
			// キャラクター更新
			chara.ApplyFrame(m_CurrentFrame);
			//弾の座標を渡す
			for (auto& a : ammo) {
				std::string Name = "AmmoMat" + std::to_string(&a - &ammo.front());
				a.model.SetMatrix(chara.m_motionList.GetOrCreate(Name)->Evaluate(m_CurrentFrame).GetLocalMatrix() * chara.gun.model.GetMatrix());
			}
			//薬莢のアニメは銃本体側の機能として用意
			{
				// 空薬莢は銃の中心基準でアニメーション再生
				emptyAmmo.model.SetAnim(0).SetTime(m_CurrentFrame);
				emptyAmmo.model.SetAnim(0).SetPer(1.f);
				emptyAmmo.model.FlipAnimAll();
				emptyAmmo.model.SetMatrix(chara.gun.model.GetMatrix());
			}
		}
	}
	void Draw() override {
		// 3Dモデル描画
		m_Map.DrawModel();
		for (const auto& a : ammo) { a.model.DrawModel(); }
		emptyAmmo.model.DrawModel();
		chara.gun.model.DrawModel();
		chara.model.DrawModel();
	}
	void Dispose() override {
	}
};
