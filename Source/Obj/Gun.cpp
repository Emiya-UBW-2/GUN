#include "Gun.h"

#include "ObjectPool.hpp"

void Gun::AddCart() noexcept {
	auto* pAmmo = ObjectPool::Instance()->AcquireOrCreate<EmptyAmmo>(ObjectType::EmptyAmmo, "data/Model/Ammo/model.mv1");
	pAmmo->SetBackGround(m_backGround);
	pAmmo->SetEffectControl(m_EffectControl);
	pAmmo->Set(GetBoneWorldMat(GunBone::Case), GetBoneWorldMat(GunBone::CaseVec));
}

void Gun::AddBullet() noexcept {
	for (int loop = 0; loop < 8; ++loop) {
		auto* pBullet = ObjectPool::Instance()->AcquireOrCreate<Bullet>(ObjectType::Bullet, "");
		pBullet->SetBackGround(m_backGround);
		pBullet->SetEffectControl(m_EffectControl);
		Util::Matrix4x4 Random =
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad(Util::GetRandf(3.f))) *
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(Util::GetRandf(3.f)));
		pBullet->Set(Random * GetBoneWorldMat(GunBone::Muzzle));
	}
}
