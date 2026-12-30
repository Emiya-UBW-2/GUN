#include "Gun.h"

#include "ObjectPool.hpp"

void Gun::AddCart() noexcept {
	for (int loop = 0; loop < 4; ++loop) {
		if (!m_Ammo.at(loop).m_ptr) {
			m_Ammo.at(loop).m_ptr = ObjectPool::Instance()->AcquireOrCreate<Ammo>(ObjectType::AnimAmmo, "data/Model/Ammo/model.mv1");

			auto pos = GetBoneWorldMat(GunBone::Case);
			m_Ammo.at(loop).m_ptr->model.SetMatrix(pos);
			m_Ammo.at(loop).m_Vec = (GetBoneWorldMat(GunBone::CaseVec).pos() - pos.pos()).normalized() * 20.f / 60.f;
			m_Ammo.at(loop).m_RotAxis = Util::VECTOR3D::Cross(m_Ammo.at(loop).m_Vec, pos.zvec()).normalized();
			m_Ammo.at(loop).m_Timer = 3.f;
			return;
		}
	}
}

void Gun::Update() noexcept {
	//弾の座標を渡す
	for (int loop = 0; loop < 4; ++loop) {
		if (!m_Ammo.at(loop).m_ptr) { continue; }
		auto Mat = m_Ammo.at(loop).m_ptr->model.GetMatrix();
		{
			m_Ammo.at(loop).m_Vec.y -= GravAccel;
			Util::VECTOR3D PosBase = Mat.pos();
			for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
				if (cols.second != 1) { continue; }
				Util::VECTOR3D PosBuffer = PosBase;
				auto Ret = cols.first->CollCheck_Line(PosBase, PosBase + m_Ammo.at(loop).m_Vec);
				if (Ret.HitFlag == TRUE) {
					PosBase = Ret.HitPosition;
					m_Ammo.at(loop).m_Vec = Util::VECTOR3D::Reflect(m_Ammo.at(loop).m_Vec, Ret.Normal) * 0.5f;
					if (m_backGround && PosBase.y <= 0.58f) {
						m_backGround->waveTex.AddWave(PosBase, 1.f, 1.f);
					}
				}
			}
			Mat = Mat.rotation() * Util::Matrix4x4::Mtrans(PosBase);
		}
		Mat =
			Util::Matrix4x4::RotAxis(m_Ammo.at(loop).m_RotAxis, Util::deg2rad(300.f / 60.f)) *
			Mat *
			Util::Matrix4x4::Mtrans(m_Ammo.at(loop).m_Vec);
		m_Ammo.at(loop).m_ptr->model.SetMatrix(Mat);
		m_Ammo.at(loop).m_Timer -= 1.f / 60.f;
		if (m_Ammo.at(loop).m_Timer < 0.f) {
			ObjectPool::Instance()->Sub(m_Ammo.at(loop).m_ptr);
			m_Ammo.at(loop).m_ptr = nullptr;
		}
	}
}
