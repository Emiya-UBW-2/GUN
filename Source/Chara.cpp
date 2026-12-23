#include "Chara.h"

void Chara::MakeFinger(ReferenceChara* pReferenceChara) {
	//当該のデータを消しとく
	for (const auto& finger : fingerList) {
		std::string nameStr = pReferenceChara->model.GetFrameName(pReferenceChara->m_Frames.at(static_cast<size_t>(finger.startFrame)).FrameID);

		MorphAnim* pMorphP = anim.GetArmAnimP(nameStr);
		if (pMorphP) {
			pMorphP->morph.clear();
		}
	}
	float Frame = 0.f;
	while (true) {
		//リファレンス基をセットアップ
		pReferenceChara->ReferenceSetup(Frame, &anim);
		//指の回転を計算
		{
			constexpr float maxRad = Util::deg2rad(60);
			constexpr float minPer = -1.0f; // 反り側の下限値（例: -1.0f で最大45度反りまで許容）
			constexpr float maxPer = 1.0f; // 曲げ側の上限値

			for (const auto& finger : fingerList) {
				const int startIdx = static_cast<int>(finger.startFrame);
				const int endIdx = static_cast<int>(finger.endFrame);
				const int maxCount = endIdx - startIdx + 1;

				float rad = 0.f;
				for (int loop2 = startIdx; loop2 <= endIdx; ++loop2) {
					if (pReferenceChara->m_Frames.at(loop2).FrameID == -1) { continue; }

					rad += GetSignedMatrixRotationAngle(
						pReferenceChara->GetFrameLocalMat((CharaFrame)loop2).rotation().get(),
						finger.bendAxis
					);
				}

				rad /= static_cast<float>(maxCount);
				float per = std::clamp(rad / maxRad, minPer, maxPer);
				per = static_cast<float>(static_cast<int>(per * 100.f)) / 100.f;
				{
					std::string nameStr = pReferenceChara->model.GetFrameName(pReferenceChara->m_Frames.at(startIdx).FrameID);

					MorphAnim* pMorphP = anim.GetArmAnimP(nameStr);
					// 新しいモーフの開始、または名前が変わった場合に要素を追加
					if (pMorphP == nullptr) {
						anim.armAnimP.emplace_back();
						pMorphP = &anim.armAnimP.back();
						pMorphP->Name = nameStr;
						pMorphP->id = -1;
					}

					// フレームとウェイトを追加
					pMorphP->morph.emplace_back();
					auto& mpp = pMorphP->morph.back();
					mpp.frameNo = (int)Frame;
					mpp.weight = per;
				}
			}
		}
		//タイム更新
		if (Frame >= pReferenceChara->model.GetAnim(0).GetTotalTime()) {
			break;
		}
		Frame = std::clamp(Frame + 60.f / 60.f, 0.f, pReferenceChara->model.GetAnim(0).GetTotalTime());
	}
}

void Chara::MakeAnim(ReferenceChara* pReferenceChara) {
	//当該のデータを消しとく
	for (int loop = static_cast<int>(CharaFrame::UpperBody); loop <= static_cast<int>(CharaFrame::RightHandTwist); ++loop) {
		if (m_Frames.at(loop).FrameID == -1) { continue; }
		if (pReferenceChara->m_Frames.at(loop).FrameID == -1) { continue; }
		std::string nameStr = pReferenceChara->model.GetFrameName(pReferenceChara->m_Frames.at(loop).FrameID);
		MotionAnim* pMotionP = anim.GetMotionP(nameStr);
		if (pMotionP) {
			pMotionP->motion.clear();
		}
	}
	float Frame = 0.f;
	while (true) {
		//リファレンス基をセットアップ
		pReferenceChara->ReferenceSetup(Frame, &anim);
		//当該マトリクスを計算
		for (int loop = static_cast<int>(CharaFrame::UpperBody); loop <= static_cast<int>(CharaFrame::RightHandTwist); ++loop) {
			if (m_Frames.at(loop).FrameID == -1) { continue; }
			if (pReferenceChara->m_Frames.at(loop).FrameID == -1) { continue; }
			std::string nameStr = pReferenceChara->model.GetFrameName(pReferenceChara->m_Frames.at(loop).FrameID);
			MotionAnim* pMotionP = anim.GetMotionP(nameStr);
			if (!pMotionP) {
				anim.motionP.emplace_back();
				pMotionP = &anim.motionP.back();
				pMotionP->id = -1;
				pMotionP->Name = nameStr;
			}


			pMotionP->motion.emplace_back();
			auto& mpp = pMotionP->motion.back();
			mpp.frameNo = (int)Frame;

			mpp.LocalMatrix = pReferenceChara->model.GetFrameLocalMatrix(pReferenceChara->m_Frames.at(loop).FrameID).rotation();


			mpp.Interpolation = DEFAULT_VMD_INTERPOLATION;
		}
		//タイム更新
		if (Frame >= pReferenceChara->model.GetAnim(0).GetTotalTime()) {
			break;
		}
		Frame = std::clamp(Frame + 60.f / 60.f, 0.f, pReferenceChara->model.GetAnim(0).GetTotalTime());
	}
}

void Chara::MakeArmAnim(ReferenceChara* pReferenceChara) {
	//当該のデータを消しとく
	{
		MotionAnim* pMotionP = anim.GetMotionP("LEFTARM");
		if (pMotionP) {
			pMotionP->motion.clear();
		}
	}
	{
		MotionAnim* pMotionP = anim.GetMotionP("RIGHTARM");
		if (pMotionP) {
			pMotionP->motion.clear();
		}
	}
	float Frame = 0.f;
	while (true) {
		//リファレンス基をセットアップ
		pReferenceChara->ReferenceSetup(Frame, &anim);
		//当該マトリクスを計算
		{
			std::string nameStr = "LEFTARM";
			MotionAnim* pMotionP = anim.GetMotionP(nameStr);
			if (!pMotionP) {
				anim.motionP.emplace_back();
				pMotionP = &anim.motionP.back();
				pMotionP->id = -1;
				pMotionP->Name = nameStr;
			}
			pMotionP->motion.emplace_back();
			auto& mpp = pMotionP->motion.back();
			mpp.frameNo = (int)Frame;
			mpp.LocalMatrix = pReferenceChara->GetFrameWorldMat(CharaFrame::LeftWrist);
			mpp.Interpolation = DEFAULT_VMD_INTERPOLATION;
		}
		{
			std::string nameStr = "RIGHTARM";
			MotionAnim* pMotionP = anim.GetMotionP(nameStr);
			if (!pMotionP) {
				anim.motionP.emplace_back();
				pMotionP = &anim.motionP.back();
				pMotionP->id = -1;
				pMotionP->Name = nameStr;
			}
			pMotionP->motion.emplace_back();
			auto& mpp = pMotionP->motion.back();
			mpp.frameNo = (int)Frame;
			mpp.LocalMatrix = pReferenceChara->GetFrameWorldMat(CharaFrame::RightWrist);
			mpp.Interpolation = DEFAULT_VMD_INTERPOLATION;
		}
		//タイム更新
		if (Frame >= pReferenceChara->model.GetAnim(0).GetTotalTime()) {
			break;
		}
		Frame = std::clamp(Frame + 60.f / 60.f, 0.f, pReferenceChara->model.GetAnim(0).GetTotalTime());
	}
}
