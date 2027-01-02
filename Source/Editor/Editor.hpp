#pragma once

#include "EditorUI.hpp"

#include "../Util/SceneBase.hpp"

#include "../Util/Key.hpp"
#include "../Obj/Gun.h"

static const char* BaseAnimPath = "data/anim/gunpunch";

class Editor :public SceneBase {
	MorphEditorUI editorUi;

	Chara* m_pChara{};
	CharaMotion m_CharaMotion;

	// カメラ・マウス・フレーム再生状態
	bool m_IsCameraRotating = false;
	float m_XRad = 0.f, m_YRad = 0.f;
	float m_CurrentFrame = 0.f;
	bool m_IsPlaying = false;
public:
	const auto& GetCurrentFrame() const noexcept { return m_CurrentFrame; }
public:
	Editor() {}
	virtual ~Editor() {}
public:
	void Load() override {
		m_pChara = ObjectPool::Instance()->AcquireOrCreate<Chara>(ObjectType::Chara, "data/Model/Main/model.mv1");

		// datからのモーションデータのロード
		m_CharaMotion.LoadDat(BaseAnimPath, m_pChara);
	}
	void StartUpdate() override {
		m_pChara->InitEditor();
		editorUi.Init();
		Util::KeyParam::Instance()->SetFixedMouse(false);
	}
	void UpdateSub() override {
		// UI更新
		auto uiResult = editorUi.Update(m_CharaMotion, *m_pChara, m_CurrentFrame);
		if (uiResult.stopPlayback) {
			m_IsPlaying = false;
		}

		// カメラ更新（UI以外の場所で右ドラッグ開始した時のみ回転）
		{
			if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Wheel) && !uiResult.rightClickedOnUi) {
				m_IsCameraRotating = true;
			}
			if (Util::KeyParam::Instance()->GetMenuKeyRelease(Util::EnumMenu::Wheel)) {
				m_IsCameraRotating = false;
			}

			if (m_IsCameraRotating) {
				m_YRad += Util::deg2rad(Util::KeyParam::Instance()->GetMouseMoveX());
				m_XRad = std::clamp(m_XRad + Util::deg2rad(Util::KeyParam::Instance()->GetMouseMoveY()), Util::deg2rad(-45.f), Util::deg2rad(45.f));
			}

			Util::Matrix4x4 cameraBaseMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), m_XRad) * Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), m_YRad);
			Util::VECTOR3D target = Util::VECTOR3D::vget(0, 15, 0);
			m_Camera3D.SetCamPos(target + Util::Matrix4x4::Vtrans(Util::VECTOR3D::vget(0, 0, -25), cameraBaseMat), target, Util::VECTOR3D::up());
			m_Camera3D.SetCamInfo(Util::deg2rad(45), Scale3DRate * 0.01f, Scale3DRate * 70.f);
			//FPS
			/*
			Util::Matrix4x4 CamMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad(0)) * m_pChara->GetBoneWorldMat(CharaBone::RightEye);
			m_Camera3D.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), Util::VECTOR3D::up());
			m_Camera3D.SetCamInfo(Util::deg2rad(90), Scale3DRate * 0.01f, Scale3DRate * 70.f);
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
				m_CurrentFrame += 30.f * DeltaTime;
			}
			m_CurrentFrame = std::clamp(m_CurrentFrame, 0.f, static_cast<float>(m_CharaMotion.GetAnimTotalTime()));
		}

		//モデルに反映
		{
			// キャラクター更新
			m_pChara->Calc(m_CharaMotion, m_CurrentFrame, false);
		}
		ObjectPool::Instance()->Update();
	}
	void DrawBG() override {
		DrawBox(0, 0, kWindowWidth, kWindowHeight, GetColor(200, 255, 200), TRUE);
	}
	void Draw() override {
		ObjectPool::Instance()->Draw();
		ObjectPool::Instance()->DrawFront();
		// UI描画
		editorUi.Draw(m_CharaMotion, *m_pChara, GetCurrentFrame());
	}
	void DrawShadow() override {}
	void DrawShadowRigid() override {}
	void Dispose() override {
		m_CharaMotion.Save(BaseAnimPath);
		ObjectPool::Instance()->Sub(m_pChara);
		m_pChara = nullptr;
	}
};
