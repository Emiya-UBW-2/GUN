#include "Chara.h"

template<CharaAnim T>
EventBase<T>::EventBase(const Chara* pChara) : IEventBase(pChara) {
	std::string Path = "data/anim/";
	Path += EnumCharaAnimName[static_cast<size_t>(T)];
	m_Motion.LoadDat(Path);

	// ロードしたモーション名とキャラクター側のボーンインデックスを紐付け
	for (auto& track : m_Motion.m_motionList.m_tracks) {
		track.targetId = pChara->FindBoneIndexByName(track.name);
	}
	for (auto& track : m_Motion.m_gunMotionList.m_tracks) {
		track.targetId = pChara->gun.FindBoneIndexByName(track.name);
	}
}

//イベント
class EventReady : public EventBase<CharaAnim::Ready> {
public:
	using EventBase<CharaAnim::Ready>::EventBase;
	virtual ~EventReady() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Aim, pManager);
	}
};

class EventAway : public EventBase<CharaAnim::Away> {
public:
	using EventBase<CharaAnim::Away>::EventBase;
	virtual ~EventAway() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Ready, pManager);
	}
};

class EventADS : public EventBase<CharaAnim::ADS> {
public:
	using EventBase<CharaAnim::ADS>::EventBase;
	virtual ~EventADS() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::ADS, pManager);
	}
	void OnReleaseADSButton(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Aim, pManager);
	}
	void OnTriggerShotButton(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Cock, pManager);
	}
	void OnTriggerReloadButton(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Load1Empty, pManager);//Load2とランダム
	}
};

class EventAim : public EventBase<CharaAnim::Aim> {
public:
	using EventBase<CharaAnim::Aim>::EventBase;
	virtual ~EventAim() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Aim, pManager);
	}
	void OnTriggerADSButton(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::ADS, pManager);
	}
	void OnTriggerShotButton(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Cock, pManager);
	}
	void OnWatchButton(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Watch, pManager);
	}
	void OnTriggerReloadButton(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Load1Empty, pManager);//Load2とランダム
	}
};

class EventLoad1Empty : public EventBase<CharaAnim::Load1Empty> {
public:
	using EventBase<CharaAnim::Load1Empty>::EventBase;
	virtual ~EventLoad1Empty() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Load1ing, pManager);
	}
};
class EventLoad1ing : public EventBase<CharaAnim::Load1ing> {
public:
	using EventBase<CharaAnim::Load1ing>::EventBase;
	virtual ~EventLoad1ing() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Load1End, pManager);
	}
};
class EventLoad1End : public EventBase<CharaAnim::Load1End> {
public:
	using EventBase<CharaAnim::Load1End>::EventBase;
	virtual ~EventLoad1End() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Aim, pManager);
	}
};

class EventLoad2 : public EventBase<CharaAnim::Load2> {
public:
	using EventBase<CharaAnim::Load2>::EventBase;
	virtual ~EventLoad2() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Aim, pManager);
	}
};

class EventCock : public EventBase<CharaAnim::Cock> {
public:
	using EventBase<CharaAnim::Cock>::EventBase;
	virtual ~EventCock() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Aim, pManager);
	}
};

class EventWatch : public EventBase<CharaAnim::Watch> {
public:
	using EventBase<CharaAnim::Watch>::EventBase;
	virtual ~EventWatch() = default;
public:
	void OnEndAnimation(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Aim, pManager);
	}
	void OnTriggerShotButton(Chara* pManager) override {
		pManager->eventManager->SetCharaMotion(CharaAnim::Cock, pManager);//撃ってキャンセル
	}
};

EventManager::EventManager(const Chara* pChara) {
	// datのモーションデータのロード
	m_CharaMotionList.clear();
	m_CharaMotionList.emplace_back(std::make_unique<EventADS>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventAim>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventAway>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad1Empty>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad1ing>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad1End>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventLoad2>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventReady>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventCock>(pChara));
	m_CharaMotionList.emplace_back(std::make_unique<EventWatch>(pChara));
}
