#include "Chara.h"

void Chara::ChangeCharaMotion(CharaAnim charaAnim) {
	eventManager->ChangeMotion(charaAnim, this);
}
void Chara::Init() noexcept {
	eventManager = std::make_unique<EventManager>(this);
	ChangeCharaMotion(CharaAnim::Ready);
}

void Chara::Update() noexcept {
	if (eventManager->GetNowEvent()) {
		eventManager->Update(this);
		//モデルに反映
		Util::Easing(&m_ADSPer, (eventManager->GetNowEvent()->GetAnimType() == CharaAnim::ADS) ? 1.f : 0.f, 0.9f);
		// 全ボーンのローカル行列および指アニメーションのブレンド率をモデルへ反映
		{
			const CharaMotion& charaMotion = eventManager->GetNowEvent()->GetCharaMotion();
			float frame = eventManager->GetCurrentFrame();
			float Limit = std::clamp(static_cast<float>(charaMotion.GetAnimTotalTime()), 1.f, 5.f);
			float BlendPer = std::clamp(frame / Limit, 0.f, 1.f);//10フレームで混ざるように
			if (charaMotion.GetAnimTotalTime() == 0.f) {
				BlendPer = 1.f;
			}
			// キャラクター更新
			{
				//移動処理
				model.SetMatrix(Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(10.f, 0.f, 0.f)));
				//歩行アニメ
				model.SetAnim(0).SetPer(1.f);
				//ボーンアニメ
				if (m_CharaBoneEasingMat.size() < m_BoneInfo.size()) {
					m_CharaBoneEasingMat.resize(m_BoneInfo.size());
				}
				for (size_t loop = 0; loop < m_BoneInfo.size(); ++loop) {
					auto& bone = m_BoneInfo[loop];
					if (bone.boneId == -1) { continue; }
					auto boneSelect = static_cast<CharaBone>(loop);
					//全部リセット
					ResetBoneLocalMatrix(boneSelect);
					//アニメの更新がある場合ローカル座標を更新する
					for (const auto& track : charaMotion.m_motionList.GetList()) {
						if (track.GetTargetId() != loop) continue;
						Util::Easing(&m_CharaBoneEasingMat.at(loop), track.Evaluate(frame).GetLocalMatrix(), 0.75f);

						SetBoneLocalMatrix(boneSelect, m_CharaBoneEasingMat.at(loop) * GetBoneLocalMat(boneSelect));
					}
				}


				//指アニメ
				for (const auto& track : charaMotion.m_animList.GetList()) {
					if (track.GetTargetId() == -1) continue;
					model.SetAnim(track.GetTargetId()).SetPer(Util::Lerp(model.SetAnim(track.GetTargetId()).GetPer(), track.Evaluate(frame).GetWeight(), BlendPer));
				}
				model.SetAnim(Chara::kBaseAnimIndex).SetPer(1.f);
				model.FlipAnimAll();
			}
			auto gunBaseMat = charaMotion.m_motionList.GetNow("GunBaseMat", frame).GetLocalMatrix() * GetBoneWorldMat(CharaBone::UpperBody);

			// 銃・弾薬の更新
			{
				//移動処理
				gun.model.SetMatrix(Util::Lerp(
					gunBaseMat,
					GetSlingMat(),
					charaMotion.m_animList.GetNow("Sling", frame).GetWeight()
				));
				//ボーンアニメ
				if (m_GunBoneEasingMat.size() < m_BoneInfo.size()) {
					m_GunBoneEasingMat.resize(m_BoneInfo.size());
				}
				for (size_t loop = 0; loop < gun.m_BoneInfo.size(); ++loop) {
					auto& bone = gun.m_BoneInfo[loop];
					if (bone.boneId == -1) { continue; }
					auto boneSelect = static_cast<GunBone>(loop);
					//全部リセット
					gun.ResetBoneLocalMatrix(boneSelect);
					//アニメの更新がある場合ローカル座標を更新する
					for (const auto& track : charaMotion.m_gunMotionList.GetList()) {
						if (track.GetTargetId() != loop) continue;
						Util::Easing(&m_GunBoneEasingMat.at(loop), track.Evaluate(frame).GetLocalMatrix(), 0.75f);
						gun.SetBoneLocalMatrix(boneSelect, m_GunBoneEasingMat.at(loop) * gun.GetBoneLocalMat(boneSelect));
					}
				}
			}
			//腕IK反映
			Util::Easing(&m_CharaRightHandEasingMat, charaMotion.m_motionList.GetNow("RIGHTARM", frame).GetLocalMatrix(), 0.75f);
			Draw::IK_RightArm(&model,
				GetBoneInfo(CharaBone::RightArm).boneId, GetBoneInfo(CharaBone::RightArm).localMat,
				GetBoneInfo(CharaBone::RightArm2).boneId, GetBoneInfo(CharaBone::RightArm2).localMat,
				GetBoneInfo(CharaBone::RightWrist).boneId, GetBoneInfo(CharaBone::RightWrist).localMat,
				Util::Lerp(
					m_CharaRightHandEasingMat * gunBaseMat,
					gun.CalcRightHandGripMat(),
					charaMotion.m_animList.GetNow("RightGun", frame).GetWeight()
				)

			);
			Util::Easing(&m_CharaLeftHandEasingMat, charaMotion.m_motionList.GetNow("LEFTARM", frame).GetLocalMatrix(), 0.75f);
			Draw::IK_LeftArm(&model,
				GetBoneInfo(CharaBone::LeftArm).boneId, GetBoneInfo(CharaBone::LeftArm).localMat,
				GetBoneInfo(CharaBone::LeftArm2).boneId, GetBoneInfo(CharaBone::LeftArm2).localMat,
				GetBoneInfo(CharaBone::LeftWrist).boneId, GetBoneInfo(CharaBone::LeftWrist).localMat,
				Util::Lerp(
					m_CharaLeftHandEasingMat * gunBaseMat,
					gun.CalcLeftHandGripMat(),
					charaMotion.m_animList.GetNow("LeftGun", frame).GetWeight()
				)
			);
			//FPSカメラ座標更新
			m_CamMat = Util::Lerp(GetBoneWorldMat(CharaBone::RightEye), GetGun().GetBoneWorldMat(GunBone::EyePos), m_ADSPer);
		}
		//弾の座標を渡す
		for (auto& a : ammo) {
			std::string Name = "AmmoMat" + std::to_string(&a - &ammo.front());
			auto& easing = m_ammoEasingMat.at(&a - &ammo.front());
			Util::Easing(&easing, eventManager->GetNowEvent()->GetCharaMotion().m_motionList.GetNow(Name, eventManager->GetCurrentFrame()).GetLocalMatrix(), 0.75f);
			a.model.SetMatrix(easing * GetGun().model.GetMatrix());
		}
	}
}