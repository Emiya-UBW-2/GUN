#include "Ammo.h"

#include "BreakableObject.h"

void Bullet::End() noexcept {
	m_Timer = 0.f;//終わらせる
	m_Vec = Util::VECTOR3D::zero();
}

void Bullet::Update() noexcept {
	m_PrevPoint = m_Point;
	{
		m_Vec.y -= GravAccel;
		Util::VECTOR3D PosBase = m_Point + m_Vec;
		for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
			if (cols.second != 1) { continue; }
			auto Ret = cols.first->CollCheck_Line(m_Point, PosBase);
			if (Ret.HitFlag == TRUE) {
				PosBase = Ret.HitPosition;
				End();
				if (m_backGround && PosBase.y <= 0.58f) {
					m_backGround->waveTex.AddWave(PosBase, 1.f, 1.f);
					m_EffectControl->SetOnce_Any((Util::EffectControl::EffectID)Effect::ef_watersmoke, PosBase, Ret.Normal, 0.25f * Scale3DRate);
				}
				else {
					m_EffectControl->SetOnce_Any((Util::EffectControl::EffectID)Effect::ef_gndsmoke, PosBase, Ret.Normal, 0.1f * Scale3DRate);
					// 弾痕を追加（サイズ 0.25m、寿命 20秒）
					Util::PostPassEffect::Instance()->AddDecalParam(
						&m_backGround->GetHitGroundDecal(), // 読み込んだ弾痕テクスチャのポインタ
						PosBase,
						(PosBase - m_Point).normalized(),
						0.1f * Scale3DRate,
						20.0f
					);
				}
			}
		}
		for (auto& obj : Util::BreakableObjectStack::Instance()->GetList()) {
			if (!obj || obj->GetIsBreaking()) { continue; }
			auto Ret = obj->col.CollCheck_Line(m_Point, PosBase);
			if (Ret.HitFlag == TRUE) {
				obj->Hit((PosBase - m_Point).normalized());
				PosBase = Ret.HitPosition;
				End();
				if (m_backGround && PosBase.y <= 0.58f) {
					m_backGround->waveTex.AddWave(PosBase, 1.f, 1.f);
				}
			}
		}
		//
		m_Point = PosBase;
	}
	m_EffectControl->SetEffectPos((Util::EffectControl::EffectID)Effect::ef_bulletline, m_Point);

	m_Timer -= 1.f / 60.f;

	if (m_Timer <= 0.f) {
		ObjectPool::Instance()->Sub(this);
	}
}