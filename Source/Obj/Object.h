#pragma once

#include "ObjBase.h"
#include "ObjectPool.hpp"
#include "../Game/GameBackGround.hpp"
#include "../Util/EffekseerEffectHandle.hpp"

// 弾薬・空薬莢モデルクラス
class Object : public ModelBase <size_t> {
	bool IsBreak = false;
	float	m_Timer{};
	Util::VECTOR3D	m_RotAxis;
	Util::VECTOR3D	m_Vec;
	BackGround* m_backGround{};
	Util::EffectControl* m_EffectControl{};
private:
	size_t GetBoneNum() const noexcept override { return 0; }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return nullptr; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::Object; }
public:
	void Set(const Util::Matrix4x4& CartMat) {
		model.SetMatrix(CartMat);
		m_Timer = 3.f;
		IsBreak = false;
	}
	void SetBackGround(BackGround* ptr) { m_backGround = ptr; }
	void SetEffectControl(Util::EffectControl* ptr) { m_EffectControl = ptr; }
public:
	void Update() noexcept override {
		/*
		auto Mat = model.GetMatrix();
		{
			m_Vec.y -= GravAccel;
			Util::VECTOR3D PosBase = Mat.pos();
			for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
				if (cols.second != 1) { continue; }
				Util::VECTOR3D PosBuffer = PosBase;
				auto Ret = cols.first->CollCheck_Line(PosBase, PosBase + m_Vec);
				if (Ret.HitFlag == TRUE) {
					PosBase = Ret.HitPosition;
					m_Vec = Util::VECTOR3D::Reflect(m_Vec, Ret.Normal) * 0.5f;
					if (m_backGround && PosBase.y <= 0.58f) {
						m_backGround->waveTex.AddWave(PosBase, 1.f, 1.f);
					}
				}
			}
			Mat = Mat.rotation() * Util::Matrix4x4::Mtrans(PosBase);
		}
		Mat =
			Util::Matrix4x4::RotAxis(m_RotAxis, Util::deg2rad(300.f / 60.f)) *
			Mat *
			Util::Matrix4x4::Mtrans(m_Vec);
		model.SetMatrix(Mat);

		m_Timer -= 1.f / 60.f;
		//*/
		if (m_Timer <= 0.f) {
			ObjectPool::Instance()->Sub(this);
		}
	}
};
