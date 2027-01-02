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
	virtual ~IEventBase() {}
public:
	virtual void OnStartAnimation(Chara*) {}
	virtual void OnEndAnimation(Chara*) {}

	virtual void OnPressADSButton(Chara*) {}
	virtual void OnReleaseADSButton(Chara*) {}

	virtual void OnTriggerShotButton(Chara*) {}
	virtual void OnReleaseShotButton(Chara*) {}

	virtual void OnTriggerMeleeButton(Chara*) {}

	virtual void OnStartRun(Chara*) {}
	virtual void OnEndRun(Chara*) {}

	virtual void OnStartGunStack(Chara*) {}
	virtual void OnEndGunStack(Chara*) {}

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
	virtual ~EventBase() {}
};

class EventManager {
	std::vector<std::unique_ptr<IEventBase>> m_CharaMotionList;
	IEventBase* m_pNowEvent{ nullptr };
	float m_CurrentFrame = 0.f;
	float m_MotionSpeed = 1.f;
public:
	EventManager(const Chara* pChara);
	virtual ~EventManager() {}
public:
	const auto& GetCurrentFrame() const noexcept { return m_CurrentFrame; }
	const auto* GetNowEvent() const noexcept { return m_pNowEvent; }
public:
	void SetMotionSpeed(float value) noexcept { m_MotionSpeed = value; }
public:
	void ChangeMotion(CharaAnim charaAnim, Chara* pChara) {
		m_CurrentFrame = 0.f;
		SetMotionSpeed(1.f);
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
	void Update(Chara* pChara);
};