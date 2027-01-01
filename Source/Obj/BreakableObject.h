#pragma once

#include "ObjBase.h"
#include "ObjectPool.hpp"
#include "../Game/GameBackGround.hpp"
#include "../Util/EffekseerEffectHandle.hpp"

// 弾薬・空薬莢モデルクラス
class BreakableObject : public ModelBase <size_t> {
	bool m_IsBreak = false;
	float	m_Timer{};
	Util::VECTOR3D	m_RotAxis;
	Util::VECTOR3D	m_Vec;
	BackGround* m_backGround{};
	Util::EffectControl* m_EffectControl{};
	int m_AnimSelect{};
public:
	Util::MV1	col;
private:
	size_t GetBoneNum() const noexcept override { return 0; }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return nullptr; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::BreakableObject; }

	const auto GetIsBreaking() const noexcept { return m_IsBreak; }
public:
	void SetMatrix(const Util::Matrix4x4& CartMat) {
		model.SetMatrix(CartMat);
		col.SetMatrix(CartMat);
		col.RefreshCollInfo();
	}
	void Set(const Util::Matrix4x4& CartMat) {
		SetMatrix(CartMat);
		m_Timer = 3.f;
		m_IsBreak = false;
	}
	void Hit(const Util::VECTOR3D& ShotVector) {
		if (m_IsBreak) { return; }
		auto Vec = model.GetMatrix().zvec(); Vec.y = 0.f; Vec = Vec.normalized();
		auto ShotVec = ShotVector; ShotVec.y = 0.f; ShotVec = ShotVec.normalized();
		auto rad = Util::rad2deg(Util::VECTOR3D::SignedAngle(Vec, ShotVec, Util::VECTOR3D::up()));
		if (-45.f < rad && rad <= 45.f) {
			model.SetMatrix(Util::Matrix4x4::RotVec2(Util::Matrix4x4::Vtrans(Vec, Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(0))), ShotVec) * model.GetMatrix());
			m_AnimSelect = 0;
		}
		if (45.f < rad && rad <= 135.f) {
			model.SetMatrix(Util::Matrix4x4::RotVec2(Util::Matrix4x4::Vtrans(Vec, Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-90))), ShotVec) * model.GetMatrix());
			m_AnimSelect = 2;
		}
		if (135.f < rad || rad <= -135.f) {
			model.SetMatrix(Util::Matrix4x4::RotVec2(Util::Matrix4x4::Vtrans(Vec, Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(180))), ShotVec) * model.GetMatrix());
			m_AnimSelect = 1;
		}
		if (-135.f < rad && rad <= -45.f) {
			model.SetMatrix(Util::Matrix4x4::RotVec2(Util::Matrix4x4::Vtrans(Vec, Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(90))), ShotVec) * model.GetMatrix());
			m_AnimSelect = 3;
		}

		m_IsBreak = true;
	}
	void SetBackGround(BackGround* ptr) { m_backGround = ptr; }
	void SetEffectControl(Util::EffectControl* ptr) { m_EffectControl = ptr; }
public:
	void OnSpawn() noexcept override {
		for (int loop = 0; loop < 4; ++loop) {
			model.SetAnim(loop).SetPer(0.f);
		}
		model.FlipAnimAll();
		model.SetOpacityRate(1.f);
	}
	void LoadSub() noexcept override {
		std::filesystem::path path = m_FilePath;
		path.replace_filename("col.mv1");
		Util::MV1::Load(path.string(), &col);
		col.SetupCollInfo();
	}
	void Update() noexcept override {
		//*
		if (m_IsBreak) {
			model.SetAnim(m_AnimSelect).Update(false, 1.f);
			model.SetAnim(m_AnimSelect).SetPer(1.f);
			model.FlipAnimAll();
			m_Timer -= 1.f / 60.f;
		}
		//*/
		if (m_Timer <= 1.f) {
			model.SetOpacityRate(m_Timer);
		}
		if (m_Timer <= 0.f) {
			ObjectPool::Instance()->Sub(this);
		}
	}
};
