#include "Event.hpp"

//イベント
class EventReady : public EventBase<CharaAnim::Ready> {
public:
	using EventBase<CharaAnim::Ready>::EventBase;
	virtual ~EventReady() = default;
public:
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventAway : public EventBase<CharaAnim::Away> {
public:
	using EventBase<CharaAnim::Away>::EventBase;
	virtual ~EventAway() = default;
public:
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Ready);
	}
};

class EventADS : public EventBase<CharaAnim::ADS> {
public:
	using EventBase<CharaAnim::ADS>::EventBase;
	virtual ~EventADS() = default;
public:
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::ADS);
	}
	void OnReleaseADSButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerShotButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Cock);
	}
	void OnTriggerReloadButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Load1);//Load2とランダム
	}
};

class EventAim : public EventBase<CharaAnim::Aim> {
public:
	using EventBase<CharaAnim::Aim>::EventBase;
	virtual ~EventAim() = default;
public:
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerADSButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::ADS);
	}
	void OnTriggerShotButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Cock);
	}
	void OnWatchButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Watch);
	}
	void OnTriggerReloadButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Load2);//Load2とランダム
	}
};

class EventLoad1 : public EventBase<CharaAnim::Load1> {
public:
	using EventBase<CharaAnim::Load1>::EventBase;
	virtual ~EventLoad1() = default;
public:
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventLoad2 : public EventBase<CharaAnim::Load2> {
public:
	using EventBase<CharaAnim::Load2>::EventBase;
	virtual ~EventLoad2() = default;
public:
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventCock : public EventBase<CharaAnim::Cock> {
public:
	using EventBase<CharaAnim::Cock>::EventBase;
	virtual ~EventCock() = default;
public:
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventWatch : public EventBase<CharaAnim::Watch> {
public:
	using EventBase<CharaAnim::Watch>::EventBase;
	virtual ~EventWatch() = default;
public:
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerShotButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Cock);//撃ってキャンセル
	}
};

EventManager::EventManager(const Chara& chara) {
	// datのモーションデータのロード
	m_CharaMotionList.clear();
	m_CharaMotionList.emplace_back(std::make_unique<EventADS>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventAim>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventAway>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad1>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad2>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventReady>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventCock>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventWatch>(chara));
	// 初期イベントの指定
	SetCharaMotion(CharaAnim::Ready);
}
