#pragma once

#include "../Util/SceneBase.hpp"

#include "../Util/Key.hpp"
#include "../Chara.h"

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

class EventManager;

class IEventBase {
public:
	CharaMotion m_Motion;
public:
	const auto& GetCharaMotion() const noexcept { return m_Motion; }
public:
	IEventBase(const Chara& chara) {}
	virtual ~IEventBase() = default;
public:
	virtual void OnStartAnimation(EventManager*) {}
	virtual void OnEndAnimation(EventManager*) {}
	virtual void OnTriggerADSButton(EventManager*) {}
	virtual void OnReleaseADSButton(EventManager*) {}
	virtual void OnTriggerShotButton(EventManager*) {}
	virtual void OnReleaseShotButton(EventManager*) {}
	virtual void OnWatchButton(EventManager*) {}
	virtual void OnTriggerReloadButton(EventManager*) {}
public:
	virtual CharaAnim GetAnimType() const = 0;
};

template<CharaAnim T>
class EventBase : public IEventBase {
public:
	static constexpr CharaAnim AnimType = T;
	CharaAnim GetAnimType() const override { return T; }
public:
	EventBase(const Chara& chara) : IEventBase(chara) {
		std::string Path = "data/anim/";
		Path += EnumCharaAnimName[static_cast<size_t>(T)];
		m_Motion.LoadDat(Path);

		// ロードしたモーション名とキャラクター側のボーンインデックスを紐付け
		for (auto& track : m_Motion.m_motionList.m_tracks) {
			track.targetId = chara.FindBoneIndexByName(track.name);
		}
		for (auto& track : m_Motion.m_gunMotionList.m_tracks) {
			track.targetId = chara.gun.FindBoneIndexByName(track.name);
		}
	}
	virtual ~EventBase() = default;
};

class EventManager {
	std::vector<std::unique_ptr<IEventBase>> m_CharaMotionList;
	IEventBase* m_pNowEvent{ nullptr };
	float m_CurrentFrame = 0.f;
public:
	EventManager(const Chara& chara);
	virtual ~EventManager() = default;
public:
	const auto& GetCurrentFrame() const noexcept { return static_cast<float>(static_cast<int>(m_CurrentFrame)); }
	const auto* GetNowEvent() const noexcept { return m_pNowEvent; }
public:
	void SetCharaMotion(CharaAnim charaAnim) {
		m_CurrentFrame = 0.f;
		m_pNowEvent = nullptr;
		for (auto& motion : m_CharaMotionList) {
			if (motion && motion->GetAnimType() == charaAnim) {
				m_pNowEvent = motion.get();
				m_pNowEvent->OnStartAnimation(this);
				return;
			}
		}
	}
public:
	void Update() {
		if (!m_pNowEvent) return;
		//割り込み
		if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Aim)) {
			m_pNowEvent->OnTriggerADSButton(this);
		}
		if (Util::KeyParam::Instance()->GetBattleKeyReleaseTrigger(Util::EnumBattle::Aim)) {
			m_pNowEvent->OnReleaseADSButton(this);
		}
		if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Attack)) {
			m_pNowEvent->OnTriggerShotButton(this);
		}
		if (Util::KeyParam::Instance()->GetBattleKeyReleaseTrigger(Util::EnumBattle::Attack)) {
			m_pNowEvent->OnReleaseShotButton(this);
		}

		if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Watch)) {
			m_pNowEvent->OnWatchButton(this);
		}

		if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Reload)) {
			m_pNowEvent->OnTriggerReloadButton(this);
		}
		// フレーム進行
		m_CurrentFrame += 30.f / 60.f;
		const float totalTime = static_cast<float>(m_pNowEvent->GetCharaMotion().GetAnimTotalTime());

		// 終了判定
		if (m_CurrentFrame >= totalTime) {
			m_CurrentFrame = totalTime;
			m_pNowEvent->OnEndAnimation(this);
		}
	}
};
