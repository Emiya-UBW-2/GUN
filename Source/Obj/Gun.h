#pragma once

#include "CharaMotion.h"
#include "Obj.h"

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
	"EyePos", "muzzle", "case", "casevec", "magwel", "magin",

	"ポンプアクショ",
	"ローディングカ",
};

// 弾モデルのボーン・アタッチメント識別子
enum class AmmoBone {
	Center,
	Max,
};
// AmmoBoneに対応するPMXモデル上のボーン名
static constexpr const char* AmmoBoneName[static_cast<size_t>(AmmoBone::Max)] = {
	"センター",
};

// 弾薬・空薬莢モデルクラス
class Ammo : public ModelBase <AmmoBone> {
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
private:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(GunBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return GunBoneName[targetId]; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::Gun; }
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
	void Update() noexcept override {}
};
