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