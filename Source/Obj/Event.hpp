#pragma once

#include "Chara.h"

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

	virtual void OnPressADSButton(Chara*) {}
	virtual void OnReleaseADSButton(Chara*) {}

	virtual void OnTriggerShotButton(Chara*) {}
	virtual void OnReleaseShotButton(Chara*) {}

	virtual void OnWatchButton(Chara*) {}

	virtual void OnTriggerReloadButton(Chara*) {}

	virtual void OnTriggerChangeWeaponButton(Chara*) {}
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
	void ChangeMotion(CharaAnim charaAnim, Chara* pChara) {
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
		if (Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::Aim)) {
			m_pNowEvent->OnPressADSButton(pChara);
		}
		if (Util::KeyParam::Instance()->GetBattleKeyRelease(Util::EnumBattle::Aim)) {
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

		if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::ChangeWeapon)) {
			m_pNowEvent->OnTriggerChangeWeaponButton(pChara);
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