#pragma once
#define NOMINMAX
#include <string>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <format>
#include <sstream>
#include <cstring>

#include "DxLib.h"

#include "../Util/MV1.hpp"
#include "../Util/Key.hpp"

#include "Obj.h"
#include "CharaMotion.h"

#include "Event.hpp"

enum class CharaAnim {
	Aim,
	Away,
	Load1Empty,
	Load1ing,
	Load1End,
	Load2,
	Ready,
	Cock,
	Watch,
	ADS,

	Max,
};

static constexpr const char* EnumCharaAnimName[static_cast<size_t>(CharaAnim::Max)] = {
	"aim",
	"away",
	"load1empty",
	"load1ing",
	"load1end",
	"load2",
	"ready",
	"cock",
	"watch",
	"ADS",
};

class Chara;

class IEventBase {
public:
	CharaMotion m_Motion;
public:
	const auto& GetCharaMotion() const noexcept { return m_Motion; }
public:
	IEventBase(const Chara*) {}
	virtual ~IEventBase() = default;
public:
	virtual void OnStartAnimation(Chara*) {}
	virtual void OnEndAnimation(Chara*) {}
	virtual void OnTriggerADSButton(Chara*) {}
	virtual void OnReleaseADSButton(Chara*) {}
	virtual void OnTriggerShotButton(Chara*) {}
	virtual void OnReleaseShotButton(Chara*) {}
	virtual void OnWatchButton(Chara*) {}
	virtual void OnTriggerReloadButton(Chara*) {}
public:
	virtual CharaAnim GetAnimType() const = 0;
};

template<CharaAnim T>
class EventBase : public IEventBase {
public:
	static constexpr CharaAnim AnimType = T;
	CharaAnim GetAnimType() const override { return T; }
public:
	EventBase(const Chara* pChara);
	virtual ~EventBase() = default;
};

class EventManager {
	std::vector<std::unique_ptr<IEventBase>> m_CharaMotionList;
	IEventBase* m_pNowEvent{ nullptr };
	float m_CurrentFrame = 0.f;
public:
	EventManager(const Chara* pChara);
	virtual ~EventManager() = default;
public:
	const auto& GetCurrentFrame() const noexcept { return m_CurrentFrame; }
	const auto* GetNowEvent() const noexcept { return m_pNowEvent; }
public:
	void SetCharaMotion(CharaAnim charaAnim, Chara* pChara) {
		m_CurrentFrame = 0.f;
		m_pNowEvent = nullptr;
		for (auto& motion : m_CharaMotionList) {
			if (motion && motion->GetAnimType() == charaAnim) {
				m_pNowEvent = motion.get();
				m_pNowEvent->OnStartAnimation(pChara);
				return;
			}
		}
	}
public:
	void Update(Chara* pChara) {
		if (!m_pNowEvent) return;
		//割り込み
		if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Aim)) {
			m_pNowEvent->OnTriggerADSButton(pChara);
		}
		if (Util::KeyParam::Instance()->GetBattleKeyReleaseTrigger(Util::EnumBattle::Aim)) {
			m_pNowEvent->OnReleaseADSButton(pChara);
		}
		if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Attack)) {
			m_pNowEvent->OnTriggerShotButton(pChara);
		}
		if (Util::KeyParam::Instance()->GetBattleKeyReleaseTrigger(Util::EnumBattle::Attack)) {
			m_pNowEvent->OnReleaseShotButton(pChara);
		}

		if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Watch)) {
			m_pNowEvent->OnWatchButton(pChara);
		}

		if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Reload)) {
			m_pNowEvent->OnTriggerReloadButton(pChara);
		}
		// フレーム進行
		m_CurrentFrame += 30.f / 60.f;
		const float totalTime = static_cast<float>(m_pNowEvent->GetCharaMotion().GetAnimTotalTime());

		// 終了判定
		if (m_CurrentFrame >= totalTime) {
			m_CurrentFrame = totalTime;
			m_pNowEvent->OnEndAnimation(pChara);
		}
	}
};

// キャラクターおよびリグモデルのボーン識別子
enum class CharaBone {
	Center,
	SlingPos, SlingZVec, SlingYVec, // スリング（銃を吊るす位置・向き）用ダミーボーン
	RightArm, RightArm2, RightWrist,
	LeftArm, LeftArm2, LeftWrist,
	LeftP, RightP,                   // 外部親（弾薬などを保持する基準ボーン）
	RightEye,
	UpperBody, UpperBody2, Neck, Head, Eyes,
	LeftShoulderP, LeftHandTwist,
	RightShoulderP, RightHandTwist,
	LeftThumb0, LeftThumb1, LeftThumb2,
	LeftIndex0, LeftIndex1, LeftIndex2, LeftIndex3,
	LeftMiddle0, LeftMiddle1, LeftMiddle2, LeftMiddle3,
	LeftRing0, LeftRing1, LeftRing2, LeftRing3,
	LeftLittle0, LeftLittle1, LeftLittle2, LeftLittle3,
	RightThumb0, RightThumb1, RightThumb2,
	RightIndex1, RightIndex2, RightIndex3,
	RightMiddle0, RightMiddle1, RightMiddle2, RightMiddle3,
	RightRing0, RightRing1, RightRing2, RightRing3,
	RightLittle0, RightLittle1, RightLittle2, RightLittle3,
	Dummy, // 腕IKダミー（リグ側での銃の基準位置）
	Max,
};
// CharaBoneに対応するPMXモデル上の日本語ボーン名
static constexpr const char* CharaBoneName[static_cast<size_t>(CharaBone::Max)] = {
	"センター",
	"SlingPos", "SlingZVec", "SlingYVec",
	"右腕", "右ひじ", "右手首",
	"左腕", "左ひじ", "左手首",
	"左手外部親", "右手外部親",
	"右目",
	"上半身", "上半身2", "首", "頭", "両目",
	"左肩P", "左手捩",
	"右肩P", "右手捩",
	"左親指０", "左親指１", "左親指２",
	"左人指０", "左人指１", "左人指２", "左人指３",
	"左中指０", "左中指１", "左中指２", "左中指３",
	"左薬指０", "左薬指１", "左薬指２", "左薬指３",
	"左小指０", "左小指１", "左小指２", "左小指３",
	"右親指０", "右親指１", "右親指２",
	"右人指１", "右人指２", "右人指３",
	"右中指０", "右中指１", "右中指２", "右中指３",
	"右薬指０", "右薬指１", "右薬指２", "右薬指３",
	"右小指０", "右小指１", "右小指２", "右小指３",
	"腕IKダミー",
};

// 描画対象メインキャラクター（プロシージャルIK・カスタムモーション再生・リグからのモーションベイクを担当）
class Chara : public ModelBase<CharaBone> {
public:
	static constexpr size_t kBaseAnimIndex = 13; // ベースポーズ用アニメーションインデックス

	Gun gun;

	std::array<Ammo, 4> ammo;
	std::array<Util::Matrix4x4, 4> m_ammoEasingMat;

	float m_ADSPer{ 0.f };
	Util::Matrix4x4 m_CamMat;

	std::vector<Util::Matrix4x4> m_CharaBoneEasingMat;
	std::vector<Util::Matrix4x4> m_GunBoneEasingMat;
	Util::Matrix4x4 m_CharaRightHandEasingMat;
	Util::Matrix4x4 m_CharaLeftHandEasingMat;

	std::unique_ptr<EventManager> eventManager;
private:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(CharaBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return CharaBoneName[targetId]; }
private:
	// キャラの胸元スリング位置・向きから銃を吊るす際のワールド行列を算出
	const auto GetSlingMat() const noexcept {
		Util::VECTOR3D pos = GetBoneWorldMat(CharaBone::SlingPos).pos();
		Util::VECTOR3D yVec = GetBoneWorldMat(CharaBone::SlingYVec).pos() - pos;
		Util::VECTOR3D zVec = GetBoneWorldMat(CharaBone::SlingZVec).pos() - pos;
		return Util::Matrix4x4::Axis1(yVec.normalized(), zVec.normalized() * -1.f, pos);
	}
public:
	const auto GetCamMat() const noexcept { return m_CamMat; }
public:
	void CalcADS(bool isADS) {
		Util::Easing(&m_ADSPer, isADS ? 1.f : 0.f, 0.9f);
	}
	// 全ボーンのローカル行列および指アニメーションのブレンド率をモデルへ反映
	void ApplyFrame(const CharaMotion& charaMotion, float frame) {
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
		m_CamMat = Util::Lerp(GetBoneWorldMat(CharaBone::RightEye), gun.GetBoneWorldMat(GunBone::EyePos), m_ADSPer);
	}
public:
	void SetCharaMotion(CharaAnim charaAnim) {
		eventManager->SetCharaMotion(charaAnim, this);
	}
public:
	void LoadChara() noexcept {
		Load("data/Model/Main/model.pmx");
		gun.Load("data/Model/Mod870/model.pmx");
		for (auto& a : ammo) {
			a.Load("data/Model/Ammo/model.pmx");
		}
	}
	void Init() noexcept {
		eventManager = std::make_unique<EventManager>(this);
		SetCharaMotion(CharaAnim::Ready);
	}
	void Update() noexcept {
		if (eventManager->GetNowEvent()) {
			eventManager->Update(this);
			//モデルに反映
			CalcADS(eventManager->GetNowEvent()->GetAnimType() == CharaAnim::ADS);
			ApplyFrame(eventManager->GetNowEvent()->GetCharaMotion(), eventManager->GetCurrentFrame());
			//弾の座標を渡す
			for (auto& a : ammo) {
				std::string Name = "AmmoMat" + std::to_string(&a - &ammo.front());
				auto& easing = m_ammoEasingMat.at(&a - &ammo.front());
				Util::Easing(&easing, eventManager->GetNowEvent()->GetCharaMotion().m_motionList.GetNow(Name, eventManager->GetCurrentFrame()).GetLocalMatrix(), 0.75f);
				a.model.SetMatrix(easing * gun.model.GetMatrix());
			}
		}
	}

	void Draw() noexcept {
		for (const auto& a : ammo) { a.model.DrawModel(); }
		gun.model.DrawModel();
		model.DrawModel();
	}
};
