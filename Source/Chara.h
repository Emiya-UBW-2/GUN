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
#include "Util/MV1.hpp"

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

// キャラクターおよびリグモデルのボーン識別子
enum class CharaBone {
	Center,
	SlingPos, SlingZVec, SlingYVec, // スリング（銃を吊るす位置・向き）用ダミーボーン
	RightArm, RightArm2, RightWrist,
	LeftArm, LeftArm2, LeftWrist,
	LeftP, RightP,                   // 外部親（弾薬などを保持する基準ボーン）
	RightEye,
	UpperBody, UpperBody2, Neck, Head, Eyes,
	LeftShoulderP, LeftHandTwist,
	RightShoulderP, RightHandTwist,
	LeftThumb0, LeftThumb1, LeftThumb2,
	LeftIndex0, LeftIndex1, LeftIndex2, LeftIndex3,
	LeftMiddle0, LeftMiddle1, LeftMiddle2, LeftMiddle3,
	LeftRing0, LeftRing1, LeftRing2, LeftRing3,
	LeftLittle0, LeftLittle1, LeftLittle2, LeftLittle3,
	RightThumb0, RightThumb1, RightThumb2,
	RightIndex1, RightIndex2, RightIndex3,
	RightMiddle0, RightMiddle1, RightMiddle2, RightMiddle3,
	RightRing0, RightRing1, RightRing2, RightRing3,
	RightLittle0, RightLittle1, RightLittle2, RightLittle3,
	Dummy, // 腕IKダミー（リグ側での銃の基準位置）
	Max,
};
// CharaBoneに対応するPMXモデル上の日本語ボーン名
static constexpr const char* CharaBoneName[static_cast<size_t>(CharaBone::Max)] = {
	"センター",
	"SlingPos", "SlingZVec", "SlingYVec",
	"右腕", "右ひじ", "右手首",
	"左腕", "左ひじ", "左手首",
	"左手外部親", "右手外部親",
	"右目",
	"上半身", "上半身2", "首", "頭", "両目",
	"左肩P", "左手捩",
	"右肩P", "右手捩",
	"左親指０", "左親指１", "左親指２",
	"左人指０", "左人指１", "左人指２", "左人指３",
	"左中指０", "左中指１", "左中指２", "左中指３",
	"左薬指０", "左薬指１", "左薬指２", "左薬指３",
	"左小指０", "左小指１", "左小指２", "左小指３",
	"右親指０", "右親指１", "右親指２",
	"右人指１", "右人指２", "右人指３",
	"右中指０", "右中指１", "右中指２", "右中指３",
	"右薬指０", "右薬指１", "右薬指２", "右薬指３",
	"右小指０", "右小指１", "右小指２", "右小指３",
	"腕IKダミー",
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

// 参照用リグキャラクター（アニメーションベイクや外部親・銃基準位置の計算に使用）
class ReferenceChara : public ModelBase<CharaBone> {
	MorphList m_morphList;
public:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(CharaBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return CharaBoneName[targetId]; }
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
};

// 描画対象メインキャラクター（プロシージャルIK・カスタムモーション再生・リグからのモーションベイクを担当）
class Chara : public ModelBase<CharaBone> {
public:
	static constexpr size_t kBaseAnimIndex = 13; // ベースポーズ用アニメーションインデックス
	Gun gun;
	float m_ADSPer{ 0.f };
	Util::Matrix4x4 m_CamMat;

	std::vector<Util::Matrix4x4> m_CharaBoneEasingMat;
	std::vector<Util::Matrix4x4> m_GunBoneEasingMat;
	Util::Matrix4x4 m_CharaRightHandEasingMat;
	Util::Matrix4x4 m_CharaLeftHandEasingMat;
private:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(CharaBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return CharaBoneName[targetId]; }
private:
	// キャラの胸元スリング位置・向きから銃を吊るす際のワールド行列を算出
	const auto GetSlingMat() const noexcept {
		Util::VECTOR3D pos = GetBoneWorldMat(CharaBone::SlingPos).pos();
		Util::VECTOR3D yVec = GetBoneWorldMat(CharaBone::SlingYVec).pos() - pos;
		Util::VECTOR3D zVec = GetBoneWorldMat(CharaBone::SlingZVec).pos() - pos;
		return Util::Matrix4x4::Axis1(yVec.normalized(), zVec.normalized() * -1.f, pos);
	}
public:
	const auto GetCamMat() const noexcept { return m_CamMat; }
public:
	void CalcADS(bool isADS) {
		Util::Easing(&m_ADSPer, isADS ? 1.f : 0.f, 0.9f);
	}
	// 全ボーンのローカル行列および指アニメーションのブレンド率をモデルへ反映
	void ApplyFrame(const CharaMotion& charaMotion, float frame) {
		float Limit = std::clamp(static_cast<float>(charaMotion.GetAnimTotalTime()), 1.f, 5.f);
		float BlendPer = std::clamp(frame / Limit, 0.f, 1.f);//10フレームで混ざるように
		if (charaMotion.GetAnimTotalTime() == 0.f) {
			BlendPer = 1.f;
		}
		// キャラクター更新
		{
			//移動処理
			model.SetMatrix(Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(10.f, 0.f, 0.f)));
			//歩行アニメ
			model.SetAnim(0).SetPer(1.f);
			//ボーンアニメ
			if (m_CharaBoneEasingMat.size() < m_BoneInfo.size()) {
				m_CharaBoneEasingMat.resize(m_BoneInfo.size());
			}
			for (size_t loop = 0; loop < m_BoneInfo.size(); ++loop) {
				auto& bone = m_BoneInfo[loop];
				if (bone.boneId == -1) { continue; }
				auto boneSelect = static_cast<CharaBone>(loop);
				//全部リセット
				ResetBoneLocalMatrix(boneSelect);
				//アニメの更新がある場合ローカル座標を更新する
				for (const auto& track : charaMotion.m_motionList.GetList()) {
					if (track.GetTargetId() != loop) continue;
					Util::Easing(&m_CharaBoneEasingMat.at(loop), track.Evaluate(frame).GetLocalMatrix(), 0.75f);

					SetBoneLocalMatrix(boneSelect, m_CharaBoneEasingMat.at(loop) * GetBoneLocalMat(boneSelect));
				}
			}


			//指アニメ
			for (const auto& track : charaMotion.m_animList.GetList()) {
				if (track.GetTargetId() == -1) continue;
				model.SetAnim(track.GetTargetId()).SetPer(Util::Lerp(model.SetAnim(track.GetTargetId()).GetPer(), track.Evaluate(frame).GetWeight(), BlendPer));
			}
			model.SetAnim(Chara::kBaseAnimIndex).SetPer(1.f);
			model.FlipAnimAll();
		}
		auto gunBaseMat = charaMotion.m_motionList.GetNow("GunBaseMat", frame).GetLocalMatrix() * GetBoneWorldMat(CharaBone::UpperBody);

		// 銃・弾薬の更新
		{
			//移動処理
			gun.model.SetMatrix(Util::Lerp(
				gunBaseMat,
				GetSlingMat(),
				charaMotion.m_animList.GetNow("Sling", frame).GetWeight()
			));
			//ボーンアニメ
			if (m_GunBoneEasingMat.size() < m_BoneInfo.size()) {
				m_GunBoneEasingMat.resize(m_BoneInfo.size());
			}
			for (size_t loop = 0; loop < gun.m_BoneInfo.size(); ++loop) {
				auto& bone = gun.m_BoneInfo[loop];
				if (bone.boneId == -1) { continue; }
				auto boneSelect = static_cast<GunBone>(loop);
				//全部リセット
				gun.ResetBoneLocalMatrix(boneSelect);
				//アニメの更新がある場合ローカル座標を更新する
				for (const auto& track : charaMotion.m_gunMotionList.GetList()) {
					if (track.GetTargetId() != loop) continue;
					Util::Easing(&m_GunBoneEasingMat.at(loop), track.Evaluate(frame).GetLocalMatrix(), 0.75f);
					gun.SetBoneLocalMatrix(boneSelect, m_GunBoneEasingMat.at(loop) * gun.GetBoneLocalMat(boneSelect));
				}
			}
		}
		//腕IK反映
		Util::Easing(&m_CharaRightHandEasingMat, charaMotion.m_motionList.GetNow("RIGHTARM", frame).GetLocalMatrix(), 0.75f);
		Draw::IK_RightArm(&model,
			GetBoneInfo(CharaBone::RightArm).boneId, GetBoneInfo(CharaBone::RightArm).localMat,
			GetBoneInfo(CharaBone::RightArm2).boneId, GetBoneInfo(CharaBone::RightArm2).localMat,
			GetBoneInfo(CharaBone::RightWrist).boneId, GetBoneInfo(CharaBone::RightWrist).localMat,
			Util::Lerp(
				m_CharaRightHandEasingMat * gunBaseMat,
				gun.CalcRightHandGripMat(),
				charaMotion.m_animList.GetNow("RightGun", frame).GetWeight()
			)
			
		);
		Util::Easing(&m_CharaLeftHandEasingMat, charaMotion.m_motionList.GetNow("LEFTARM", frame).GetLocalMatrix(), 0.75f);
		Draw::IK_LeftArm(&model,
			GetBoneInfo(CharaBone::LeftArm).boneId, GetBoneInfo(CharaBone::LeftArm).localMat,
			GetBoneInfo(CharaBone::LeftArm2).boneId, GetBoneInfo(CharaBone::LeftArm2).localMat,
			GetBoneInfo(CharaBone::LeftWrist).boneId, GetBoneInfo(CharaBone::LeftWrist).localMat,
			Util::Lerp(
				m_CharaLeftHandEasingMat * gunBaseMat,
				gun.CalcLeftHandGripMat(),
				charaMotion.m_animList.GetNow("LeftGun", frame).GetWeight()
			)
		);
		//FPSカメラ座標更新
		m_CamMat = Util::Lerp(GetBoneWorldMat(CharaBone::RightEye), gun.GetBoneWorldMat(GunBone::EyePos), m_ADSPer);
	}
};

// リグキャラクターから指・上半身・腕IK軌道をベイク（データ生成）する関数群
static void BakeFingerAnim(CharaMotion* pCharaMotion, const Chara&, ReferenceChara* pReferenceChara);
static void BakeUpperBodyMotion(CharaMotion* pCharaMotion, const Chara& chara, ReferenceChara* pReferenceChara);
static void BakeArmIk(CharaMotion* pCharaMotion, const Chara& chara, ReferenceChara* pReferenceChara);
