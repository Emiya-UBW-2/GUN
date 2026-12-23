#define NOMINMAX
#include <string>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <filesystem>
#include "DxLib.h"

#include "MV1.hpp"
#include "Chara.h"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Manager manager;

	ReferenceChara referenceChara;
	Chara chara;
	Gun gun;
	std::array<Ammo,4> ammo;
	Ammo emptyAmmo;

	referenceChara.Load("data/Rig/model_rig.pmx");
	chara.Load("data/Main/model.pmx");
	gun.Load("data/Mod870/model.pmx");
	ammo.at(0).Load("data/Ammo/model.pmx");
	ammo.at(1).Load("data/Ammo/model.pmx");
	ammo.at(2).Load("data/Ammo/model.pmx");
	ammo.at(3).Load("data/Ammo/model.pmx");
	emptyAmmo.Load("data/EmptyAmmo/model.pmx");

	//chara.anim.Load("data/M500/model000.vmd");
	//chara.anim.Load("data/Rig/model_rig000.vmd");
	//chara.anim.Perse();

	Animation::LoadMorph("data/morph.dat", &chara.anim.morphP);
	Animation::LoadMorph("data/anim.dat", &chara.anim.armAnimP);
	Animation::LoadMotion("data/motion.dat", &chara.anim.motionP);
	//指からモーフ値を取る
	//chara.MakeFinger(&referenceChara);
	//アニメーションを保存する
	//chara.MakeAnim(&referenceChara);
	//アニメーションを保存する
	//chara.MakeArmAnim(&referenceChara);
	//最適化
	Animation::OptimizeMorph(&chara.anim.morphP);
	Animation::OptimizeMorph(&chara.anim.armAnimP);
	Animation::OptimizeMotion(&chara.anim.motionP);
	//todo:アニメID割り出し処理
	{
		for (auto& mp : chara.anim.armAnimP) {
			int ID = -1;
			for (const auto& finger : fingerList) {
				const int startIdx = static_cast<int>(finger.startFrame);
				std::string nameStr = referenceChara.model.GetFrameName(referenceChara.m_Frames.at(startIdx).FrameID);
				if (nameStr == mp.Name) {
					ID = finger.animIndex;
					break;
				}
			}
			mp.id = ID;
		}
		for (auto& mp : chara.anim.motionP) {
			int ID = -1;
			for (int loop = 0; loop < chara.model.GetFrameNum(); ++loop) {
				std::string FrameName = chara.model.GetFrameName(loop);
				if (FrameName == mp.Name) {
					ID = loop;
					break;
				}
			}
			if (ID == -1) { continue; }
			for (auto& f : chara.m_Frames) {
				if (f.FrameID == ID) {
					mp.id = static_cast<int>(&f - &chara.m_Frames.front());
					break;
				}
			}
		}
	}

	int UIFont = CreateFontToHandle("MSゴシック", 16, 10, DX_FONTTYPE_EDGE);

	int PrevMX, PrevMY;
	DxLib::GetMousePoint(&PrevMX, &PrevMY);
	float xrad = 0.f, yrad = 0.f;

	float Frame = 0.f;
	bool PrevLPress = false;
	bool PrevRPress = false;
	bool PrevSpacePress = false;

	bool Play = false;

	manager.Start();
	while (DxLib::ProcessMessage() == 0) {
		manager.UpdateStart();
		for (int count = 0; count < manager.UpdateTickCount; ++count) {
			{
				int MouseX, MouseY;
				DxLib::GetMousePoint(&MouseX, &MouseY);
				yrad += Util::deg2rad(MouseX - PrevMX);
				xrad += Util::deg2rad(MouseY - PrevMY);
				PrevMX = MouseX;
				PrevMY = MouseY;
				xrad = std::clamp(xrad, Util::deg2rad(-45.f), Util::deg2rad(45.f));
			}
			Util::Matrix4x4 CamMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), xrad) * Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), yrad);
			manager.SetScreen(Util::VECTOR3D::vget(0, 10, 0) + Util::Matrix4x4::Vtrans(Util::VECTOR3D::vget(0, 0, -20), CamMat), Util::VECTOR3D::vget(0, 10, 0));
			//*
			CamMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad(-40)) * chara.GetFrameWorldMat(CharaFrame::RightEye);
			manager.SetScreen(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()));
			DxLib::SetupCamera_Perspective(Util::deg2rad(90));						// カメラのタイプを正射影タイプにセット、描画範囲も指定
			//*/
			//操作
			{
				bool SpacePress = (DxLib::CheckHitKey(KEY_INPUT_SPACE) != 0);
				bool SpaceTrigger = SpacePress && !PrevSpacePress;
				PrevSpacePress = SpacePress;

				bool LPress = (DxLib::CheckHitKey(KEY_INPUT_A) != 0);
				bool LTrigger = LPress && !PrevLPress;
				PrevLPress = LPress;

				bool RPress = (DxLib::CheckHitKey(KEY_INPUT_D) != 0);
				bool RTrigger = RPress && !PrevRPress;
				PrevRPress = RPress;

				if (SpaceTrigger) {
					Play ^= 1;
				}

				if (Play) {
					Frame = std::clamp(Frame + 30.f / 60.f, 0.f, static_cast<float>(chara.anim.GetAnimTotalTime()));
				}
				else {
					if (LTrigger) {
						Frame = std::clamp(Frame - 1.f, 0.f, static_cast<float>(chara.anim.GetAnimTotalTime()));
					}
					if (RTrigger) {
						Frame = std::clamp(Frame + 1.f, 0.f, static_cast<float>(chara.anim.GetAnimTotalTime()));
					}
				}
				if (DxLib::CheckHitKey(KEY_INPUT_B) != 0) {
					Frame = 0.f;
				}
			}
			//リファレンス基をセットアップ
			referenceChara.ReferenceSetup(Frame, &chara.anim);
			//todo::腕アニメと銃アニメを保存する
			{
				//銃
				gun.model.SetAnim(0).SetTime(Frame);
				gun.model.SetAnim(0).SetPer(1.f);
				gun.model.FlipAnimAll();
				gun.model.SetFrameLocalMatrix(1, Util::Matrix4x4::identity());
				gun.model.SetMatrix(Util::Lerp(
					referenceChara.GetGunBaseMat(),
					chara.GetSlingMat(),
					0.f//todo//chara.anim.GetArmAnimP("Sling")->GetNow(Frame).weight
				));
				//
				Util::Matrix4x4 Nest1{};
				Util::Matrix4x4 Nest2{};
				Util::Matrix4x4 Nest3{};
				{
					Nest1 = Util::Lerp(
						referenceChara.GetFrameWorldMat(CharaFrame::RightP),
						gun.GetFrameWorldMat(GunFrame::Center),
						chara.anim.GetArmAnimP("Ammo0_0")->GetNow(Frame).weight
					);
					Nest2 = Util::Lerp(
						referenceChara.GetFrameWorldMat(CharaFrame::UpperBody),
						Nest1,
						chara.anim.GetArmAnimP("Ammo0_1")->GetNow(Frame).weight
					);
					Nest3 = Util::Lerp(
						referenceChara.GetFrameWorldMat(CharaFrame::LeftP),
						Nest2,
						chara.anim.GetArmAnimP("Ammo0_2")->GetNow(Frame).weight
					);
					ammo.at(0).model.SetAnim(0).SetTime(Frame);
					ammo.at(0).model.SetAnim(0).SetPer(1.f);
					ammo.at(0).model.FlipAnimAll();
					ammo.at(0).model.SetMatrix(Nest3);
				}
				{
					Nest1 = Util::Lerp(
						referenceChara.GetFrameWorldMat(CharaFrame::LeftP),
						gun.GetFrameWorldMat(GunFrame::Center),
						chara.anim.GetArmAnimP("Ammo1_0")->GetNow(Frame).weight
					);
					Nest2 = Util::Lerp(
						referenceChara.GetFrameWorldMat(CharaFrame::UpperBody),
						Nest1,
						chara.anim.GetArmAnimP("Ammo1_1")->GetNow(Frame).weight
					);

					ammo.at(1).model.SetAnim(1).SetTime(Frame);
					ammo.at(1).model.SetAnim(1).SetPer(1.f);
					ammo.at(1).model.FlipAnimAll();
					ammo.at(1).model.SetMatrix(Nest2);
				}
				{
					Nest1 = Util::Lerp(
						referenceChara.GetFrameWorldMat(CharaFrame::LeftP),
						gun.GetFrameWorldMat(GunFrame::Center),
						chara.anim.GetArmAnimP("Ammo2_0")->GetNow(Frame).weight
					);
					Nest2 = Util::Lerp(
						referenceChara.GetFrameWorldMat(CharaFrame::UpperBody),
						Nest1,
						chara.anim.GetArmAnimP("Ammo2_1")->GetNow(Frame).weight
					);

					ammo.at(2).model.SetAnim(2).SetTime(Frame);
					ammo.at(2).model.SetAnim(2).SetPer(1.f);
					ammo.at(2).model.FlipAnimAll();
					ammo.at(2).model.SetMatrix(Nest2);
				}
				{
					Nest1 = Util::Lerp(
						referenceChara.GetFrameWorldMat(CharaFrame::LeftP),
						gun.GetFrameWorldMat(GunFrame::Center),
						chara.anim.GetArmAnimP("Ammo3_0")->GetNow(Frame).weight
					);
					Nest2 = Util::Lerp(
						referenceChara.GetFrameWorldMat(CharaFrame::UpperBody),
						Nest1,
						chara.anim.GetArmAnimP("Ammo3_1")->GetNow(Frame).weight
					);

					ammo.at(3).model.SetAnim(3).SetTime(Frame);
					ammo.at(3).model.SetAnim(3).SetPer(1.f);
					ammo.at(3).model.FlipAnimAll();
					ammo.at(3).model.SetMatrix(Nest2);
				}

				emptyAmmo.model.SetAnim(0).SetTime(Frame);
				emptyAmmo.model.SetAnim(0).SetPer(1.f);
				emptyAmmo.model.FlipAnimAll();
				emptyAmmo.model.SetMatrix(
					gun.GetFrameWorldMat(GunFrame::Center)
				);
				//持ち主
				chara.model.SetAnim(13).SetPer(1.f);
				chara.model.FlipAnimAll();
				chara.SetRightArmMat(Util::Lerp(
					chara.anim.GetMotionP("RIGHTARM")->GetNow(Frame).LocalMatrix,
					gun.GetBaseRightHandMat(),
					chara.anim.GetArmAnimP("RightGun")->GetNow(Frame).weight
				));
				chara.SetLeftArmMat(Util::Lerp(
					chara.anim.GetMotionP("LEFTARM")->GetNow(Frame).LocalMatrix,
					gun.GetBaseLeftHandMat(),
					chara.anim.GetArmAnimP("LeftGun")->GetNow(Frame).weight
				));
			}
			//Referenceアニメ反映
			for (auto& mp : chara.anim.motionP) {
				if (mp.id == -1) { continue; }
				chara.model.ResetFrameUserLocalMatrix(chara.m_Frames.at(mp.id).FrameID);
				chara.model.SetFrameLocalMatrix(
					chara.m_Frames.at(mp.id).FrameID,
					mp.GetNow(Frame).LocalMatrix * 
					chara.model.GetFrameLocalMatrix(chara.m_Frames.at(mp.id).FrameID)
				);
			}
			//指アニメ反映
			for (auto& mp : chara.anim.armAnimP) {
				if (mp.id == -1) { continue; }
				chara.model.SetAnim(mp.id).SetPer(mp.GetNow(Frame).weight);
			}
			chara.model.FlipAnimAll();
			//
			//gun.model.SetOpacityRate(0.25f);
			//
			chara.model.DrawModel();
			for (int loop = 0; loop < 4; ++loop) {
				ammo.at(loop).model.DrawModel();
			}
			emptyAmmo.model.DrawModel();
			gun.model.DrawModel();
			//UI
			int counter = 0;
			DxLib::DrawFormatStringToHandle(0, 18 * counter, GetColor(255, 255, 255), UIFont, "%5.2f fps", DxLib::GetFPS()); ++counter;
			DxLib::DrawFormatStringToHandle(0, 18 * counter, GetColor(255, 255, 255), UIFont, "%d/%d frame(%5.2f s)", static_cast<int>(Frame), chara.anim.GetAnimTotalTime(), Frame / 30.f); ++counter;
		}
		manager.Flip();
	}
	//セーブ
	Animation::SaveMorph("data/anim.dat", &chara.anim.armAnimP);
	Animation::SaveMorph("data/morph.dat", &chara.anim.morphP);
	Animation::SaveMotion("data/motion.dat", &chara.anim.motionP);
	return 0;
}
