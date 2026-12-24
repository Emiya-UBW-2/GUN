#include "Chara.h"

namespace {
	// ReferenceChara を 0 フレームから終了時間まで step 刻みで進めつつ各フレームをベイクする共通ヘルパー
	template<typename Func>
	void BakeFrames(ReferenceChara* pRef, float step, Func&& callback) {
		const float maxTime = pRef->ReferenceMaxTime();
		float frame = 0.f;
		while (true) {
			pRef->UpdatePose(frame);
			callback(frame);
			if (frame >= maxTime) break;
			frame = std::clamp(frame + step, 0.f, maxTime);
		}
	}
}

// リグキャラクターの各指関節の曲げ角度から、メインキャラクター用の指アニメーションブレンド率(14〜23)をベイク
void Chara::BakeFingerAnim(ReferenceChara* pReferenceChara) {
	for (const auto& finger : kFingerList) {
		m_animList.GetOrCreate(std::to_string(finger.animIndex))->keys.clear();
	}

	constexpr float maxRad = Util::deg2rad(60); // 100%曲げとみなす平均角度（60度）
	constexpr float minPer = -1.0f;
	constexpr float maxPer = 1.0f;

	BakeFrames(pReferenceChara, 1.0f, [&](float frame) {
		for (const auto& finger : kFingerList) {
			const int startIdx = static_cast<int>(finger.startBone);
			const int endIdx = static_cast<int>(finger.endBone);
			const int maxCount = endIdx - startIdx + 1;

			// 対象指の複数関節の回転角を合算して平均化
			float rad = 0.f;
			for (int i = startIdx; i <= endIdx; ++i) {
				CharaBone bone = static_cast<CharaBone>(i);
				if (pReferenceChara->GetBoneInfo(bone).boneId == -1) continue;

				rad += MathUtil::GetSignedMatrixRotationAngle(
					pReferenceChara->GetBoneLocalMat(bone).rotation().get(),
					finger.bendAxis
				);
			}

			rad /= static_cast<float>(maxCount);
			// 割合(-1.0～1.0)に正規化し、小数点第2位で丸める
			float ratio = std::clamp(rad / maxRad, minPer, maxPer);
			ratio = std::round(ratio * 100.f) / 100.f;

			auto* targetTrack = m_animList.GetOrCreate(std::to_string(finger.animIndex));
			targetTrack->keys.emplace_back();
			auto& key = targetTrack->keys.back();
			key.frameNo = static_cast<uint32_t>(frame);
			key.weight = ratio;
		}
	});

	m_animList.OnAfterSetup();
}

// リグキャラクターの上半身〜右手捩までのボーン回転をメインキャラクターの m_motionList へベイク
void Chara::BakeUpperBodyMotion(ReferenceChara* pReferenceChara) {
	constexpr int startBone = static_cast<int>(CharaBone::UpperBody);
	constexpr int endBone = static_cast<int>(CharaBone::RightHandTwist);

	for (int i = startBone; i <= endBone; ++i) {
		CharaBone bone = static_cast<CharaBone>(i);
		if (GetBoneInfo(bone).boneId == -1 || pReferenceChara->GetBoneInfo(bone).boneId == -1) continue;
		m_motionList.GetOrCreate(GetBoneName(bone))->keys.clear();
	}

	BakeFrames(pReferenceChara, 1.0f, [&](float frame) {
		for (int i = startBone; i <= endBone; ++i) {
			CharaBone bone = static_cast<CharaBone>(i);
			if (GetBoneInfo(bone).boneId == -1 || pReferenceChara->GetBoneInfo(bone).boneId == -1) continue;

			auto* targetTrack = m_motionList.GetOrCreate(GetBoneName(bone));
			targetTrack->keys.emplace_back();
			auto& key = targetTrack->keys.back();
			key.frameNo = static_cast<uint32_t>(frame);
			key.localMatrix = pReferenceChara->GetBoneLocalMat(bone).rotation();
			key.interpolation = kDefaultVmdInterpolation;
		}
	});

	m_motionList.OnAfterSetup();
}

// リグキャラクターの左右手首のワールド姿勢を IK ターゲット軌道("LEFTARM", "RIGHTARM")としてベイク
void Chara::BakeArmIk(ReferenceChara* pReferenceChara) {
	m_motionList.GetOrCreate("LEFTARM")->keys.clear();
	m_motionList.GetOrCreate("RIGHTARM")->keys.clear();

	BakeFrames(pReferenceChara, 1.0f, [&](float frame) {
		auto addArmKey = [&](const char* name, CharaBone wrist) {
			auto* targetTrack = m_motionList.GetOrCreate(name);
			targetTrack->keys.emplace_back();
			auto& key = targetTrack->keys.back();
			key.frameNo = static_cast<uint32_t>(frame);
			key.localMatrix = pReferenceChara->GetBoneWorldMat(wrist);// *GetBoneWorldMat(CharaBone::UpperBody).inverse();
			key.interpolation = kDefaultVmdInterpolation;
		};
		addArmKey("LEFTARM", CharaBone::LeftWrist);
		addArmKey("RIGHTARM", CharaBone::RightWrist);
	});

	m_motionList.OnAfterSetup();
}
