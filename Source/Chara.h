#pragma once
#define NOMINMAX
#include <string>
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <filesystem>

#include "DxLib.h"

#include "MV1.hpp"

// MMDのクォータニオン(x, y, z, w)からDxLibの回転行列を作成する関数
static MATRIX CreateRotationMatrixFromMMDQuaternion(float x, float y, float z, float w)
{
	// 1. 浮動小数点誤差によるacosのNaN防止のためwを[-1.0, 1.0]にクランプ
	if (w > 1.0f) w = 1.0f;
	if (w < -1.0f) w = -1.0f;

	// 2. 回転角 (ラジアン) を算出: θ = 2 * acos(w)
	float angle = 2.0f * std::acos(w);

	// 3. 回転軸の長さを算出: sin(θ/2) = sqrt(x^2 + y^2 + z^2)
	float sinHalfAngle = std::sqrt(x * x + y * y + z * z);

	// 回転角がほぼ0（無回転）の場合は単位行列を返す（0除算防止）
	if (sinHalfAngle < 1e-6f)
	{
		return MGetIdent();
	}

	// 4. 回転軸ベクトルを正規化してVGetで作成
	VECTOR axis = VGet(
		x / sinHalfAngle,
		y / sinHalfAngle,
		z / sinHalfAngle
	);

	// 5. 任意軸回転行列を作成
	return MGetRotAxis(axis, angle);
}

static float GetSignedMatrixRotationAngle(const MATRIX& mat, const VECTOR& bendAxis)
{
	// 1. トレースから絶対値の角度 (0 ～ PI) を取得
	float trace = mat.m[0][0] + mat.m[1][1] + mat.m[2][2];
	float cosTheta = std::clamp((trace - 1.0f) * 0.5f, -1.0f, 1.0f);
	float angle = std::acos(cosTheta);

	// 2. 非対角成分から回転軸の方向ベクトルを取得（※長さは 2*sin(θ) に比例）
	// DxLib（左手座標系・行ベクトル基準）の場合の回転軸成分
	VECTOR rotAxis;
	rotAxis.x = mat.m[1][2] - mat.m[2][1];
	rotAxis.y = mat.m[2][0] - mat.m[0][2];
	rotAxis.z = mat.m[0][1] - mat.m[1][0];

	// 3. 「曲げの基準軸」との内積をとり、逆向き（マイナス）なら角度を反転
	float dot = rotAxis.x * bendAxis.x + rotAxis.y * bendAxis.y + rotAxis.z * bendAxis.z;
	if (dot < 0.0f) {
		angle = -angle;
	}

	return angle;
}
static float GetMatrixRotationAngle(const MATRIX& mat) {
	// 1. 左上3x3の対角成分の和（トレース）を取得
	float trace = mat.m[0][0] + mat.m[1][1] + mat.m[2][2];
	// 2. cos(θ) = (trace - 1.0f) / 2.0f を計算
	float cosTheta = (trace - 1.0f) * 0.5f;
	// 3. 浮動小数点数の誤差で [-1.0f, 1.0f] の範囲を超えると acos が NaN になるのを防ぐ
	cosTheta = std::clamp(cosTheta, -1.0f, 1.0f);
	// 4. アークコサインで角度（ラジアン）を算出
	return std::acos(cosTheta);
}
// 回転行列の回転角が thresholdRad (ラジアン) 以上かどうかを判定
// ※行列にスケール（拡大縮小）が含まれていないことが前提
static bool IsMatrixRotationOverThreshold(const MATRIX& mat, float thresholdRad) {
	// 1. 閾値から基準となるトレース値を計算（ループ外で事前計算可能）
	// 2. 左上3x3の対角成分の和（トレース）を取得
	// 3. トレースが基準値以下なら、角度は閾値以上
	return GetMatrixRotationAngle(mat) <= thresholdRad;
}

#pragma pack(push, 1)
struct Motion {
	char Name[15];          // ボーン名
	uint32_t frameNo;       // フレーム番号
	float PositionX;        // 位置 X
	float PositionY;        // 位置 Y
	float PositionZ;        // 位置 Z
	float RotationX;        // 回転 X (クォータニオン)
	float RotationY;        // 回転 Y
	float RotationZ;        // 回転 Z
	float RotationW;        // 回転 W
	uint8_t EasingData[64];    // 補間パラメータ
};
struct Morph {
	char Name[15];      // モーフ名 (Shift-JIS)
	uint32_t frameNo;   // フレーム番号
	float weight;       // 適用量 (0.0f ～ 1.0f)
};
#pragma pack(pop)

// 1軸分のベジェ制御点
struct BezierParam {
	float x1, y1; // 0.0f ～ 1.0f に正規化
	float x2, y2;

	// 時間進行度 t (0.0 ～ 1.0) に対するベジェ補間値 (0.0 ～ 1.0) を計算
	float EvaluateBezier(float t) const {
		if (t <= 0.0f) return 0.0f;
		if (t >= 1.0f) return 1.0f;

		// 線形補間（デフォルト値 20, 20, 107, 107 の場合は計算を省略可能）
		if (this->x1 == this->y1 && this->x2 == this->y2) {
			return t;
		}

		// 3次ベジェ曲線の X(s) = t となるパラメータ s を二分法で探索
		float low = 0.0f;
		float high = 1.0f;
		float s = t;

		for (int i = 0; i < 16; ++i) { // 16回反復で float 精度に十分収束
			s = (low + high) * 0.5f;
			float invS = 1.0f - s;
			// B_x(s) = 3(1-s)^2 * s * x1 + 3(1-s) * s^2 * x2 + s^3
			float x = 3.0f * invS * invS * s * this->x1
				+ 3.0f * invS * s * s * this->x2
				+ s * s * s;

			if (x < t) {
				low = s;
			}
			else {
				high = s;
			}
		}

		// 求めた s を用いて Y(s) を計算
		float invS = 1.0f - s;
		float y = 3.0f * invS * invS * s * this->y1
			+ 3.0f * invS * s * s * this->y2
			+ s * s * s;

		return y;
	}
};

// 4軸分の補間パラメータセット
struct VmdInterpolation {
	BezierParam x;
	BezierParam y;
	BezierParam z;
	BezierParam r;

	// 64バイト配列からパラメータを抽出
	static VmdInterpolation FromRawData(const uint8_t raw[64]) {
		auto extract = [&](int offset) -> BezierParam {
			return {
				raw[offset + 0] / 127.0f, // X1
				raw[offset + 4] / 127.0f, // Y1
				raw[offset + 8] / 127.0f, // X2
				raw[offset + 12] / 127.0f  // Y2
			};
			};

		return {
			extract(0),  // X移動
			extract(16), // Y移動
			extract(32), // Z移動
			extract(48)  // 回転
		};
	}
};

struct MotionP {
	uint32_t frameNo{};       // フレーム番号
	Util::Matrix4x4 Matrix;
	VmdInterpolation Interpolation;
};
struct MotionAnim {
	std::string Name;
	int parent = -1;
	int ID = -1;
	std::vector<MotionP> motion;

	MotionP GetNow(const Draw::MV1& model, float AnimTime) const {
		MotionP Ret{};
		Ret.frameNo = static_cast<uint32_t>(AnimTime);
		const MotionP* pStartFrame = nullptr;
		const MotionP* pEndFrame = nullptr;
		for (int loop = 0; loop < this->motion.size(); ++loop) {
			auto& mps = this->motion.at(loop);
			if (AnimTime >= mps.frameNo) {
				pStartFrame = &this->motion.at((loop) % this->motion.size());
				pEndFrame = &this->motion.at((loop + 1) % this->motion.size());
			}
		}
		if (pStartFrame) {
			if (pEndFrame) {
				float FramePer = 0.f;
				if (pEndFrame->frameNo - pStartFrame->frameNo != 0) {
					FramePer = (AnimTime - static_cast<float>(pStartFrame->frameNo)) / static_cast<float>(pEndFrame->frameNo - pStartFrame->frameNo);
					FramePer = std::clamp(FramePer, 0.f, 1.f);
				}
				auto X = Util::Lerp(pStartFrame->Matrix.pos().x, pEndFrame->Matrix.pos().x, pStartFrame->Interpolation.x.EvaluateBezier(FramePer));
				auto Y = Util::Lerp(pStartFrame->Matrix.pos().y, pEndFrame->Matrix.pos().y, pStartFrame->Interpolation.y.EvaluateBezier(FramePer));
				auto Z = Util::Lerp(pStartFrame->Matrix.pos().z, pEndFrame->Matrix.pos().z, pStartFrame->Interpolation.z.EvaluateBezier(FramePer));
				auto Rot = Util::Lerp(pStartFrame->Matrix.rotation(), pEndFrame->Matrix.rotation(), pStartFrame->Interpolation.r.EvaluateBezier(FramePer));
				Ret.Matrix = Rot * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(X, Y, Z));
			}
			else {
				Ret.Matrix = pStartFrame->Matrix;

			}
			if (this->parent > 0) {
				Ret.Matrix = Ret.Matrix * model.GetFrameLocalWorldMatrix(this->parent);
			}
		}
		return Ret;
	}
};

struct MorphP {
	uint32_t frameNo;       // フレーム番号
	float weight;       // 適用量 (0.0f ～ 1.0f)
};
struct MorphAnim {
	std::string Name;
	std::vector<MorphP> morph;

	MorphP GetNow(float AnimTime) const {
		MorphP Ret{};
		Ret.frameNo = static_cast<uint32_t>(AnimTime);
		const MorphP* pStartFrame = nullptr;
		const MorphP* pEndFrame = nullptr;
		for (int loop = 0; loop < this->morph.size(); ++loop) {
			auto& mps = this->morph.at(loop);
			if (AnimTime >= mps.frameNo) {
				pStartFrame = &this->morph.at((loop) % this->morph.size());
				pEndFrame = &this->morph.at((loop + 1) % this->morph.size());
			}
		}
		if (pStartFrame) {
			if (pEndFrame) {
				float FramePer = 0.f;
				if ((pEndFrame->frameNo - pStartFrame->frameNo) != 0) {
					FramePer = (AnimTime - static_cast<float>(pStartFrame->frameNo)) / static_cast<float>(pEndFrame->frameNo - pStartFrame->frameNo);
					FramePer = std::clamp(FramePer, 0.f, 1.f);
				}
				Ret.weight = Util::Lerp(pStartFrame->weight, pEndFrame->weight, FramePer);
			}
			else {
				Ret.weight = pStartFrame->weight;
			}
		}
		return Ret;
	}
};
struct Animation {
	char filesignature[30]{};
	char modelname[20]{};
	uint32_t motioncount{};
	std::vector<Motion> motion{};
	uint32_t morphcount{};
	std::vector<Morph> morph{};
	std::vector<MotionAnim> motionP{};
	std::vector<MorphAnim> morphP{};

	std::vector<MorphAnim> armAnimP{};

	MotionAnim* GetMotionP(std::string Name) {
		for (auto& mp : motionP) {
			if (mp.Name == Name) {
				return &mp;
				break;
			}
		}
		return nullptr;
	}

	MorphAnim* GetMorphP(std::string Name) {
		for (auto& mp : morphP) {
			if (mp.Name == Name) {
				return &mp;
				break;
			}
		}
		return nullptr;
	}

	MorphAnim* GetArmAnimP(std::string Name) {
		for (auto& mp : armAnimP) {
			if (mp.Name == Name) {
				return &mp;
				break;
			}
		}
		return nullptr;
	}

	void Load(std::string FilePath) {
		std::ifstream file(FilePath, std::ios::binary);
		if (file) {
			file.read(filesignature, sizeof(filesignature));
			file.read(modelname, sizeof(modelname));
			file.read(reinterpret_cast<char*>(&motioncount), sizeof(motioncount));
			if (motioncount > 0) {
				motion.resize(motioncount);
				file.read(reinterpret_cast<char*>(motion.data()),
					static_cast<std::streamsize>(motion.size() * sizeof(Motion)));
			}
			file.read(reinterpret_cast<char*>(&morphcount), sizeof(morphcount));
			if (morphcount > 0) {
				morph.resize(morphcount);
				file.read(reinterpret_cast<char*>(morph.data()),
					static_cast<std::streamsize>(morph.size() * sizeof(Morph)));
			}
		}
	}
	void Perse(const Draw::MV1& model) {
		if (motioncount > 0) {
			motionP.clear();
			motionP.reserve(motioncount);
			for (auto& m : motion) {
				std::string Name = m.Name;
				int ID = -1;
				for (int loop = 0; loop < model.GetFrameNum(); ++loop) {
					std::string FrameName = model.GetFrameName(loop);
					if (FrameName.substr(0, 14) == Name.substr(0, 14)) {
						ID = loop;
						break;
					}
				}
				if (ID == -1) {
					continue;
				}
				MotionAnim* pMotionP = GetMotionP(Name);
				if (!pMotionP) {
					motionP.emplace_back();
					motionP.back().ID = ID;
					motionP.back().parent = model.GetFrameParent(ID);
					motionP.back().Name = Name;
					pMotionP = &motionP.back();
				}
				//
				pMotionP->motion.emplace_back();
				auto& mpp = pMotionP->motion.back();
				mpp.frameNo = m.frameNo;
				mpp.Matrix = ((Util::Matrix4x4)CreateRotationMatrixFromMMDQuaternion(m.RotationX, m.RotationY, m.RotationZ, m.RotationW)) *
					Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(m.PositionX, m.PositionY, m.PositionZ));
				mpp.Interpolation = VmdInterpolation::FromRawData(m.EasingData);
			}
		}
		if (morphcount > 0) {
			morphP.clear();
			morphP.reserve(morphcount);
			for (auto& m : morph) {
				std::string Name = m.Name;
				MorphAnim* pMorphP = GetMorphP(Name);
				if (!pMorphP) {
					morphP.emplace_back();
					morphP.back().Name = Name;
					pMorphP = &morphP.back();
				}
				//
				pMorphP->morph.emplace_back();
				auto& mpp = pMorphP->morph.back();
				mpp.frameNo = m.frameNo;
				mpp.weight = m.weight;
			}
		}
	}
};

struct Frames {
	int FrameID{};
	Util::Matrix4x4 LocalMat{};
	Util::Matrix4x4 WorldMat{};
};

enum class CharaFrame {
	Center,
	RightArm,
	RightArm2,
	RightWrist,         // 右手首
	LeftArm,
	LeftArm2,
	LeftWrist,          // 左手首
	RightEye,

	UpperBody,          // 上半身
	UpperBody2,         // 上半身2
	Neck,               // 首
	Head,               // 頭
	Eyes,               // 両目
	LeftShoulderP,      // 左肩P
	LeftHandTwist,      // 左手捩
	RightShoulderP,     // 右肩P
	RightHandTwist,     // 右手捩
	LeftThumb0,         // 左親指０
	LeftThumb1,         // 左親指１
	LeftThumb2,         // 左親指２
	LeftIndex0,         // 左人指０
	LeftIndex1,         // 左人指１
	LeftIndex2,         // 左人指２
	LeftIndex3,         // 左人指３
	LeftMiddle0,        // 左中指０
	LeftMiddle1,        // 左中指１
	LeftMiddle2,        // 左中指２
	LeftMiddle3,        // 左中指３
	LeftRing0,          // 左薬指０
	LeftRing1,          // 左薬指１
	LeftRing2,          // 左薬指２
	LeftRing3,          // 左薬指３
	LeftLittle0,        // 左小指０
	LeftLittle1,        // 左小指１
	LeftLittle2,        // 左小指２
	LeftLittle3,        // 左小指３
	RightThumb0,        // 右親指０
	RightThumb1,        // 右親指１
	RightThumb2,        // 右親指２
	RightIndex1,        // 右人指１
	RightIndex2,        // 右人指２
	RightIndex3,        // 右人指３
	RightMiddle0,       // 右中指０
	RightMiddle1,       // 右中指１
	RightMiddle2,       // 右中指２
	RightMiddle3,       // 右中指３
	RightRing0,         // 右薬指０
	RightRing1,         // 右薬指１
	RightRing2,         // 右薬指２
	RightRing3,         // 右薬指３
	RightLittle0,       // 右小指０
	RightLittle1,       // 右小指１
	RightLittle2,       // 右小指２
	RightLittle3,       // 右小指３

	Dummy,

	Max,
};
static const char* CharaFrameName[static_cast<int>(CharaFrame::Max)] = {
	"センター",
	"右腕",
	"右ひじ",
	"右手首",
	"左腕",
	"左ひじ",
	"左手首",
	"右目",

	"上半身",
	"上半身2",
	"首",
	"頭",
	"両目",
	"左肩P",
	"左手捩",
	"右肩P",
	"右手捩",
	"左親指０",
	"左親指１",
	"左親指２",
	"左人指０",
	"左人指１",
	"左人指２",
	"左人指３",
	"左中指０",
	"左中指１",
	"左中指２",
	"左中指３",
	"左薬指０",
	"左薬指１",
	"左薬指２",
	"左薬指３",
	"左小指０",
	"左小指１",
	"左小指２",
	"左小指３",
	"右親指０",
	"右親指１",
	"右親指２",
	"右人指１",
	"右人指２",
	"右人指３",
	"右中指０",
	"右中指１",
	"右中指２",
	"右中指３",
	"右薬指０",
	"右薬指１",
	"右薬指２",
	"右薬指３",
	"右小指０",
	"右小指１",
	"右小指２",
	"右小指３",

	"腕IKダミー",
};

enum class GunFrame {
	Center,
	LeftHandPos,
	LeftHandZVec,
	LeftHandYVec,

	EyePosLeft,

	RightHandPos,
	RightHandZVec,
	RightHandYVec,

	EyePosRight,

	ADSPos,
	Muzzle,
	Case,
	CaseVec,
	MagWel,
	MagIn,
	Max,
};
static const char* GunFrameName[static_cast<int>(GunFrame::Max)] = {
	"センター",
	"lefthand",
	"lefthand_zvec",
	"lefthand_yvec",

	"EyePosLeft",

	"righthand",
	"righthand_zvec",
	"righthand_yvec",

	"EyePosRight",
	"ADSPos",
	"muzzle",
	"case",
	"casevec",
	"magwel",
	"magin",
};

class Chara {
public:
	Draw::MV1 modelRig;
	Draw::MV1 modelv;
	Draw::MV1 gun;
	std::vector<Frames>							m_VFrames;
	std::vector<Frames>							m_RFrames;

	std::vector<Frames>							m_GFrames;
public:
	void Load() {
		Draw::MV1::Load("data/model_rig.pmx", &modelRig);
		Draw::MV1::SetAnime(&modelRig, modelRig);

		Draw::MV1::Load("data/Main/model.mv1", &modelv);
		Draw::MV1::SetAnime(&modelv, modelv);

		Draw::MV1::Load("data/Mod870/model.pmd", &gun);
		Draw::MV1::SetAnime(&gun, gun);

		{
			m_VFrames.clear();
			m_VFrames.resize(static_cast<size_t>(sizeof(CharaFrameName) / sizeof(CharaFrameName[0])));
			for (auto& f : m_VFrames) {
				f.FrameID = InvalidID;
			}
			size_t count = 0;
			for (int frameNum = 0, Max = modelv.GetFrameNum(); frameNum < Max; ++frameNum) {
				if (modelv.GetFrameName(frameNum) == CharaFrameName[static_cast<int>(count)]) {
					//if (Util::UTF8toSjis(modelv.GetFrameName(frameNum)) == CharaFrameName[static_cast<int>(count)]) {
						// そのフレームを登録
					m_VFrames[count].FrameID = frameNum;
					//m_VFrames[count].LocalMat = Util::Matrix4x4::Mtrans(modelv.GetFrameLocalMatrix(m_VFrames[count].FrameID).pos());
					m_VFrames[count].LocalMat = modelv.GetFrameLocalMatrix(m_VFrames[count].FrameID);
					m_VFrames[count].WorldMat = modelv.GetFrameLocalWorldMatrix(m_VFrames[count].FrameID);
				}
				else if (frameNum < Max - 1) {
					continue;// 飛ばす
				}
				++count;
				frameNum = 0;
				if (count >= m_VFrames.size()) {
					break;
				}
			}
		}

		{
			m_RFrames.clear();
			m_RFrames.resize(static_cast<size_t>(sizeof(CharaFrameName) / sizeof(CharaFrameName[0])));
			for (auto& f : m_RFrames) {
				f.FrameID = InvalidID;
			}
			size_t count = 0;
			for (int frameNum = 0, Max = modelRig.GetFrameNum(); frameNum < Max; ++frameNum) {
				if (modelRig.GetFrameName(frameNum) == CharaFrameName[static_cast<int>(count)]) {
					//if (Util::UTF8toSjis(modelRig.GetFrameName(frameNum)) == CharaFrameName[static_cast<int>(count)]) {
						// そのフレームを登録
					m_RFrames[count].FrameID = frameNum;
					//m_RFrames[count].LocalMat = Util::Matrix4x4::Mtrans(modelRig.GetFrameLocalMatrix(m_RFrames[count].FrameID).pos());
					m_RFrames[count].LocalMat = modelRig.GetFrameLocalMatrix(m_RFrames[count].FrameID);
					m_RFrames[count].WorldMat = modelRig.GetFrameLocalWorldMatrix(m_RFrames[count].FrameID);
				}
				else if (frameNum < Max - 1) {
					continue;// 飛ばす
				}
				++count;
				frameNum = 0;
				if (count >= m_RFrames.size()) {
					break;
				}
			}
		}

		{
			m_GFrames.clear();
			m_GFrames.resize(static_cast<size_t>(sizeof(GunFrameName) / sizeof(GunFrameName[0])));
			for (auto& f : m_GFrames) {
				f.FrameID = InvalidID;
			}
			size_t count = 0;
			for (int frameNum = 0, Max = gun.GetFrameNum(); frameNum < Max; ++frameNum) {
				if (gun.GetFrameName(frameNum) == GunFrameName[static_cast<int>(count)]) {
						// そのフレームを登録
					m_GFrames[count].FrameID = frameNum;
					//m_GFrames[count].LocalMat = Util::Matrix4x4::Mtrans(gun.GetFrameLocalMatrix(m_GFrames[count].FrameID).pos());
					m_GFrames[count].LocalMat = gun.GetFrameLocalMatrix(m_GFrames[count].FrameID);
					m_GFrames[count].WorldMat = gun.GetFrameLocalWorldMatrix(m_GFrames[count].FrameID);
				}
				else if (frameNum < Max - 1) {
					continue;// 飛ばす
				}
				++count;
				frameNum = 0;
				if (count >= m_GFrames.size()) {
					break;
				}
			}
		}
	}
	
	void SetRightArmMat(const Util::Matrix4x4& Mat) {
		Draw::IK_RightArm(&modelv,
			m_VFrames[static_cast<size_t>(CharaFrame::RightArm)].FrameID,
			m_VFrames[static_cast<size_t>(CharaFrame::RightArm)].LocalMat,
			m_VFrames[static_cast<size_t>(CharaFrame::RightArm2)].FrameID,
			m_VFrames[static_cast<size_t>(CharaFrame::RightArm2)].LocalMat,
			m_VFrames[static_cast<size_t>(CharaFrame::RightWrist)].FrameID,
			m_VFrames[static_cast<size_t>(CharaFrame::RightWrist)].LocalMat,
			Mat
		);
	}
	void SetLeftArmMat(const Util::Matrix4x4& Mat) {
		Draw::IK_LeftArm(&modelv,
			m_VFrames[static_cast<size_t>(CharaFrame::LeftArm)].FrameID,
			m_VFrames[static_cast<size_t>(CharaFrame::LeftArm)].LocalMat,
			m_VFrames[static_cast<size_t>(CharaFrame::LeftArm2)].FrameID,
			m_VFrames[static_cast<size_t>(CharaFrame::LeftArm2)].LocalMat,
			m_VFrames[static_cast<size_t>(CharaFrame::LeftWrist)].FrameID,
			m_VFrames[static_cast<size_t>(CharaFrame::LeftWrist)].LocalMat,
			Mat
		);
	}


	auto			GetBaseLeftHandMat(void) const noexcept {
		Util::VECTOR3D HandPos = gun.GetFrameLocalWorldMatrix(m_GFrames[static_cast<size_t>(GunFrame::LeftHandPos)].FrameID).pos();
		Util::VECTOR3D Handyvec = gun.GetFrameLocalWorldMatrix(m_GFrames[static_cast<size_t>(GunFrame::LeftHandYVec)].FrameID).pos() - HandPos;
		Util::VECTOR3D Handzvec = gun.GetFrameLocalWorldMatrix(m_GFrames[static_cast<size_t>(GunFrame::LeftHandZVec)].FrameID).pos() - HandPos;
		return Util::Matrix4x4::Axis1(Handyvec.normalized(), Handzvec.normalized() * -1.f, HandPos);
	}
	auto			GetBaseRightHandMat(void) const noexcept {
		Util::VECTOR3D HandPos = gun.GetFrameLocalWorldMatrix(m_GFrames[static_cast<size_t>(GunFrame::RightHandPos)].FrameID).pos();
		Util::VECTOR3D Handyvec = gun.GetFrameLocalWorldMatrix(m_GFrames[static_cast<size_t>(GunFrame::RightHandYVec)].FrameID).pos() - HandPos;
		Util::VECTOR3D Handzvec = gun.GetFrameLocalWorldMatrix(m_GFrames[static_cast<size_t>(GunFrame::RightHandZVec)].FrameID).pos() - HandPos;
		return Util::Matrix4x4::Axis1(Handyvec.normalized(), Handzvec.normalized() * -1.f, HandPos);
	}

};
