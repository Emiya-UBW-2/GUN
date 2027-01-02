#include "Event.hpp"



template<CharaAnim T>
EventBase<T>::EventBase(const Chara* pChara) : IEventBase(pChara) {
	std::string Path = "data/anim/";
	Path += EnumCharaAnimName[static_cast<size_t>(T)];
	m_Motion.LoadDat(Path, pChara);
}

//イベント
class EventWait : public EventBase<CharaAnim::Wait> {
public:
	using EventBase<CharaAnim::Wait>::EventBase;
	virtual ~EventWait() {}
public:
	void OnTriggerShotButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Punch);
	}
	void OnTriggerChangeWeaponButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Ready);
	}
	void OnStartRun(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::WaitRun);
	}
	void OnWatchButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::WaitGlove);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Wait);
	}
};
class EventWaitRun : public EventBase<CharaAnim::WaitRun> {
public:
	using EventBase<CharaAnim::WaitRun>::EventBase;
	virtual ~EventWaitRun() {}
public:
	void OnTriggerShotButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Punch);
	}
	void OnTriggerChangeWeaponButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Ready);
	}
	void OnEndRun(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Wait);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::WaitRun);
	}
};

class EventPunch : public EventBase<CharaAnim::Punch> {
public:
	using EventBase<CharaAnim::Punch>::EventBase;
	virtual ~EventPunch() {}
public:
	void OnTriggerShotButton(Chara* pChara) override {
		float Frame = pChara->GetEventManager()->GetCurrentFrame();
		if (6.f <= Frame && Frame <= 16.f) {
			pChara->ChangeCharaMotion(CharaAnim::Punch2);
		}
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Wait);
	}
};
class EventPunch2 : public EventBase<CharaAnim::Punch2> {
public:
	using EventBase<CharaAnim::Punch2>::EventBase;
	virtual ~EventPunch2() {}
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Wait);
	}
};

class EventWaitGlove : public EventBase<CharaAnim::WaitGlove> {
public:
	using EventBase<CharaAnim::WaitGlove>::EventBase;
	virtual ~EventWaitGlove() {}
public:
	void OnTriggerShotButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Punch);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Wait);
	}
};
class EventReady : public EventBase<CharaAnim::Ready> {
public:
	using EventBase<CharaAnim::Ready>::EventBase;
	virtual ~EventReady() {}
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
};

class EventAway : public EventBase<CharaAnim::Away> {
public:
	using EventBase<CharaAnim::Away>::EventBase;
	virtual ~EventAway() {}
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Wait);
	}
};

class EventADS : public EventBase<CharaAnim::ADS> {
public:
	using EventBase<CharaAnim::ADS>::EventBase;
	virtual ~EventADS() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetCanShot(true);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::ADS);
	}
	void OnReleaseADSButton(Chara* pChara) override {
		pChara->SetIsADS(false);
		pChara->SetCanShot(false);
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
	void OnStartRun(Chara* pChara) override {
		pChara->SetIsADS(false);
		pChara->ChangeCharaMotion(CharaAnim::GunRun);
	}
	void OnTriggerShotButton(Chara* pChara) override {
		if (pChara->GetAmmoCount() > 0) {
			pChara->Shot();
			if (pChara->GetAmmoCount() > 0) {
				pChara->ChangeCharaMotion(CharaAnim::Cock);
			}
		}
	}
	void OnTriggerMeleeButton(Chara* pChara) override {
		pChara->SetCanShot(false);
		pChara->SetIsADS(false);
		pChara->ChangeCharaMotion(CharaAnim::GunPunch);
	}
	void OnTriggerReloadButton(Chara* pChara) override {
		pChara->StartReload();
	}
	void OnStartGunStack(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunStack);
	}
};

class EventAim : public EventBase<CharaAnim::Aim> {
public:
	using EventBase<CharaAnim::Aim>::EventBase;
	virtual ~EventAim() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetIsADS(false);
		pChara->SetCanShot(true);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
	void OnPressADSButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::ADS);
		pChara->SetIsADS(true);
	}
	void OnTriggerShotButton(Chara* pChara) override {
		if (pChara->GetAmmoCount() > 0) {
			pChara->Shot();
			if (pChara->GetAmmoCount() > 0) {
				pChara->ChangeCharaMotion(CharaAnim::Cock);
			}
		}
		else {
			pChara->StartReload();
		}
	}
	void OnTriggerMeleeButton(Chara* pChara) override {
		pChara->SetCanShot(false);
		pChara->ChangeCharaMotion(CharaAnim::GunPunch);
	}
	void OnStartRun(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunRun);
	}
	void OnWatchButton(Chara* pChara) override {
		pChara->SetCanShot(false);
		if (pChara->GetAmmoCount() > 0) {
			pChara->ChangeCharaMotion(CharaAnim::Watch);
		}
		else {
			pChara->ChangeCharaMotion(CharaAnim::WatchEmpry);
		}
	}
	void OnTriggerReloadButton(Chara* pChara) override {
		pChara->StartReload();
	}
	void OnTriggerChangeWeaponButton(Chara* pChara) override {
		pChara->SetCanShot(false);
		pChara->ChangeCharaMotion(CharaAnim::Away);
	}
	void OnStartGunStack(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunStack);
	}
	void OnEndGunStack(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
};
class EventGunPunch : public EventBase<CharaAnim::GunPunch> {
public:
	using EventBase<CharaAnim::GunPunch>::EventBase;
	virtual ~EventGunPunch() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetIsADS(false);
		pChara->SetCanShot(false);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
};

class EventGunStack : public EventBase<CharaAnim::GunStack> {
public:
	using EventBase<CharaAnim::GunStack>::EventBase;
	virtual ~EventGunStack() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetIsADS(false);
		pChara->SetCanShot(false);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunStack);
	}
	void OnTriggerShotButton(Chara* pChara) override {
		if (pChara->GetAmmoCount() == 0) {
			pChara->StartReload();
		}
	}
	void OnStartRun(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunRun);
	}
	void OnWatchButton(Chara* pChara) override {
		if (pChara->GetAmmoCount() > 0) {
			pChara->ChangeCharaMotion(CharaAnim::Watch);
		}
		else {
			pChara->ChangeCharaMotion(CharaAnim::WatchEmpry);
		}
	}
	void OnTriggerReloadButton(Chara* pChara) override {
		pChara->StartReload();
	}
	void OnTriggerChangeWeaponButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Away);
	}
	void OnEndGunStack(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
};

class EventGunRun : public EventBase<CharaAnim::GunRun> {
public:
	using EventBase<CharaAnim::GunRun>::EventBase;
	virtual ~EventGunRun() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetCanShot(false);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunRun);
	}
	void OnEndRun(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerReloadButton(Chara* pChara) override {
		pChara->StartReload();
	}
	void OnTriggerChangeWeaponButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Away);
	}
};

class EventLoad1Empty : public EventBase<CharaAnim::Load1Empty> {
public:
	using EventBase<CharaAnim::Load1Empty>::EventBase;
	virtual ~EventLoad1Empty() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetIsADS(false);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->AddAmmoCount(1);
		if (pChara->GetAmmoCount() < pChara->GetAmmoLimit()) {
			pChara->ChangeCharaMotion(CharaAnim::Load1ing);
		}
		else {
			pChara->ChangeCharaMotion(CharaAnim::Load1End);
		}
	}
};
class EventLoad1Start : public EventBase<CharaAnim::Load1Start> {
public:
	using EventBase<CharaAnim::Load1Start>::EventBase;
	virtual ~EventLoad1Start() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetIsADS(false);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Load1ing);
	}
};

class EventLoad1ing : public EventBase<CharaAnim::Load1ing> {
	bool m_IsCancel = false;
public:
	using EventBase<CharaAnim::Load1ing>::EventBase;
	virtual ~EventLoad1ing() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		m_IsCancel = false;
	}
	void OnTriggerShotButton(Chara* pChara) override {
		m_IsCancel = true;
	}
	void OnTriggerMeleeButton(Chara* pChara) override {
		m_IsCancel = true;
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->AddAmmoCount(1);
		if (pChara->GetAmmoCount() == pChara->GetAmmoLimit() || m_IsCancel) {
			m_IsCancel = false;
			pChara->ChangeCharaMotion(CharaAnim::Load1End);
		}
		else {
			pChara->ChangeCharaMotion(CharaAnim::Load1ing);
		}
	}
};
class EventLoad1End : public EventBase<CharaAnim::Load1End> {
public:
	using EventBase<CharaAnim::Load1End>::EventBase;
	virtual ~EventLoad1End() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetCanShot(true);
	}
	void OnPressADSButton(Chara* pChara) override {
		pChara->SetIsADS(true);
		pChara->ChangeCharaMotion(CharaAnim::ADS);
	}
	void OnReleaseADSButton(Chara* pChara) override {
		pChara->SetIsADS(false);
	}
	void OnStartRun(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunRun);
	}
	void OnEndAnimation(Chara* pChara) override {
		if (pChara->GetIsADS()) {
			pChara->ChangeCharaMotion(CharaAnim::ADS);
		}
		else {
			pChara->ChangeCharaMotion(CharaAnim::Aim);
		}
	}
};

class EventLoad2Empty : public EventBase<CharaAnim::Load2Empty> {
public:
	using EventBase<CharaAnim::Load2Empty>::EventBase;
	virtual ~EventLoad2Empty() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetIsADS(false);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->AddAmmoCount(1);
		if (pChara->GetAmmoCount() < pChara->GetAmmoLimit()) {
			pChara->ChangeCharaMotion(CharaAnim::Load2ing);
		}
		else {
			pChara->ChangeCharaMotion(CharaAnim::Load2End);
		}
	}
};
class EventLoad2Start : public EventBase<CharaAnim::Load2Start> {
public:
	using EventBase<CharaAnim::Load2Start>::EventBase;
	virtual ~EventLoad2Start() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetIsADS(false);
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Load2ing);
	}
};

class EventLoad2ing : public EventBase<CharaAnim::Load2ing> {
	bool m_IsCancel = false;
public:
	using EventBase<CharaAnim::Load2ing>::EventBase;
	virtual ~EventLoad2ing() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		m_IsCancel = false;
	}
	void OnTriggerShotButton(Chara* pChara) override {
		m_IsCancel = true;
	}
	void OnTriggerMeleeButton(Chara* pChara) override {
		m_IsCancel = true;
	}
	void OnEndAnimation(Chara* pChara) override {
		pChara->AddAmmoCount(2);
		if (pChara->GetAmmoCount() == pChara->GetAmmoLimit() || m_IsCancel) {
			m_IsCancel = false;
			pChara->ChangeCharaMotion(CharaAnim::Load2End);
		}
		else {
			pChara->ChangeCharaMotion(CharaAnim::Load2ing);
		}
	}
};
class EventLoad2End : public EventBase<CharaAnim::Load2End> {
public:
	using EventBase<CharaAnim::Load2End>::EventBase;
	virtual ~EventLoad2End() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		pChara->SetCanShot(true);
	}
	void OnPressADSButton(Chara* pChara) override {
		pChara->SetIsADS(true);
		pChara->ChangeCharaMotion(CharaAnim::ADS);
	}
	void OnReleaseADSButton(Chara* pChara) override {
		pChara->SetIsADS(false);
	}
	void OnStartRun(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunRun);
	}
	void OnEndAnimation(Chara* pChara) override {
		if (pChara->GetIsADS()) {
			pChara->ChangeCharaMotion(CharaAnim::ADS);
		}
		else {
			pChara->ChangeCharaMotion(CharaAnim::Aim);
		}
	}
};

class EventCock : public EventBase<CharaAnim::Cock> {
	bool m_IsReserveReload = false;
public:
	using EventBase<CharaAnim::Cock>::EventBase;
	virtual ~EventCock() {}
public:
	void OnStartAnimation(Chara* pChara) override {
		m_IsReserveReload = false;
	}
	void OnTriggerReloadButton(Chara* pChara) override {
		m_IsReserveReload = true;
	}
	void OnPressADSButton(Chara* pChara) override {
		pChara->SetIsADS(true);
	}
	void OnReleaseADSButton(Chara* pChara) override {
		pChara->SetIsADS(false);
	}
	void OnEndAnimation(Chara* pChara) override {
		if (m_IsReserveReload) {
			if (pChara->StartReload()) {
				pChara->SetIsADS(false);
				m_IsReserveReload = false;
				return;
			}
		}
		//
		if (pChara->GetIsADS()) {
			pChara->ChangeCharaMotion(CharaAnim::ADS);
		}
		else {
			pChara->ChangeCharaMotion(CharaAnim::Aim);
		}
	}
};

class EventWatch : public EventBase<CharaAnim::Watch> {
public:
	using EventBase<CharaAnim::Watch>::EventBase;
	virtual ~EventWatch() {}
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerShotButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerMeleeButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunPunch);
	}
};

class EventWatchEmpry : public EventBase<CharaAnim::WatchEmpry> {
public:
	using EventBase<CharaAnim::WatchEmpry>::EventBase;
	virtual ~EventWatchEmpry() {}
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerShotButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerMeleeButton(Chara* pChara) override {
		pChara->ChangeCharaMotion(CharaAnim::GunPunch);
	}
};

EventManager::EventManager(const Chara* pChara) {
	// datのモーションデータのロード
	m_CharaMotionList.clear();
	m_CharaMotionList.emplace_back(std::make_unique<EventADS>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventAim>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventAway>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad1Empty>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad1Start>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad1ing>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad1End>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad2Empty>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad2Start>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad2ing>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad2End>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventReady>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventWait>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventWaitGlove>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventWaitRun>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventCock>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventWatch>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventWatchEmpry>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventGunRun>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventGunStack>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventPunch>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventPunch2>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventGunPunch>(pChara));
}

void EventManager::Update(Chara* pChara) {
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
	if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Melee)) {
		m_pNowEvent->OnTriggerMeleeButton(pChara);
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

	if (pChara->GetIsRun()) {
		m_pNowEvent->OnStartRun(pChara);
	}
	else {
		m_pNowEvent->OnEndRun(pChara);
	}

	if (pChara->GetIsGunStack()) {
		m_pNowEvent->OnStartGunStack(pChara);
	}
	else {
		m_pNowEvent->OnEndGunStack(pChara);
	}
	// フレーム進行
	m_CurrentFrame += 30.f * DeltaTime * m_MotionSpeed;
	const float totalTime = static_cast<float>(m_pNowEvent->GetCharaMotion().GetAnimTotalTime());

	// 終了判定
	if (m_CurrentFrame >= totalTime) {
		m_CurrentFrame = totalTime;
		m_pNowEvent->OnEndAnimation(pChara);
	}
}