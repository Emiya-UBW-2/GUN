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
#include "../Util/Key.hpp"

#include "Obj.h"
#include "CharaMotion.h"

#include "Chara.h"

// 参照用リグキャラクター（アニメーションベイクや外部親・銃基準位置の計算に使用）
class ReferenceChara : public ModelBase<CharaBone> {
	MorphList m_morphList;
public:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(CharaBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return CharaBoneName[targetId]; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::Chara; }
public:
	// 腕IKダミーボーンから銃の基準ワールド行列を算出
	Util::Matrix4x4 CalcGunBaseMat() const noexcept {
		return Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-90)) * GetBoneWorldMat(CharaBone::Dummy);
	}

	void Setup() {
		Load("data/Rig/model_rig.pmx");
		m_morphList.Load("data/Rig/morph.dat");
		m_morphList.Save("data/Rig/morph.dat");
	}

	// 指定フレームでのリグ姿勢および手の握りモーフ（グー・パー）を更新
	void UpdatePose(float frame) {
		model.SetAnim(0).SetTime(frame);
		model.SetAnim(0).SetPer(1.f);
		model.SetAnim(1).SetPer(m_morphList.GetNow("右手グー", frame).GetWeight());
		model.SetAnim(2).SetPer(m_morphList.GetNow("左手グー", frame).GetWeight());
		model.SetAnim(3).SetPer(m_morphList.GetNow("右手パー", frame).GetWeight());
		model.FlipAnimAll();
		model.SetMatrix(Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0.f, 2.f, -3.0f)));
	}

	float ReferenceMaxTime() const noexcept { return model.GetAnim(0).GetTotalTime(); }
public:
	void Update() noexcept override {}
};

// リグキャラクターから指・上半身・腕IK軌道をベイク（データ生成）する関数群
static void BakeFingerAnim(CharaMotion* pCharaMotion, const Chara&, ReferenceChara* pReferenceChara);
static void BakeUpperBodyMotion(CharaMotion* pCharaMotion, const Chara& chara, ReferenceChara* pReferenceChara);
static void BakeArmIk(CharaMotion* pCharaMotion, const Chara& chara, ReferenceChara* pReferenceChara);
