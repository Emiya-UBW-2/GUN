#include "ReferenceChara.h"

// 指アニメーションベイク用の定義情報（対象関節範囲、アニメ番号、曲げ回転軸）
struct FingerAnimInfo {
	CharaBone startBone;
	CharaBone endBone;
	int animIndex;
	VECTOR bendAxis;
};

// 左右10本分の指定義テーブル（アニメ番号14〜23にマッピング）
inline const std::array<FingerAnimInfo, 10> kFingerList = { {
	{ CharaBone::RightThumb1,  CharaBone::RightThumb2,  14, VNorm(VGet(0.f,  0.5f,  1.f)) },
	{ CharaBone::RightIndex1,  CharaBone::RightIndex3,  15, VGet(0.f,  0.f,   1.f) },
	{ CharaBone::RightMiddle1, CharaBone::RightMiddle3, 16, VGet(0.f,  0.f,   1.f) },
	{ CharaBone::RightRing1,   CharaBone::RightRing3,   17, VGet(0.f,  0.f,   1.f) },
	{ CharaBone::RightLittle1, CharaBone::RightLittle3, 18, VGet(0.f,  0.f,   1.f) },
	{ CharaBone::LeftThumb1,   CharaBone::LeftThumb2,   19, VNorm(VGet(0.f, -0.5f, -1.f)) },
	{ CharaBone::LeftIndex1,   CharaBone::LeftIndex3,   20, VGet(0.f,  0.f,  -1.f) },
	{ CharaBone::LeftMiddle1,  CharaBone::LeftMiddle3,  21, VGet(0.f,  0.f,  -1.f) },
	{ CharaBone::LeftRing1,    CharaBone::LeftRing3,    22, VGet(0.f,  0.f,  -1.f) },
	{ CharaBone::LeftLittle1,  CharaBone::LeftLittle3,  23, VGet(0.f,  0.f,  -1.f) },
} };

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

void BakeFingerAnim(CharaMotion* pCharaMotion, const Chara&, ReferenceChara* pReferenceChara) {
	for (const auto& finger : kFingerList) {
		pCharaMotion->m_animList.GetOrCreate(std::to_string(finger.animIndex))->keys.clear();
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
			for (int loop = startIdx; loop <= endIdx; ++loop) {
				CharaBone bone = static_cast<CharaBone>(loop);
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

			auto* targetTrack = pCharaMotion->m_animList.GetOrCreate(std::to_string(finger.animIndex));
			targetTrack->keys.emplace_back();
			auto& key = targetTrack->keys.back();
			key.frameNo = static_cast<uint32_t>(frame);
			key.weight = ratio;
		}
		});

	pCharaMotion->m_animList.OnAfterSetup();
}

void BakeUpperBodyMotion(CharaMotion* pCharaMotion, const Chara& chara, ReferenceChara* pReferenceChara) {
	constexpr int startBone = static_cast<int>(CharaBone::UpperBody);
	constexpr int endBone = static_cast<int>(CharaBone::RightHandTwist);

	for (int loop = startBone; loop <= endBone; ++loop) {
		CharaBone bone = static_cast<CharaBone>(loop);
		if (chara.GetBoneInfo(bone).boneId == -1 || pReferenceChara->GetBoneInfo(bone).boneId == -1) continue;
		pCharaMotion->m_motionList.GetOrCreate(chara.GetBoneName(bone))->keys.clear();
	}

	BakeFrames(pReferenceChara, 1.0f, [&](float frame) {
		for (int loop = startBone; loop <= endBone; ++loop) {
			CharaBone bone = static_cast<CharaBone>(loop);
			if (chara.GetBoneInfo(bone).boneId == -1 || pReferenceChara->GetBoneInfo(bone).boneId == -1) continue;

			auto* targetTrack = pCharaMotion->m_motionList.GetOrCreate(chara.GetBoneName(bone));
			targetTrack->keys.emplace_back();
			auto& key = targetTrack->keys.back();
			key.frameNo = static_cast<uint32_t>(frame);
			key.localMatrix = pReferenceChara->GetBoneLocalMat(bone).rotation();
			key.interpolation = kDefaultVmdInterpolation;
		}
		});

	pCharaMotion->m_motionList.OnAfterSetup();
}

void BakeArmIk(CharaMotion* pCharaMotion, const Chara& chara, ReferenceChara* pReferenceChara) {
	pCharaMotion->m_motionList.GetOrCreate("LEFTARM")->keys.clear();
	pCharaMotion->m_motionList.GetOrCreate("RIGHTARM")->keys.clear();

	pCharaMotion->m_motionList.GetOrCreate("GunBaseMat")->keys.clear();

	BakeFrames(pReferenceChara, 1.0f, [&](float frame) {
		auto addArmKey = [&](const char* name, CharaBone wrist) {
			auto* targetTrack = pCharaMotion->m_motionList.GetOrCreate(name);
			targetTrack->keys.emplace_back();
			auto& key = targetTrack->keys.back();
			key.frameNo = static_cast<uint32_t>(frame);
			key.localMatrix = pReferenceChara->GetBoneWorldMat(wrist) * pReferenceChara->CalcGunBaseMat().inverse();
			key.interpolation = kDefaultVmdInterpolation;
			};
		addArmKey("LEFTARM", CharaBone::LeftWrist);
		addArmKey("RIGHTARM", CharaBone::RightWrist);
		//銃のセンターからの座標
		{
			auto* targetTrack = pCharaMotion->m_motionList.GetOrCreate("GunBaseMat");
			targetTrack->keys.emplace_back();
			auto& key = targetTrack->keys.back();
			key.frameNo = static_cast<uint32_t>(frame);
			key.localMatrix = pReferenceChara->CalcGunBaseMat() * chara.GetBoneWorldMat(CharaBone::UpperBody).inverse();
			key.interpolation = kDefaultVmdInterpolation;
		}
		});

	pCharaMotion->m_motionList.OnAfterSetup();
	//
	std::array<Ammo, 4> ammoReference; // リロード用の予備弾薬4発
	for (auto& a : ammoReference) {
		a.Load("data/Ammo/model.pmx");
	}
	for (auto& a : ammoReference) {
		std::string Name = "AmmoMat" + std::to_string(&a - &ammoReference.front());
		pCharaMotion->m_motionList.GetOrCreate(Name)->keys.clear();
	}

	BakeFrames(pReferenceChara, 1.0f, [&](float frame) {
		{
			//アニメを反映
			for (auto& a : ammoReference) {
				a.model.SetAnim(&a - &ammoReference.front()).SetTime(frame);
				a.model.SetAnim(&a - &ammoReference.front()).SetPer(1.f);
				a.model.FlipAnimAll();
			}
			// 弾薬の親候補となる各ボーンのワールド行列を取得
			auto gunCenter = pReferenceChara->CalcGunBaseMat();
			//銃からの相対座標に変換する
			const auto rightP = pReferenceChara->GetBoneWorldMat(CharaBone::RightP) * gunCenter.inverse();
			const auto leftP = pReferenceChara->GetBoneWorldMat(CharaBone::LeftP) * gunCenter.inverse();
			const auto upperBody = pReferenceChara->GetBoneWorldMat(CharaBone::UpperBody) * gunCenter.inverse();
			gunCenter = gunCenter * gunCenter.inverse();
			// 弾薬0～3を「弾帯(上半身) -> 手(外部親) -> 銃本体」の順で多段階補間して配置
			Util::Matrix4x4 leftHandToGunMat{};
			Util::Matrix4x4 rightHandToGunMat{};
			Util::Matrix4x4 bodyToGunMat{};
			{
				rightHandToGunMat = Util::Lerp(rightP, gunCenter, pCharaMotion->m_animList.GetNow("Ammo0_0", frame).GetWeight());
				bodyToGunMat = Util::Lerp(upperBody, rightHandToGunMat, pCharaMotion->m_animList.GetNow("Ammo0_1", frame).GetWeight());
				leftHandToGunMat = Util::Lerp(leftP, bodyToGunMat, pCharaMotion->m_animList.GetNow("Ammo0_2", frame).GetWeight());
				ammoReference.at(0).model.SetMatrix(leftHandToGunMat);
			}
			{
				leftHandToGunMat = Util::Lerp(leftP, gunCenter, pCharaMotion->m_animList.GetNow("Ammo1_0", frame).GetWeight());
				bodyToGunMat = Util::Lerp(upperBody, leftHandToGunMat, pCharaMotion->m_animList.GetNow("Ammo1_1", frame).GetWeight());
				ammoReference.at(1).model.SetMatrix(bodyToGunMat);
			}
			{
				leftHandToGunMat = Util::Lerp(leftP, gunCenter, pCharaMotion->m_animList.GetNow("Ammo2_0", frame).GetWeight());
				bodyToGunMat = Util::Lerp(upperBody, leftHandToGunMat, pCharaMotion->m_animList.GetNow("Ammo2_1", frame).GetWeight());
				ammoReference.at(2).model.SetMatrix(bodyToGunMat);
			}
			{
				leftHandToGunMat = Util::Lerp(leftP, gunCenter, pCharaMotion->m_animList.GetNow("Ammo3_0", frame).GetWeight());
				bodyToGunMat = Util::Lerp(upperBody, leftHandToGunMat, pCharaMotion->m_animList.GetNow("Ammo3_1", frame).GetWeight());
				ammoReference.at(3).model.SetMatrix(bodyToGunMat);
			}
			for (auto& a : ammoReference) {
				std::string Name = "AmmoMat" + std::to_string(&a - &ammoReference.front());
				auto* targetTrack = pCharaMotion->m_motionList.GetOrCreate(Name);
				targetTrack->keys.emplace_back();
				auto& key = targetTrack->keys.back();
				key.frameNo = static_cast<uint32_t>(frame);
				key.localMatrix =
					Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad(90)) *
					Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0.f, -0.25f, 0.f)) *
					a.GetBoneWorldMat(AmmoBone::Center);
				key.interpolation = kDefaultVmdInterpolation;
			}
		}
		});
	pCharaMotion->m_motionList.OnAfterSetup();
}
