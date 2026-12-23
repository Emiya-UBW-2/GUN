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

	Chara chara;
	chara.Load();

	Animation anim;
	anim.Load("data/model_rig000.vmd");
	anim.Perse(chara.modelRig);

	{
		std::ofstream out("out.dat");
		for (auto& mp : anim.motionP) {
			//break;

			bool IsHit = true;
			for (auto& mpa : mp.motion) {
				if (!(std::abs(mpa.Matrix.pos().x) < 0.001f && std::abs(mpa.Matrix.pos().y) < 0.001f && std::abs(mpa.Matrix.pos().z) < 0.001f)) {
					IsHit = false;
					break;
				}
				if (IsMatrixRotationOverThreshold(mpa.Matrix.rotation().get(), Util::deg2rad(1))) {
					IsHit = false;
					break;
				}
			}
			if (IsHit) { continue; }

			for (auto& mpa : mp.motion) {
				std::string Mes;
				Mes += std::string(mp.Name).substr(0, 14);
				Mes += ":   ";
				Mes += std::to_string(mpa.frameNo);
				Mes += ":   ";
				Mes += std::to_string(mpa.Matrix.pos().x);
				Mes += ",";
				Mes += std::to_string(mpa.Matrix.pos().y);
				Mes += ",";
				Mes += std::to_string(mpa.Matrix.pos().z);
				Mes += ":   ";
				Mes += std::to_string(mpa.Matrix.rotation().get().m[0][0]);
				Mes += ",";
				Mes += std::to_string(mpa.Matrix.rotation().get().m[1][1]);
				Mes += ",";
				Mes += std::to_string(mpa.Matrix.rotation().get().m[2][2]);
				out << Mes << "\n";
			}
			out << "\n";
		}
		for (auto& mp : anim.morphP) {
			bool IsHit = true;
			for (int loop = 0; loop < mp.morph.size(); ++loop) {
				auto& mps = mp.morph.at(loop);
				auto* pStartFrame = &mp.morph.at((loop) % mp.morph.size());
				auto* pEndFrame = &mp.morph.at((1 + loop) % mp.morph.size());

				if (pStartFrame->weight != 0.f) {
					IsHit = false;
					break;
				}
				continue;

				if (std::abs(pStartFrame->weight - pEndFrame->weight) > 0.f || pStartFrame->weight > 0.f) {
					IsHit = false;
					break;
				}
			}
			if (IsHit) { continue; }

			for (auto& mpa : mp.morph) {
				std::string Mes;
				Mes += std::string(mp.Name).substr(0, 14);
				Mes += ":   ";
				Mes += std::to_string(mpa.frameNo);
				Mes += ":   ";
				Mes += std::to_string(mpa.weight);
				out << Mes << "\n";
			}
			out << "\n";
		}
	}

	{
		std::ifstream in("data/anim.dat");
		if (in.is_open()) {
			anim.armAnimP.clear();
			std::string line;
			MorphAnim* pMorphP = nullptr;

			while (std::getline(in, line)) {
				// 改行コード(\r)が残っている場合の対策
				if (!line.empty() && line.back() == '\r') {
					line.pop_back();
				}

				// 空行はモーフの区切りなので、現在のポインタをリセットして次の行へ
				if (line.empty()) {
					pMorphP = nullptr;
					continue;
				}

				// ':' の位置を検索して文字列を分割
				size_t pos1 = line.find(':');
				size_t pos2 = line.find(':', pos1 + 1);

				if (pos1 != std::string::npos && pos2 != std::string::npos) {
					std::string nameStr = line.substr(0, pos1);
					std::string frameStr = line.substr(pos1 + 1, pos2 - pos1 - 1);
					std::string weightStr = line.substr(pos2 + 1);

					// 新しいモーフの開始、または名前が変わった場合に要素を追加
					if (pMorphP == nullptr || pMorphP->Name != nameStr) {
						anim.armAnimP.emplace_back();
						pMorphP = &anim.armAnimP.back();
						pMorphP->Name = nameStr;
					}

					// フレームとウェイトを追加
					pMorphP->morph.emplace_back();
					auto& mpp = pMorphP->morph.back();
					mpp.frameNo = std::stoi(frameStr); // frameNoの型がunsigned long等の場合はstd::stoulに変更
					mpp.weight = std::stof(weightStr);
				}
			}
		}
	}

	//指からモーフ値を取る
	/*
	{
		float Timer = 0.f;
		for (int loop = 0, Max = static_cast<int>(chara.modelRig.GetAnim(0).GetTotalTime()); loop <= Max; ++loop) {
			Timer += 1.f;
			chara.modelRig.SetAnim(0).SetTime(Timer);
			chara.modelRig.SetAnim(0).SetPer(1.f);
			//モーフをぐーに
			chara.modelRig.SetAnim(1).SetPer(anim.GetMorphP("右手グー")->GetNow(Timer).weight);
			chara.modelRig.SetAnim(2).SetPer(anim.GetMorphP("左手グー")->GetNow(Timer).weight);
			chara.modelRig.SetAnim(3).SetPer(anim.GetMorphP("右手パー")->GetNow(Timer).weight);
			chara.modelRig.FlipAnimAll();


			{
				struct FingerAnimInfo {
					CharaFrame startFrame;
					CharaFrame endFrame;
					int animIndex;
					VECTOR bendAxis; // その指が「曲がる」ときのローカル回転軸
				};

				// ※bendAxis はMMD標準ボーン（左手系）を想定した初期値です。
				// もし曲げと反りが逆になる指があれば、該当する軸の符号（+1 / -1）を反転させてください。
				const FingerAnimInfo fingerList[] = {
					{ CharaFrame::RightThumb1,  CharaFrame::RightThumb2,  14,     VNorm(VGet(0.f, 0.5f, 1.f)) }, // 右親指
					{ CharaFrame::RightIndex1,  CharaFrame::RightIndex3,  15,     VGet(0.f,  0.f,  1.f) },        // 右人指
					{ CharaFrame::RightMiddle1, CharaFrame::RightMiddle3, 16,     VGet(0.f,  0.f,  1.f) },        // 右中指
					{ CharaFrame::RightRing1,   CharaFrame::RightRing3,   17,     VGet(0.f,  0.f,  1.f) },        // 右薬指
					{ CharaFrame::RightLittle1, CharaFrame::RightLittle3, 18,     VGet(0.f,  0.f,  1.f) },        // 右小指
					{ CharaFrame::LeftThumb1,   CharaFrame::LeftThumb2,   14 + 5, VNorm(VGet(0.f,  -0.5f,  -1.f)) }, // 左親指
					{ CharaFrame::LeftIndex1,   CharaFrame::LeftIndex3,   20,     VGet(0.f,  0.f,   -1.f) },        // 左人指
					{ CharaFrame::LeftMiddle1,  CharaFrame::LeftMiddle3,  21,     VGet(0.f,  0.f,   -1.f) },        // 左中指
					{ CharaFrame::LeftRing1,    CharaFrame::LeftRing3,    22,     VGet(0.f,  0.f,   -1.f) },        // 左薬指
					{ CharaFrame::LeftLittle1,  CharaFrame::LeftLittle3,  23,     VGet(0.f,  0.f,   -1.f) },        // 左小指
				};

				constexpr float maxRad = Util::deg2rad(60);
				constexpr float minPer = -1.0f; // 反り側の下限値（例: -1.0f で最大45度反りまで許容）
				constexpr float maxPer = 1.0f; // 曲げ側の上限値

				for (const auto& finger : fingerList) {
					const int startIdx = static_cast<int>(finger.startFrame);
					const int endIdx = static_cast<int>(finger.endFrame);
					const int maxCount = endIdx - startIdx + 1;

					float rad = 0.f;
					for (int loop2 = startIdx; loop2 <= endIdx; ++loop2) {
						if (chara.m_RFrames.at(loop2).FrameID == -1) { continue; }

						rad += GetSignedMatrixRotationAngle(
							chara.modelRig.GetFrameLocalMatrix(chara.m_RFrames.at(loop2).FrameID).rotation().get(),
							finger.bendAxis
						);
					}

					rad /= static_cast<float>(maxCount);
					float per = std::clamp(rad / maxRad, minPer, maxPer);
					per = static_cast<float>(static_cast<int>(per * 100.f)) / 100.f;
					{
						std::string nameStr = chara.modelRig.GetFrameName(chara.m_RFrames.at(startIdx).FrameID);

						MorphAnim* pMorphP = anim.GetArmAnimP(nameStr);
						if (loop == 0 && pMorphP) {
							pMorphP->morph.clear();
						}
						// 新しいモーフの開始、または名前が変わった場合に要素を追加
						if (pMorphP == nullptr) {
							anim.armAnimP.emplace_back();
							pMorphP = &anim.armAnimP.back();
							pMorphP->Name = nameStr;
						}

						// フレームとウェイトを追加
						pMorphP->morph.emplace_back();
						auto& mpp = pMorphP->morph.back();
						mpp.frameNo = (int)Timer;
						mpp.weight = per;
					}
				}
			}
		}
	}
	//*/

	int UIFont = CreateFontToHandle("MSゴシック", 16, 10, DX_FONTTYPE_EDGE);

	int PrevMX, PrevMY;
	DxLib::GetMousePoint(&PrevMX, &PrevMY);
	float xrad = 0.f, yrad = 0.f;

	float Timer = 0.f;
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
			CamMat = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(),Util::deg2rad(-60)) * chara.modelv.GetFrameLocalWorldMatrix(chara.m_VFrames[static_cast<size_t>(CharaFrame::RightEye)].FrameID);
			manager.SetScreen(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()));
			DxLib::SetupCamera_Perspective(Util::deg2rad(90));						// カメラのタイプを正射影タイプにセット、描画範囲も指定
			//*/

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
				Timer = std::clamp(Timer + 30.f / 60.f, 0.f, chara.modelRig.GetAnim(0).GetTotalTime());
			}
			else {
				if (LTrigger) {
					Timer = std::clamp(Timer - 1.f, 0.f, chara.modelRig.GetAnim(0).GetTotalTime());
				}
				if (RTrigger) {
					Timer = std::clamp(Timer + 1.f, 0.f, chara.modelRig.GetAnim(0).GetTotalTime());
				}
			}
			if (DxLib::CheckHitKey(KEY_INPUT_B) != 0) {
				Timer = 0.f;
			}
			chara.gun.SetAnim(0).SetTime(Timer);
			chara.modelRig.SetAnim(0).SetTime(Timer);
			chara.gun.SetAnim(0).SetPer(1.f);
			chara.modelRig.SetAnim(0).SetPer(1.f);

			//モーフをぐーに
			chara.modelRig.SetAnim(1).SetPer(anim.GetMorphP("右手グー")->GetNow(Timer).weight);
			chara.modelRig.SetAnim(2).SetPer(anim.GetMorphP("左手グー")->GetNow(Timer).weight);
			chara.modelRig.SetAnim(3).SetPer(anim.GetMorphP("右手パー")->GetNow(Timer).weight);

			chara.modelv.SetAnim(13).SetPer(1.f);

			chara.modelRig.FlipAnimAll();
			chara.modelv.FlipAnimAll();
			chara.gun.FlipAnimAll();

			Util::Matrix4x4 Ofs = Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(-1.f, -2.f, -1.5f));
			chara.gun.SetFrameLocalMatrix(1, Util::Matrix4x4::identity());
			chara.gun.SetMatrix(
				Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-90))
				* chara.modelRig.GetFrameLocalWorldMatrix(chara.m_RFrames[static_cast<size_t>(CharaFrame::Dummy)].FrameID)
				* Ofs
			);
			//こいつらを保存する
			Util::Matrix4x4 GunRMat =
				(
					Util::Matrix4x4::RotAxis(Util::VECTOR3D::forward(), Util::deg2rad(-45))
					*
					Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-90))
					) *
				chara.GetBaseRightHandMat();
			Util::Matrix4x4 GunLMat =
				(
					Util::Matrix4x4::RotAxis(Util::VECTOR3D::forward(), Util::deg2rad(45))
					*
					Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(90))
					) *
				chara.GetBaseLeftHandMat();

			chara.SetRightArmMat(
				Util::Lerp(chara.modelRig.GetFrameLocalWorldMatrix(chara.m_RFrames[static_cast<size_t>(CharaFrame::RightWrist)].FrameID) * Ofs, GunRMat,
					anim.GetArmAnimP("RightGun")->GetNow(Timer).weight
				));
			chara.SetLeftArmMat(
				Util::Lerp(chara.modelRig.GetFrameLocalWorldMatrix(chara.m_RFrames[static_cast<size_t>(CharaFrame::LeftWrist)].FrameID) * Ofs, GunLMat,
					anim.GetArmAnimP("LeftGun")->GetNow(Timer).weight
				));

			for (int loop = static_cast<int>(CharaFrame::UpperBody); loop <= static_cast<int>(CharaFrame::RightLittle3); ++loop) {
				if (chara.m_VFrames.at(loop).FrameID == -1) { continue; }
				if (chara.m_RFrames.at(loop).FrameID == -1) { continue; }

				chara.modelv.ResetFrameUserLocalMatrix(chara.m_VFrames.at(loop).FrameID);
				chara.modelv.SetFrameLocalMatrix(chara.m_VFrames.at(loop).FrameID,
					chara.modelRig.GetFrameLocalMatrix(chara.m_RFrames.at(loop).FrameID).rotation() *
					chara.modelv.GetFrameLocalMatrix(chara.m_VFrames.at(loop).FrameID)
				);
			}

			for (int loop = static_cast<int>(CharaFrame::LeftThumb0); loop <= static_cast<int>(CharaFrame::RightLittle3); ++loop) {
				chara.modelv.ResetFrameUserLocalMatrix(chara.m_VFrames.at(loop).FrameID);
			}
			{
				struct FingerAnimInfo {
					CharaFrame startFrame;
					CharaFrame endFrame;
					int animIndex;
					VECTOR bendAxis; // その指が「曲がる」ときのローカル回転軸
				};

				// ※bendAxis はMMD標準ボーン（左手系）を想定した初期値です。
				// もし曲げと反りが逆になる指があれば、該当する軸の符号（+1 / -1）を反転させてください。
				const FingerAnimInfo fingerList[] = {
					{ CharaFrame::RightThumb1,  CharaFrame::RightThumb2,  14,     VNorm(VGet(0.f, 0.5f, 1.f)) }, // 右親指
					{ CharaFrame::RightIndex1,  CharaFrame::RightIndex3,  15,     VGet(0.f,  0.f,  1.f) },        // 右人指
					{ CharaFrame::RightMiddle1, CharaFrame::RightMiddle3, 16,     VGet(0.f,  0.f,  1.f) },        // 右中指
					{ CharaFrame::RightRing1,   CharaFrame::RightRing3,   17,     VGet(0.f,  0.f,  1.f) },        // 右薬指
					{ CharaFrame::RightLittle1, CharaFrame::RightLittle3, 18,     VGet(0.f,  0.f,  1.f) },        // 右小指
					{ CharaFrame::LeftThumb1,   CharaFrame::LeftThumb2,   14 + 5, VNorm(VGet(0.f,  -0.5f,  -1.f)) }, // 左親指
					{ CharaFrame::LeftIndex1,   CharaFrame::LeftIndex3,   20,     VGet(0.f,  0.f,   -1.f) },        // 左人指
					{ CharaFrame::LeftMiddle1,  CharaFrame::LeftMiddle3,  21,     VGet(0.f,  0.f,   -1.f) },        // 左中指
					{ CharaFrame::LeftRing1,    CharaFrame::LeftRing3,    22,     VGet(0.f,  0.f,   -1.f) },        // 左薬指
					{ CharaFrame::LeftLittle1,  CharaFrame::LeftLittle3,  23,     VGet(0.f,  0.f,   -1.f) },        // 左小指
				};

				constexpr float maxRad = Util::deg2rad(60);
				constexpr float minPer = -1.0f; // 反り側の下限値（例: -1.0f で最大45度反りまで許容）
				constexpr float maxPer = 1.0f; // 曲げ側の上限値

				for (const auto& finger : fingerList) {
					const int startIdx = static_cast<int>(finger.startFrame);
					const int endIdx = static_cast<int>(finger.endFrame);
					const int maxCount = endIdx - startIdx + 1;

					std::string nameStr = chara.modelRig.GetFrameName(chara.m_RFrames.at(startIdx).FrameID);
					float BasePer = anim.GetArmAnimP(nameStr)->GetNow(Timer).weight;
					float rad = 0.f;
					for (int loop = startIdx; loop <= endIdx; ++loop) {
						if (chara.m_RFrames.at(loop).FrameID == -1) { continue; }

						rad += GetSignedMatrixRotationAngle(
							chara.modelRig.GetFrameLocalMatrix(chara.m_RFrames.at(loop).FrameID).rotation().get(),
							finger.bendAxis
						);
					}

					rad /= static_cast<float>(maxCount);
					float per = std::clamp(rad / maxRad, minPer, maxPer);
					per = static_cast<float>(static_cast<int>(per * 100.f)) / 100.f;

					std::string nameT = "右親指０";
					if (std::abs(BasePer - per) > 0.1f && nameStr == nameT) {
						int a = 0;
						printfDx("%d over![%s]%.2f - %.2f\n", (int)Timer, nameStr.c_str(), BasePer, per);
					}
					chara.modelv.SetAnim(finger.animIndex).SetPer(BasePer);
				}
			}
			chara.modelv.FlipAnimAll();


			//DrawSphere3D(chara.modelRig.GetFrameLocalWorldMatrix(chara.m_RFrames[static_cast<size_t>(CharaFrame::LeftWrist)].FrameID).pos().get(), 1.f, 8, GetColor(255, 0, 0), GetColor(255, 0, 0), FALSE);
			//DrawSphere3D(chara.modelRig.GetFrameLocalWorldMatrix(chara.m_RFrames[static_cast<size_t>(CharaFrame::RightWrist)].FrameID).pos().get(), 1.f, 8, GetColor(255, 0, 0), GetColor(255, 0, 0), FALSE);
			//
			chara.modelv.DrawModel();
			if (Timer >= 44.f) {//todo
				chara.gun.DrawModel();
			}
			//UI
			int counter = 0;
			DxLib::DrawFormatStringToHandle(0, 18 * counter, GetColor(255, 255, 255), UIFont, "%5.2f fps", GetFPS()); ++counter;
			DxLib::DrawFormatStringToHandle(0, 18 * counter, GetColor(255, 255, 255), UIFont, "%d/%d frame(%5.2f s)", static_cast<int>(Timer), static_cast<int>(chara.modelRig.GetAnim(0).GetTotalTime()), Timer / 30.f); ++counter;
			DxLib::DrawStringToHandle(0, 18 * counter, anim.filesignature, GetColor(255, 255, 255), UIFont); ++counter;
			DxLib::DrawStringToHandle(0, 18 * counter, anim.modelname, GetColor(255, 255, 255), UIFont); ++counter;

			DxLib::DrawStringToHandle(0, 18 * counter, ("frame : " + std::to_string(anim.GetMorphP("右手グー")->GetNow(Timer).weight)).c_str(), GetColor(255, 255, 255), UIFont); ++counter;
			/*
			for (auto& mp : anim.motionP) {
				DxLib::DrawStringToHandle(0, 18 * counter, mp.Name.c_str(), GetColor(255, 255, 255), UIFont); ++counter;
			}
			//*/
		}
		manager.Flip();
	}
	//最適化
	{
		//同じウェイトを排除
		for (auto& mp : anim.armAnimP) {
			std::vector<MorphP> morphBuffer;
			size_t LastID = 0;
			{
				LastID = 0;
				morphBuffer.emplace_back();
				morphBuffer.back() = mp.morph.at(LastID);
			}
			for (size_t loop = 1; loop < mp.morph.size();++loop) {
				if (mp.morph.at(LastID).weight != mp.morph.at(loop).weight) {
					LastID = loop;
					bool isHit = false;
					for (auto& mb : morphBuffer) {
						if (mb.frameNo == mp.morph.at(LastID - 1).frameNo) {
							isHit = true;
							break;
						}
					}
					//変わる前と変わった後両方保持する(被らせない)
					if (!isHit) {
						morphBuffer.emplace_back();
						morphBuffer.back() = mp.morph.at(LastID - 1);
					}
					morphBuffer.emplace_back();
					morphBuffer.back() = mp.morph.at(LastID);

				}
				//最後は絶対入れる
				else if (loop == mp.morph.size() - 1) {
					LastID = loop;
					morphBuffer.emplace_back();
					morphBuffer.back() = mp.morph.at(LastID);
				}
			}
			mp.morph.clear();
			for (auto& mb : morphBuffer) {
				mp.morph.emplace_back(mb);
			}
		}
		//線形補完で行ける範囲のものを削除
		for (auto& mp : anim.armAnimP) {
			std::vector<MorphP> morphBuffer;
			size_t LastID = 0;
			{
				LastID = 0;
				morphBuffer.emplace_back();
				morphBuffer.back() = mp.morph.at(LastID);
			}
			for (size_t loop = 1; loop < mp.morph.size(); ++loop) {
				bool Ischanged = false;
				if (LastID + 2 <= loop) {//3点以上が作れるとき
					//最初の点と最後の点との直線と中間の点との直線の角度があまりにも大きかったら
					for (size_t loop2 = LastID; loop2 <= loop - 2; ++loop2) {
						auto& mpa0 = mp.morph.at(loop2);
						auto& mpa1 = mp.morph.at(loop2 + 1);
						auto& mpa2 = mp.morph.at(loop2 + 2);

						float BaseX = (float)(mpa1.frameNo - mpa0.frameNo);
						float BaseY = (float)(mpa1.weight - mpa0.weight);

						float NowX = (float)(mpa2.frameNo - mpa1.frameNo);
						float NowY = (float)(mpa2.weight - mpa1.weight);

						float cross = BaseX * NowY - BaseY * NowX; // 2次元外積 (|a||b|sinθ)
						float dot = BaseX * NowX + BaseY * NowY; // 内積       (|a||b|cosθ)

						float deg = Util::rad2deg(std::atan2(cross, dot));
						if (std::abs(deg) > 0.1f) {
							Ischanged = true;
							break;
						}
					}
				}
				if (Ischanged) {
					LastID = loop;
					morphBuffer.emplace_back();
					morphBuffer.back() = mp.morph.at(LastID - 1);
					morphBuffer.emplace_back();
					morphBuffer.back() = mp.morph.at(LastID);
				}
				//最後は絶対入れる
				else if (loop == mp.morph.size() - 1) {
					LastID = loop;
					morphBuffer.emplace_back();
					morphBuffer.back() = mp.morph.at(LastID);
				}
				//
			}
			mp.morph.clear();
			for (auto& mb : morphBuffer) {
				mp.morph.emplace_back(mb);
			}
		}
	}

	{
		std::ofstream out("data/anim.dat");
		for (auto& mp : anim.armAnimP) {
			for (auto& mpa : mp.morph) {
				std::string Mes;
				Mes += std::string(mp.Name).substr(0, 14);
				Mes += ":";
				Mes += std::to_string(mpa.frameNo);
				Mes += ":";
				Mes += std::format("{:.2f}", mpa.weight);
				out << Mes << "\n";
			}
			out << "\n";
		}
	}

	return 0;
}
