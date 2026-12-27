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
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventAway : public EventBase<CharaAnim::Away> {
public:
	using EventBase<CharaAnim::Away>::EventBase;
	virtual ~EventAway() = default;
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Ready);
	}
};

class EventADS : public EventBase<CharaAnim::ADS> {
public:
	using EventBase<CharaAnim::ADS>::EventBase;
	virtual ~EventADS() = default;
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::ADS);
	}
	void OnReleaseADSButton(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerShotButton(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Cock);
	}
	void OnTriggerReloadButton(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Load1Empty);//Load2とランダム
	}
};

class EventAim : public EventBase<CharaAnim::Aim> {
public:
	using EventBase<CharaAnim::Aim>::EventBase;
	virtual ~EventAim() = default;
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerADSButton(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::ADS);
	}
	void OnTriggerShotButton(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Cock);
	}
	void OnWatchButton(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Watch);
	}
	void OnTriggerReloadButton(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Load1Empty);//Load2とランダム
	}
};

class EventLoad1Empty : public EventBase<CharaAnim::Load1Empty> {
public:
	using EventBase<CharaAnim::Load1Empty>::EventBase;
	virtual ~EventLoad1Empty() = default;
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Load1ing);
	}
};
class EventLoad1ing : public EventBase<CharaAnim::Load1ing> {
public:
	using EventBase<CharaAnim::Load1ing>::EventBase;
	virtual ~EventLoad1ing() = default;
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Load1End);
	}
};
class EventLoad1End : public EventBase<CharaAnim::Load1End> {
public:
	using EventBase<CharaAnim::Load1End>::EventBase;
	virtual ~EventLoad1End() = default;
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventLoad2 : public EventBase<CharaAnim::Load2> {
public:
	using EventBase<CharaAnim::Load2>::EventBase;
	virtual ~EventLoad2() = default;
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventCock : public EventBase<CharaAnim::Cock> {
public:
	using EventBase<CharaAnim::Cock>::EventBase;
	virtual ~EventCock() = default;
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Aim);
	}
};

class EventWatch : public EventBase<CharaAnim::Watch> {
public:
	using EventBase<CharaAnim::Watch>::EventBase;
	virtual ~EventWatch() = default;
public:
	void OnEndAnimation(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Aim);
	}
	void OnTriggerShotButton(Chara* pChara) override {
		pChara->SetCharaMotion(CharaAnim::Cock);//撃ってキャンセル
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

void Chara::SetCharaMotion(CharaAnim charaAnim) {
	eventManager->SetCharaMotion(charaAnim, this);
}
void Chara::Init() noexcept {
	eventManager = std::make_unique<EventManager>(this);
	SetCharaMotion(CharaAnim::Ready);
}

void Chara::Update() noexcept {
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