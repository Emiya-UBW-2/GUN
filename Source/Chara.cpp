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

	m_motionList.GetOrCreate("GunBaseMat")->keys.clear();

	BakeFrames(pReferenceChara, 1.0f, [&](float frame) {
		auto addArmKey = [&](const char* name, CharaBone wrist) {
			auto* targetTrack = m_motionList.GetOrCreate(name);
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
			auto* targetTrack = m_motionList.GetOrCreate("GunBaseMat");
			targetTrack->keys.emplace_back();
			auto& key = targetTrack->keys.back();
			key.frameNo = static_cast<uint32_t>(frame);
			key.localMatrix = pReferenceChara->CalcGunBaseMat() * GetBoneWorldMat(CharaBone::UpperBody).inverse();
			key.interpolation = kDefaultVmdInterpolation;
		}
	});

	m_motionList.OnAfterSetup();
	//
	std::array<Ammo, 4> ammoReference; // リロード用の予備弾薬4発
	for (auto& a : ammoReference) {
		a.Load("data/Ammo/model.pmx");
	}
	for (auto& a : ammoReference) {
		std::string Name = "AmmoMat" + std::to_string(&a - &ammoReference.front());
		m_motionList.GetOrCreate(Name)->keys.clear();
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
			gunCenter = gunCenter* gunCenter.inverse();
			// 弾薬0～3を「弾帯(上半身) -> 手(外部親) -> 銃本体」の順で多段階補間して配置
			Util::Matrix4x4 leftHandToGunMat{};
			Util::Matrix4x4 rightHandToGunMat{};
			Util::Matrix4x4 bodyToGunMat{};
			{
				rightHandToGunMat = Util::Lerp(rightP, gunCenter, m_animList.GetOrCreate("Ammo0_0")->Evaluate(frame).GetWeight());
				bodyToGunMat = Util::Lerp(upperBody, rightHandToGunMat, m_animList.GetOrCreate("Ammo0_1")->Evaluate(frame).GetWeight());
				leftHandToGunMat = Util::Lerp(leftP, bodyToGunMat, m_animList.GetOrCreate("Ammo0_2")->Evaluate(frame).GetWeight());
				ammoReference.at(0).model.SetMatrix(leftHandToGunMat);
			}
			{
				leftHandToGunMat = Util::Lerp(leftP, gunCenter, m_animList.GetOrCreate("Ammo1_0")->Evaluate(frame).GetWeight());
				bodyToGunMat = Util::Lerp(upperBody, leftHandToGunMat, m_animList.GetOrCreate("Ammo1_1")->Evaluate(frame).GetWeight());
				ammoReference.at(1).model.SetMatrix(bodyToGunMat);
			}
			{
				leftHandToGunMat = Util::Lerp(leftP, gunCenter, m_animList.GetOrCreate("Ammo2_0")->Evaluate(frame).GetWeight());
				bodyToGunMat = Util::Lerp(upperBody, leftHandToGunMat, m_animList.GetOrCreate("Ammo2_1")->Evaluate(frame).GetWeight());
				ammoReference.at(2).model.SetMatrix(bodyToGunMat);
			}
			{
				leftHandToGunMat = Util::Lerp(leftP, gunCenter, m_animList.GetOrCreate("Ammo3_0")->Evaluate(frame).GetWeight());
				bodyToGunMat = Util::Lerp(upperBody, leftHandToGunMat, m_animList.GetOrCreate("Ammo3_1")->Evaluate(frame).GetWeight());
				ammoReference.at(3).model.SetMatrix(bodyToGunMat);
			}
			for (auto& a : ammoReference) {
				std::string Name = "AmmoMat" + std::to_string(&a - &ammoReference.front());
				auto* targetTrack = m_motionList.GetOrCreate(Name);
				targetTrack->keys.emplace_back();
				auto& key = targetTrack->keys.back();
				key.frameNo = static_cast<uint32_t>(frame);
				key.localMatrix =
					Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(),Util::deg2rad(90)) *
					Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0.f,-0.25f,0.f)) *
					a.GetBoneWorldMat(AmmoBone::Center);
				key.interpolation = kDefaultVmdInterpolation;
			}
		}
	});
	m_motionList.OnAfterSetup();
}
