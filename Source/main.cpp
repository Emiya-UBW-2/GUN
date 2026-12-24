#define NOMINMAX
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <format>
#include "DxLib.h"
#include "Util/MV1.hpp"
#include "Chara.h"
#include "UI.h"

bool ReplaceVmdBoneName(const std::string& inputPath, const std::string& outputPath,
	const std::string& targetPrefix, const std::string& newName) {
	if (newName.size() > 14) {
		return false;
	}

	std::ifstream ifs(inputPath, std::ios::binary);
	if (!ifs) return false;

	std::vector<char> buffer((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
	ifs.close();

	// VMDヘッダ(30 + 20 = 50バイト)の直後にボーンフレーム数(4バイト)がある
	if (buffer.size() < 54) return false;

	uint32_t frameCount = 0;
	std::memcpy(&frameCount, &buffer[50], sizeof(uint32_t));

	size_t offset = 54;
	const size_t recordSize = 111;

	for (uint32_t i = 0; i < frameCount; ++i) {
		if (offset + recordSize > buffer.size()) break;

		// 先頭15バイトが targetPrefix で始まっているか判定
		if (std::strncmp(&buffer[offset], targetPrefix.c_str(), targetPrefix.size()) == 0) {
			// 15バイト領域を一度 0x00 でクリアしてから新しい名前をコピー
			std::memset(&buffer[offset], 0, 15);
			std::memcpy(&buffer[offset], newName.c_str(), newName.size());
		}
		offset += recordSize;
	}

	std::ofstream ofs(outputPath, std::ios::binary);
	if (!ofs) return false;
	ofs.write(buffer.data(), buffer.size());
	return true;
}
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Manager manager;
	ReferenceChara referenceChara;
	Chara chara;
	Gun gun;
	std::array<Ammo, 4> ammo; // リロード用の予備弾薬4発
	Ammo emptyAmmo;           // 排莢用の空薬莢


	//ReplaceVmdBoneName("data/Mod870/model000.vmd", "data/Mod870/model000.vmd","ポンプアクショ","ポンプアクショ");
	//ReplaceVmdBoneName("data/Mod870/model000.vmd", "data/Mod870/model000.vmd", "ローディングカ", "ローディングカ");
	// 各モデルおよびリグの初期化・ロード
	referenceChara.Setup();
	chara.Load("data/Main/model.pmx");
	gun.Load("data/Mod870/model.pmx");
	for (auto& a : ammo) {
		a.Load("data/Ammo/model.pmx");
	}
	emptyAmmo.Load("data/EmptyAmmo/model.pmx");

	/* VMDからの再ベイクが必要な場合に使用する処理（現在はdatファイルから直接ロード）
	chara.LoadByVMD("data/M500/model000.vmd");
	chara.LoadByVMD("data/Rig/model_rig000.vmd");
	//*/
	chara.m_animList.Load("data/anim.dat");
	chara.m_motionList.Load("data/motion.dat");
	//chara.BakeFingerAnim(&referenceChara); 
	//chara.BakeUpperBodyMotion(&referenceChara);
	chara.BakeArmIk(&referenceChara);

	// ロードしたモーション名とキャラクター側のボーンインデックスを紐付け
	for (auto& track : chara.m_motionList.m_tracks) {
		track.targetId = chara.FindBoneIndexByName(track.name);
	}

	MorphEditorUI editorUi;
	editorUi.Init();

	// カメラ・マウス・フレーム再生状態
	int prevMouseX = 0, prevMouseY = 0;
	DxLib::GetMousePoint(&prevMouseX, &prevMouseY);
	bool prevMouseLeft = false;
	bool prevMouseRight = false;
	bool isCameraRotating = false;
	float xrad = 0.f, yrad = 0.f;
	float currentFrame = 0.f;
	bool isPlaying = false;

	KeyInput keySpace(KEY_INPUT_SPACE);
	KeyInput keyA(KEY_INPUT_A);
	KeyInput keyD(KEY_INPUT_D);
	KeyInput keyB(KEY_INPUT_B);

	// 60FPSのメインループ上で30FPS基準のMMDアニメーションを進めるための比率
	constexpr float kAnimFpsRatio = 30.f / 60.f;

	manager.Start();

	while (DxLib::ProcessMessage() == 0) {
		manager.UpdateStart();
		for (int count = 0; count < manager.UpdateTickCount; ++count) {
			int mouseX = 0, mouseY = 0;
			DxLib::GetMousePoint(&mouseX, &mouseY);
			int mouseInput = DxLib::GetMouseInput();
			bool isLeftDown = (mouseInput & MOUSE_INPUT_LEFT) != 0;
			bool isLeftPress = isLeftDown && !prevMouseLeft;
			bool isRightDown = (mouseInput & MOUSE_INPUT_RIGHT) != 0;
			bool isRightPress = isRightDown && !prevMouseRight;
			prevMouseLeft = isLeftDown;
			prevMouseRight = isRightDown;

			// UI更新
			auto uiResult = editorUi.Update(mouseX, mouseY, isLeftDown, isLeftPress, isRightPress, chara, currentFrame);
			if (uiResult.stopPlayback) {
				isPlaying = false;
			}

			// カメラ更新（UI以外の場所で右ドラッグ開始した時のみ回転）
			{
				if (isRightPress && !uiResult.rightClickedOnUi) {
					isCameraRotating = true;
				}
				if (!isRightDown) {
					isCameraRotating = false;
				}
				if (isCameraRotating) {
					yrad += Util::deg2rad(mouseX - prevMouseX);
					xrad = std::clamp(xrad + Util::deg2rad(mouseY - prevMouseY), Util::deg2rad(-45.f), Util::deg2rad(45.f));
				}
				prevMouseX = mouseX;
				prevMouseY = mouseY;

				Util::Matrix4x4 cameraBaseMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), xrad) * Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), yrad);
				Util::VECTOR3D target = Util::VECTOR3D::vget(0, 15, 0);
				manager.SetScreen(target + Util::Matrix4x4::Vtrans(Util::VECTOR3D::vget(0, 0, -25), cameraBaseMat), target);

				/*
				Util::Matrix4x4 CamMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad(0)) * chara.GetBoneWorldMat(CharaBone::RightEye);
				manager.SetScreen(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()));
				DxLib::SetupCamera_Perspective(Util::deg2rad(90));						// カメラのタイプを正射影タイプにセット、描画範囲も指定
				//*/
			}

			// 再生フレーム制御（Space: 再生/一時停止、A/D: 1フレーム送り、B: 0フレームへリセット）
			{
				keySpace.Update();
				keyA.Update();
				keyD.Update();
				keyB.Update();

				// 再生フレーム制御（A/Dキー長押しでコマ送りできるように Repeat() を使用）
				if (keySpace.Press()) {
					isPlaying = !isPlaying;
				}
				if (keyA.Repeat()) {
					currentFrame -= 1.f;
					isPlaying = false;
				}
				if (keyD.Repeat()) {
					currentFrame += 1.f;
					isPlaying = false;
				}
				if (keyB.Press()) {
					currentFrame = 0.f;
					isPlaying = false;
				}
				if (isPlaying) {
					currentFrame += kAnimFpsRatio;
				}
				currentFrame = std::clamp(currentFrame, 0.f, static_cast<float>(chara.GetAnimTotalTime()));
			}

			// リグキャラクターの姿勢を更新（外部親や銃基準位置の取得用）
			referenceChara.UpdatePose(currentFrame);

			// 銃・弾薬の更新
			{
				gun.model.SetAnim(0).SetTime(currentFrame);
				gun.model.SetAnim(0).SetPer(1.f);
				gun.model.FlipAnimAll();
				// 手持ち位置(CalcGunBaseMat)と胸元スリング位置(GetSlingMat)をウェイトで補間
				gun.model.SetMatrix(Util::Lerp(
					referenceChara.CalcGunBaseMat(),
					chara.GetSlingMat(),
					chara.m_animList.GetOrCreate("Sling")->Evaluate(currentFrame).GetWeight()
				));

				// 弾薬の親候補となる各ボーンのワールド行列を取得
				const auto rightP = referenceChara.GetBoneWorldMat(CharaBone::RightP);
				const auto leftP = referenceChara.GetBoneWorldMat(CharaBone::LeftP);
				const auto upperBody = referenceChara.GetBoneWorldMat(CharaBone::UpperBody);
				const auto gunCenter = gun.GetBoneWorldMat(GunBone::Center);

				// 弾薬0～3を「弾帯(上半身) -> 手(外部親) -> 銃本体」の順で多段階補間して配置
				Util::Matrix4x4 leftHandToGunMat{};
				Util::Matrix4x4 rightHandToGunMat{};
				Util::Matrix4x4 bodyToGunMat{};
				{
					rightHandToGunMat = Util::Lerp(rightP, gunCenter, chara.m_animList.GetOrCreate("Ammo0_0")->Evaluate(currentFrame).GetWeight());
					bodyToGunMat = Util::Lerp(upperBody, rightHandToGunMat, chara.m_animList.GetOrCreate("Ammo0_1")->Evaluate(currentFrame).GetWeight());
					leftHandToGunMat = Util::Lerp(leftP, bodyToGunMat, chara.m_animList.GetOrCreate("Ammo0_2")->Evaluate(currentFrame).GetWeight());
					ammo.at(0).model.SetAnim(0).SetTime(currentFrame);
					ammo.at(0).model.SetAnim(0).SetPer(1.f);
					ammo.at(0).model.FlipAnimAll();
					ammo.at(0).model.SetMatrix(leftHandToGunMat);
				}
				{
					leftHandToGunMat = Util::Lerp(leftP, gunCenter, chara.m_animList.GetOrCreate("Ammo1_0")->Evaluate(currentFrame).GetWeight());
					bodyToGunMat = Util::Lerp(upperBody, leftHandToGunMat, chara.m_animList.GetOrCreate("Ammo1_1")->Evaluate(currentFrame).GetWeight());
					ammo.at(1).model.SetAnim(1).SetTime(currentFrame);
					ammo.at(1).model.SetAnim(1).SetPer(1.f);
					ammo.at(1).model.FlipAnimAll();
					ammo.at(1).model.SetMatrix(bodyToGunMat);
				}
				{
					leftHandToGunMat = Util::Lerp(leftP, gunCenter, chara.m_animList.GetOrCreate("Ammo2_0")->Evaluate(currentFrame).GetWeight());
					bodyToGunMat = Util::Lerp(upperBody, leftHandToGunMat, chara.m_animList.GetOrCreate("Ammo2_1")->Evaluate(currentFrame).GetWeight());
					ammo.at(2).model.SetAnim(2).SetTime(currentFrame);
					ammo.at(2).model.SetAnim(2).SetPer(1.f);
					ammo.at(2).model.FlipAnimAll();
					ammo.at(2).model.SetMatrix(bodyToGunMat);
				}
				{
					leftHandToGunMat = Util::Lerp(leftP, gunCenter, chara.m_animList.GetOrCreate("Ammo3_0")->Evaluate(currentFrame).GetWeight());
					bodyToGunMat = Util::Lerp(upperBody, leftHandToGunMat, chara.m_animList.GetOrCreate("Ammo3_1")->Evaluate(currentFrame).GetWeight());
					ammo.at(3).model.SetAnim(3).SetTime(currentFrame);
					ammo.at(3).model.SetAnim(3).SetPer(1.f);
					ammo.at(3).model.FlipAnimAll();
					ammo.at(3).model.SetMatrix(bodyToGunMat);
				}

				// 空薬莢は銃の中心基準でアニメーション再生
				emptyAmmo.model.SetAnim(0).SetTime(currentFrame);
				emptyAmmo.model.SetAnim(0).SetPer(1.f);
				emptyAmmo.model.FlipAnimAll();
				emptyAmmo.model.SetMatrix(gunCenter);
			}

			// キャラクター更新（ベースポーズ適用後、両腕IKターゲットを自由軌道と銃グリップ間で補間）
			{
				chara.model.SetAnim(Chara::kBaseAnimIndex).SetPer(1.f);
				chara.model.FlipAnimAll();
				chara.SetRightArmMat(Util::Lerp(
					chara.m_motionList.GetOrCreate("RIGHTARM")->Evaluate(currentFrame).GetLocalMatrix(),
					gun.CalcRightHandGripMat(),
					chara.m_animList.GetOrCreate("RightGun")->Evaluate(currentFrame).GetWeight()
				));
				chara.SetLeftArmMat(Util::Lerp(
					chara.m_motionList.GetOrCreate("LEFTARM")->Evaluate(currentFrame).GetLocalMatrix(),
					gun.CalcLeftHandGripMat(),
					chara.m_animList.GetOrCreate("LeftGun")->Evaluate(currentFrame).GetWeight()
				));
				chara.ApplyFrame(currentFrame);
			}

			// 3Dモデル描画
			{
				chara.model.DrawModel();
				for (const auto& a : ammo) a.model.DrawModel();
				emptyAmmo.model.DrawModel();
				gun.model.DrawModel();
			}

			// UI描画
			editorUi.Draw(chara, currentFrame);
		}
		manager.Flip();
	}

	// 終了時にアニメーション・モーションデータを保存
	chara.m_animList.Save("data/anim.dat");
	chara.m_motionList.Save("data/motion.dat");
	return 0;
}
