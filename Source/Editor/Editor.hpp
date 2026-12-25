#pragma once

#include "EditorUI.hpp"

#include "../Util/SceneBase.hpp"

#include "../Util/Key.hpp"

class Editor :public SceneBase {
	MorphEditorUI editorUi;

	Chara chara;
	CharaMotion m_CharaMotion;
	std::array<Ammo, 4> ammo;
	Ammo emptyAmmo;

	// カメラ・マウス・フレーム再生状態
	int m_PrevMouseX = 0, m_PrevMouseY = 0;
	bool m_IsCameraRotating = false;
	float m_XRad = 0.f, m_YRad = 0.f;
	float m_CurrentFrame = 0.f;
	bool m_IsPlaying = false;
public:
	const auto& GetCurrentFrame() const noexcept { return static_cast<float>(static_cast<int>(m_CurrentFrame)); }
public:
	Editor() {}
	virtual ~Editor() {}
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
		m_CharaMotion.LoadDat("data/anim/base");
		{
			//VMDからの再ベイクが必要な場合に使用する処理（現在はdatファイルから直接ロード）
			//m_CharaMotion.m_gunMotionList.LoadByVMD("data/Model/Mod870/model000.vmd");
			//m_CharaMotion.m_motionList.LoadByVMD("data/Rig/model_rig000.vmd");
			//リファレンスオブジェクトからベイクが必要な場合に使用する処理
			/*
			ReferenceChara referenceChara;
			referenceChara.Setup();
			//BakeFingerAnim(&m_CharaMotion, chara, &referenceChara);
			BakeUpperBodyMotion(&m_CharaMotion, chara, &referenceChara);
			BakeArmIk(&m_CharaMotion, chara, &referenceChara);
			//*/
		}
		// ロードしたモーション名とキャラクター側のボーンインデックスを紐付け
		for (auto& track : m_CharaMotion.m_motionList.m_tracks) {
			track.targetId = chara.FindBoneIndexByName(track.name);
		}
		for (auto& track : m_CharaMotion.m_gunMotionList.m_tracks) {
			track.targetId = chara.gun.FindBoneIndexByName(track.name);
		}
	}
	void StartUpdate() override {
		editorUi.Init();
		DxLib::GetMousePoint(&m_PrevMouseX, &m_PrevMouseY);
	}
	void Update() override {
		// UI更新
		auto uiResult = editorUi.Update(m_CharaMotion, m_CurrentFrame);
		if (uiResult.stopPlayback) {
			m_IsPlaying = false;
		}

		// カメラ更新（UI以外の場所で右ドラッグ開始した時のみ回転）
		{
			if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Cancel) && !uiResult.rightClickedOnUi) {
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
			m_Camera3DInfo.SetCamPos(target + Util::Matrix4x4::Vtrans(Util::VECTOR3D::vget(0, 0, -25), cameraBaseMat), target, Util::VECTOR3D::up());
			m_Camera3DInfo.SetCamInfo(Util::deg2rad(45), 12.5f * 0.01f, 12.5f * 70.f);
			//FPS
			//*
			Util::Matrix4x4 CamMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad(0)) * chara.GetBoneWorldMat(CharaBone::RightEye);
			m_Camera3DInfo.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), Util::VECTOR3D::up());
			m_Camera3DInfo.SetCamInfo(Util::deg2rad(90), 12.5f * 0.01f, 12.5f * 70.f);
			//*/
		}

		// 再生フレーム制御（Space: 再生/一時停止、A/D: 1フレーム送り、R: 0フレームへリセット）
		{
			// 再生フレーム制御（A/Dキー長押しでコマ送りできるように Repeat() を使用）
			if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Space)) {
				m_IsPlaying = !m_IsPlaying;
			}
			if (Util::KeyParam::Instance()->GetMenuKeyRepeat(Util::EnumMenu::LEFT)) {
				m_CurrentFrame -= 1.f;
				m_IsPlaying = false;
			}
			if (Util::KeyParam::Instance()->GetMenuKeyRepeat(Util::EnumMenu::RIGHT)) {
				m_CurrentFrame += 1.f;
				m_IsPlaying = false;
			}
			if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Reset)) {
				m_CurrentFrame = 0.f;
				m_IsPlaying = false;
			}
			if (m_IsPlaying) {
				m_CurrentFrame += 30.f / 60.f;
			}
			m_CurrentFrame = std::clamp(m_CurrentFrame, 0.f, static_cast<float>(m_CharaMotion.GetAnimTotalTime()));
		}

		//モデルに反映
		{
			// キャラクター更新
			chara.CalcADS(false);
			chara.ApplyFrame(m_CharaMotion, GetCurrentFrame());
			//弾の座標を渡す
			for (auto& a : ammo) {
				std::string Name = "AmmoMat" + std::to_string(&a - &ammo.front());
				a.model.SetMatrix(m_CharaMotion.m_motionList.GetNow(Name, GetCurrentFrame()).GetLocalMatrix() * chara.gun.model.GetMatrix());
			}
			//薬莢のアニメは銃本体側の機能として用意
			{
				// 空薬莢は銃の中心基準でアニメーション再生
				emptyAmmo.model.SetAnim(0).SetTime(GetCurrentFrame());
				emptyAmmo.model.SetAnim(0).SetPer(1.f);
				emptyAmmo.model.FlipAnimAll();
				emptyAmmo.model.SetMatrix(chara.gun.model.GetMatrix());
			}
		}
	}
	void Draw() override {
		// 3Dモデル描画
		{
			for (const auto& a : ammo) { a.model.DrawModel(); }
			emptyAmmo.model.DrawModel();
			chara.gun.model.DrawModel();
			chara.model.DrawModel();
		}
		// UI描画
		editorUi.Draw(m_CharaMotion, GetCurrentFrame());
	}
	void Dispose() override {
		// 終了時にアニメーション・モーションデータを保存
		m_CharaMotion.Save("data/anim/base");
		//m_CharaMotion.SaveRange("data/anim/div", 0, 100);
	}
};
