#pragma once
#define NOMINMAX
#include <string>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <format>
#include <sstream>
#include <cstring>

#include "DxLib.h"
#include "../Util/MV1.hpp"

#include "CharaMotion.h"

//#include "Game/Event.hpp"

// ==========================================
// モデル・ボーン定義
// ==========================================
struct BoneInfo {
	int boneId{ InvalidID };
	Util::Matrix4x4 localMat{}; // 初期ローカル行列
	Util::Matrix4x4 worldMat{}; // 初期ワールド行列
};

// 銃モデルのボーン・アタッチメント識別子
enum class GunBone {
	Center,
	LeftHandPos, LeftHandZVec, LeftHandYVec, EyePosLeft,   // 左手グリップ位置・向き、左目ADS位置
	RightHandPos, RightHandZVec, RightHandYVec, EyePosRight, // 右手グリップ位置・向き、右目ADS位置
	EyePos, Muzzle, Case, CaseVec, MagWel, MagIn,            // 照準、銃口、排莢口、マガジン位置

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

// MV1モデルとボーン配列を管理する共通基底クラス
template<class BoneT>
class ModelBase {
public:
	Draw::MV1 model;
	std::vector<BoneInfo> m_BoneInfo;
private:
	virtual size_t GetBoneNum() const noexcept = 0;
	virtual const char* GetBoneNameStr(size_t) const noexcept = 0;
public:
	// ボーン名からenumインデックス（m_BoneInfoの添字）を逆引き
	int FindBoneIndexByName(const std::string& name) const noexcept {
		int frameId = model.FindFrameByName(name);
		if (frameId == -1) return -1;
		for (size_t loop = 0; loop < m_BoneInfo.size(); ++loop) {
			if (m_BoneInfo[loop].boneId == frameId) return static_cast<int>(loop);
		}
		return -1;
	}
	const BoneInfo& GetBoneInfo(BoneT bone) const noexcept { return m_BoneInfo[static_cast<size_t>(bone)]; }
	std::string GetBoneName(BoneT bone) const noexcept { return model.GetFrameName(GetBoneInfo(bone).boneId); }
	Util::Matrix4x4 GetBoneLocalMat(BoneT bone) const noexcept { return model.GetFrameLocalMatrix(GetBoneInfo(bone).boneId); }
	Util::Matrix4x4 GetBoneWorldMat(BoneT bone) const noexcept { return model.GetFrameLocalWorldMatrix(GetBoneInfo(bone).boneId); }
	void SetBoneLocalMatrix(BoneT bone, const Util::Matrix4x4& mat) const noexcept { model.SetFrameLocalMatrix(GetBoneInfo(bone).boneId, mat); }
	void ResetBoneLocalMatrix(BoneT bone) const noexcept { model.ResetFrameUserLocalMatrix(GetBoneInfo(bone).boneId); }

	// モデルのロードと定義済みボーンのID・初期行列のキャッシュ
	void Load(const char* filePath) {
		Draw::MV1::Load(filePath, &model);
		Draw::MV1::SetAnime(&model, model);

		size_t num = GetBoneNum();
		if (num > 0 && GetBoneNameStr(0)) {
			m_BoneInfo.resize(num);
			for (size_t loop = 0; loop < num; ++loop) {
				BoneT bone = static_cast<BoneT>(loop);
				m_BoneInfo[loop].boneId = model.FindFrameByName(GetBoneNameStr(loop));
				if (m_BoneInfo[loop].boneId != -1) {
					m_BoneInfo[loop].localMat = GetBoneLocalMat(bone);
					m_BoneInfo[loop].worldMat = GetBoneWorldMat(bone);
				}
			}
		}
	}
};

// 弾薬・空薬莢モデルクラス
class Ammo : public ModelBase<AmmoBone> {
public:
	bool isDraw{ true };
private:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(AmmoBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return AmmoBoneName[targetId]; }
};

// 銃モデルクラス（グリップ位置・姿勢からの手首IKターゲット行列算出を担当）
class Gun : public ModelBase<GunBone> {
private:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(GunBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return GunBoneName[targetId]; }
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
};
