#include "Event.hpp"

//イベント
class EventReady : public EventBase<CharaAnim::Ready> {
public:
	using EventBase<CharaAnim::Ready>::EventBase;
	virtual ~EventReady() = default;
public:
	void OnStartAnimation(EventManager* pManager) override {
	}
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventAway : public EventBase<CharaAnim::Away> {
public:
	using EventBase<CharaAnim::Away>::EventBase;
	virtual ~EventAway() = default;
public:
	void OnStartAnimation(EventManager* pManager) override {
	}
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Ready);
	}
};

class EventAim : public EventBase<CharaAnim::Aim> {
public:
	using EventBase<CharaAnim::Aim>::EventBase;
	virtual ~EventAim() = default;
public:
	void OnStartAnimation(EventManager* pManager) override {
	}
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerShotButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Shot);
	}
	void OnWatchButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Watch);
	}
	void OnTriggerReloadButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Load1);//Load2とランダム
	}
};

class EventLoad1 : public EventBase<CharaAnim::Load1> {
public:
	using EventBase<CharaAnim::Load1>::EventBase;
	virtual ~EventLoad1() = default;
public:
	void OnStartAnimation(EventManager* pManager) override {
	}
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventLoad2 : public EventBase<CharaAnim::Load2> {
public:
	using EventBase<CharaAnim::Load2>::EventBase;
	virtual ~EventLoad2() = default;
public:
	void OnStartAnimation(EventManager* pManager) override {
	}
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventShot : public EventBase<CharaAnim::Shot> {
public:
	using EventBase<CharaAnim::Shot>::EventBase;
	virtual ~EventShot() = default;
public:
	void OnStartAnimation(EventManager* pManager) override {
	}
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventWatch : public EventBase<CharaAnim::Watch> {
public:
	using EventBase<CharaAnim::Watch>::EventBase;
	virtual ~EventWatch() = default;
public:
	void OnStartAnimation(EventManager* pManager) override {
	}
	void OnEndAnimation(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerShotButton(EventManager* pManager) override {
		pManager->SetCharaMotion(CharaAnim::Shot);//撃ってキャンセル
	}
};

EventManager::EventManager(const Chara& chara) {
	// datのモーションデータのロード
	m_CharaMotionList.clear();
	m_CharaMotionList.emplace_back(std::make_unique<EventAim>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventAway>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad1>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad2>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventReady>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventShot>(chara));
	m_CharaMotionList.emplace_back(std::make_unique<EventWatch>(chara));
	// 初期イベントの指定
	SetCharaMotion(CharaAnim::Ready);
}
