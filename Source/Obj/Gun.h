#pragma once

#include "CharaMotion.h"
#include "Obj.h"
#include "../Game/GameBackGround.hpp"
#include "ObjectPool.hpp"
#include "../Util/EffekseerEffectHandle.hpp"

// 銃モデルのボーン・アタッチメント識別子
enum class GunBone {
	Center,
	LeftHandPos, LeftHandZVec, LeftHandYVec, EyePosLeft,   // 左手グリップ位置・向き、左目ADS位置
	RightHandPos, RightHandZVec, RightHandYVec, EyePosRight, // 右手グリップ位置・向き、右目ADS位置
	EyePos, Muzzle, Case, CaseVec, MagWel, MagIn,			// 照準、銃口、排莢口、マガジン位置

	Pomp,
	Roading,

	Max,
};
// GunBoneに対応するPMXモデル上のボーン名
static constexpr const char* GunBoneName[static_cast<size_t>(GunBone::Max)] = {
	"センター",
	"lefthand", "lefthand_zvec", "lefthand_yvec", "EyePosLeft",
	"righthand", "righthand_zvec", "righthand_yvec", "EyePosRight",
	"EyePos", "muzzle", "cart", "cartvec", "magpos", "mag2",

	"ポンプアクショ",
	"ローディングカ",
};

// 弾モデルのボーン・アタッチメント識別子
enum class AmmoBone {
	Center,
	nose,
	Max,
};
// AmmoBoneに対応するPMXモデル上のボーン名
static constexpr const char* AmmoBoneName[static_cast<size_t>(AmmoBone::Max)] = {
	"センター",
	"nose",
};

// 弾薬・空薬莢モデルクラス
class EmptyAmmo : public ModelBase <AmmoBone> {
	float	m_Timer{};
	Util::VECTOR3D	m_RotAxis;
	Util::VECTOR3D	m_Vec;
	BackGround* m_backGround{};
	Util::EffectControl* m_EffectControl{};
private:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(AmmoBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return AmmoBoneName[targetId]; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::EmptyAmmo; }
public:
	void Set(const Util::Matrix4x4& CartMat, const Util::Matrix4x4& CartVecMat) {
		model.SetMatrix(CartMat);
		m_Vec = (CartVecMat.pos() - CartMat.pos()).normalized() * 20.f / 60.f;
		m_RotAxis = Util::VECTOR3D::Cross(m_Vec, CartMat.zvec()).normalized();
		m_Timer = 3.f;
		m_EffectControl->SetOnce((Util::EffectControl::EffectID)Effect::ef_smokeline, GetBoneWorldMat(AmmoBone::nose).pos(), m_Vec.normalized(), 0.1f * Scale3DRate);
	}
	void SetBackGround(BackGround* ptr) { m_backGround = ptr; }
	void SetEffectControl(Util::EffectControl* ptr) { m_EffectControl = ptr; }
public:
	void Update() noexcept override {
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

		m_EffectControl->SetEffectPos((Util::EffectControl::EffectID)Effect::ef_smokeline, GetBoneWorldMat(AmmoBone::nose).pos());

		m_Timer -= 1.f / 60.f;
		if (m_Timer <= 0.f) {
			ObjectPool::Instance()->Sub(this);
		}
	}
};
class AnimAmmo : public ModelBase <AmmoBone> {
private:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(AmmoBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return AmmoBoneName[targetId]; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::AnimAmmo; }
public:
	void Update() noexcept override {}
};
// 銃モデルクラス（グリップ位置・姿勢からの手首IKターゲット行列算出を担当）
class Gun : public ModelBase<GunBone> {
	BackGround* m_backGround{};
	Util::EffectControl* m_EffectControl{};
private:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(GunBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return GunBoneName[targetId]; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::Gun; }
public:
	void SetBackGround(BackGround* ptr) { m_backGround = ptr; }
	void SetEffectControl(Util::EffectControl* ptr) { m_EffectControl = ptr; }
public:
	// 銃側の左手グリップ基準点・方向ベクトルから左手首のIK目標行列を算出
	Util::Matrix4x4 CalcLeftHandGripMat() const noexcept {
		Util::VECTOR3D handPos = GetBoneWorldMat(GunBone::LeftHandPos).pos();
		Util::VECTOR3D handYVec = GetBoneWorldMat(GunBone::LeftHandYVec).pos() - handPos;
		Util::VECTOR3D handZVec = GetBoneWorldMat(GunBone::LeftHandZVec).pos() - handPos;
		return (Util::Matrix4x4::RotAxis(Util::VECTOR3D::forward(), Util::deg2rad(45)) *
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(90))) *
			Util::Matrix4x4::Axis1(handYVec.normalized(), handZVec.normalized() * -1.f, handPos);
	}
	// 銃側の右手グリップ基準点・方向ベクトルから右手首のIK目標行列を算出
	Util::Matrix4x4 CalcRightHandGripMat() const noexcept {
		Util::VECTOR3D handPos = GetBoneWorldMat(GunBone::RightHandPos).pos();
		Util::VECTOR3D handYVec = GetBoneWorldMat(GunBone::RightHandYVec).pos() - handPos;
		Util::VECTOR3D handZVec = GetBoneWorldMat(GunBone::RightHandZVec).pos() - handPos;
		return (Util::Matrix4x4::RotAxis(Util::VECTOR3D::forward(), Util::deg2rad(-45)) *
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-90))) *
			Util::Matrix4x4::Axis1(handYVec.normalized(), handZVec.normalized() * -1.f, handPos);
	}
public:
	void AddCart() noexcept;
	void AddBullet() noexcept;
public:
	void Update() noexcept override {}
};

class Bullet : public ModelBase <size_t> {
	float	m_Timer{};
	Util::VECTOR3D	m_PrevPoint;
	Util::VECTOR3D	m_Point;
	Util::VECTOR3D	m_Vec;
	BackGround* m_backGround{};
	Util::EffectControl* m_EffectControl{};
private:
	size_t GetBoneNum() const noexcept override { return 0; }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return nullptr; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::Bullet; }
public:
	void Set(const Util::Matrix4x4& Mat) {
		m_Vec = Mat.zvec2() * ((340.f * Scale3DRate) / 60.f);
		m_Timer = 3.f;
		m_PrevPoint = Mat.pos();
		m_Point = Mat.pos();

		float Diameter = 0.00762f * Scale3DRate;
		m_EffectControl->SetOnce((Util::EffectControl::EffectID)Effect::ef_bulletline, m_Point, m_Vec.normalized(), 0.1f * Scale3DRate);
	}
	void SetBackGround(BackGround* ptr) { m_backGround = ptr; }
	void SetEffectControl(Util::EffectControl* ptr) { m_EffectControl = ptr; }
public:
	void Update() noexcept override {
		m_PrevPoint = m_Point;
		{
			m_Vec.y -= GravAccel;
			Util::VECTOR3D PosBase = m_Point;
			for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
				if (cols.second != 1) { continue; }
				Util::VECTOR3D PosBuffer = PosBase;
				auto Ret = cols.first->CollCheck_Line(PosBase, PosBase + m_Vec);
				if (Ret.HitFlag == TRUE) {
					PosBase = Ret.HitPosition;
					m_Timer = 0.f;//終わらせる
					if (m_backGround && PosBase.y <= 0.58f) {
						m_backGround->waveTex.AddWave(PosBase, 1.f, 1.f);
					}
					m_EffectControl->SetOnce_Any((Util::EffectControl::EffectID)Effect::ef_gndsmoke, m_Point, Ret.Normal, 0.1f * Scale3DRate);
				}
			}
			m_Point = PosBase;
			m_Point += m_Vec;
		}
		m_EffectControl->SetEffectPos((Util::EffectControl::EffectID)Effect::ef_bulletline, m_Point);

		m_Timer -= 1.f / 60.f;

		if (m_Timer <= 0.f) {
			ObjectPool::Instance()->Sub(this);
		}
	}
	void Draw() const noexcept override {
		if (m_IsActive) {
		}
	}
};
