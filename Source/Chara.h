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

struct Quat {
	float x, y, z, w;
};
// DxLibの回転行列からMMDクォータニオン(x, y, z, w)を作成する関数
static Quat CreateMMDQuaternionFromRotationMatrix(const MATRIX& mat)
{
	// MATRIX構造体(.m[4][4])と3x3行列クラス(.m[3][3])の両方に対応させる
	const auto& m = mat.m;

	Quat q;
	float trace = m[0][0] + m[1][1] + m[2][2];

	if (trace > 0.0f) {
		float s = 0.5f / std::sqrt(trace + 1.0f);
		q.w = 0.25f / s;
		q.x = (m[1][2] - m[2][1]) * s;
		q.y = (m[2][0] - m[0][2]) * s;
		q.z = (m[0][1] - m[1][0]) * s;
	}
	else {
		if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
			float s = 2.0f * std::sqrt(1.0f + m[0][0] - m[1][1] - m[2][2]);
			q.w = (m[1][2] - m[2][1]) / s;
			q.x = 0.25f * s;
			q.y = (m[0][1] + m[1][0]) / s;
			q.z = (m[0][2] + m[2][0]) / s;
		}
		else if (m[1][1] > m[2][2]) {
			float s = 2.0f * std::sqrt(1.0f + m[1][1] - m[0][0] - m[2][2]);
			q.w = (m[2][0] - m[0][2]) / s;
			q.x = (m[0][1] + m[1][0]) / s;
			q.y = 0.25f * s;
			q.z = (m[1][2] + m[2][1]) / s;
		}
		else {
			float s = 2.0f * std::sqrt(1.0f + m[2][2] - m[0][0] - m[1][1]);
			q.w = (m[0][1] - m[1][0]) / s;
			q.x = (m[0][2] + m[2][0]) / s;
			q.y = (m[1][2] + m[2][1]) / s;
			q.z = 0.25f * s;
		}
	}

	// 正規化（浮動小数点誤差の蓄積防止）
	float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
	if (len > 1e-6f) {
		q.x /= len;
		q.y /= len;
		q.z /= len;
		q.w /= len;
	}
	else {
		q = { 0.0f, 0.0f, 0.0f, 1.0f };
	}

	return q;
}

static Quat NormalizeQuat(const Quat& q) {
	float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
	if (len <= 1e-6f) return { 0.0f, 0.0f, 0.0f, 1.0f };
	float inv = 1.0f / len;
	return { q.x * inv, q.y * inv, q.z * inv, q.w * inv };
}

// クォータニオンの球面線形補間 (Slerp)
static Quat SlerpQuat(const Quat& q1, const Quat& q2, float t) {
	float dot = q1.x * q2.x + q1.y * q2.y + q1.z * q2.z + q1.w * q2.w;
	Quat target = q2;
	if (dot < 0.0f) {
		dot = -dot;
		target = { -q2.x, -q2.y, -q2.z, -q2.w };
	}
	dot = std::clamp(dot, -1.0f, 1.0f);

	// 角度が非常に小さい場合は線形補間(Nlerp)にフォールバック（ゼロ除算防止）
	if (dot > 0.9995f) {
		Quat res = {
			q1.x + (target.x - q1.x) * t,
			q1.y + (target.y - q1.y) * t,
			q1.z + (target.z - q1.z) * t,
			q1.w + (target.w - q1.w) * t
		};
		return NormalizeQuat(res);
	}

	float theta_0 = std::acos(dot);
	float theta = theta_0 * t;
	float sin_theta = std::sin(theta);
	float sin_theta_0 = std::sin(theta_0);

	float s0 = std::cos(theta) - dot * sin_theta / sin_theta_0;
	float s1 = sin_theta / sin_theta_0;

	return {
		s0 * q1.x + s1 * target.x,
		s0 * q1.y + s1 * target.y,
		s0 * q1.z + s1 * target.z,
		s0 * q1.w + s1 * target.w
	};
}
// 2つのクォータニオン間の角度差（ラジアン）を計算
static float CalcQuatAngleDiff(const Quat& q1, const Quat& q2) {
	float dot = std::abs(q1.x * q2.x + q1.y * q2.y + q1.z * q2.z + q1.w * q2.w);
	dot = std::clamp(dot, 0.0f, 1.0f); // 1.0f超えによるNaN防止
	return 2.0f * std::acos(dot);
}

static float GetSignedMatrixRotationAngle(const MATRIX& mat, const VECTOR& bendAxis)
{
	// 1. トレースから絶対値の角度 (0 ～ PI) を取得
	float trace = mat.m[0][0] + mat.m[1][1] + mat.m[2][2];
	float cosTheta = std::clamp((trace - 1.0f) * 0.5f, -1.0f, 1.0f);
	float angle = std::acos(cosTheta);

	// 2. 非対角成分から回転軸の方向ベクトルを取得（※長さは 2*sin(θ) に比例）
	// DxLib（左手座標系・行ベクトル基準）の場合の回転軸成分
	VECTOR rotAxis{};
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
		// 1行目(0..15)は欠損値(0)が含まれるため、2行目(16..31)から抽出する
		auto extract = [&](int axisIndex) -> BezierParam {
			return {
				raw[16 + axisIndex + 0] / 127.0f, // X1
				raw[16 + axisIndex + 4] / 127.0f, // Y1
				raw[16 + axisIndex + 8] / 127.0f, // X2
				raw[16 + axisIndex + 12] / 127.0f // Y2
			};
			};

		return {
			extract(0), // X移動
			extract(1), // Y移動
			extract(2), // Z移動
			extract(3)  // 回転
		};
	}
};

// 単一軸の初期値（線形補間: X1=20, Y1=20, X2=107, Y2=107）
constexpr BezierParam DEFAULT_BEZIER_PARAM = {
	20.0f / 127.0f,  // X1 (約 0.15748f)
	20.0f / 127.0f,  // Y1 (約 0.15748f)
	107.0f / 127.0f, // X2 (約 0.84252f)
	107.0f / 127.0f  // Y2 (約 0.84252f)
};
// 4軸分の初期値定数
constexpr VmdInterpolation DEFAULT_VMD_INTERPOLATION = {
	DEFAULT_BEZIER_PARAM, // x
	DEFAULT_BEZIER_PARAM, // y
	DEFAULT_BEZIER_PARAM, // z
	DEFAULT_BEZIER_PARAM  // r
};

struct MotionP {
	uint32_t frameNo{};       // フレーム番号
	Util::Matrix4x4 LocalMatrix{};
	VmdInterpolation Interpolation{};
};
struct MotionAnim {
	std::string Name;
	int id = -1;
	std::vector<MotionP> motion;

	MotionP GetNow(float AnimTime) const {
		MotionP Ret{};
		Ret.frameNo = static_cast<uint32_t>(AnimTime);
		const MotionP* pStartFrame = nullptr;
		const MotionP* pEndFrame = nullptr;
		for (size_t loop = 0; loop < this->motion.size(); ++loop) {
			auto& mps = this->motion.at(loop);
			if (Ret.frameNo >= mps.frameNo) {
				pStartFrame = &this->motion.at(static_cast<size_t>(loop) % this->motion.size());
				pEndFrame = &this->motion.at(static_cast<size_t>(loop + 1) % this->motion.size());
			}
		}
		if (pStartFrame) {
			if (pEndFrame) {
				float FramePer = 0.f;
				if (pEndFrame->frameNo - pStartFrame->frameNo != 0) {
					FramePer = (AnimTime - static_cast<float>(pStartFrame->frameNo)) / static_cast<float>(pEndFrame->frameNo - pStartFrame->frameNo);
					FramePer = std::clamp(FramePer, 0.f, 1.f);
				}
				auto X = Util::Lerp(pStartFrame->LocalMatrix.pos().x, pEndFrame->LocalMatrix.pos().x, pStartFrame->Interpolation.x.EvaluateBezier(FramePer));
				auto Y = Util::Lerp(pStartFrame->LocalMatrix.pos().y, pEndFrame->LocalMatrix.pos().y, pStartFrame->Interpolation.y.EvaluateBezier(FramePer));
				auto Z = Util::Lerp(pStartFrame->LocalMatrix.pos().z, pEndFrame->LocalMatrix.pos().z, pStartFrame->Interpolation.z.EvaluateBezier(FramePer));
				auto Rot = Util::Lerp(pStartFrame->LocalMatrix.rotation(), pEndFrame->LocalMatrix.rotation(), pStartFrame->Interpolation.r.EvaluateBezier(FramePer));
				Ret.LocalMatrix = Rot * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(X, Y, Z));
			}
			else {
				Ret.LocalMatrix = pStartFrame->LocalMatrix;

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
	int id = -1;
	std::vector<MorphP> morph;

	MorphP GetNow(float AnimTime) const {
		MorphP Ret{};
		Ret.frameNo = static_cast<uint32_t>(AnimTime);
		const MorphP* pStartFrame = nullptr;
		const MorphP* pEndFrame = nullptr;
		for (size_t loop = 0; loop < this->morph.size(); ++loop) {
			auto& mps = this->morph.at(loop);
			if (Ret.frameNo >= mps.frameNo) {
				pStartFrame = &this->morph.at(static_cast<size_t>(loop) % this->morph.size());
				pEndFrame = &this->morph.at(static_cast<size_t>(loop + 1) % this->morph.size());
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

static float CalcWeightError(const MorphP& p, const MorphP& p1, const MorphP& p2) {
	if (p1.frameNo == p2.frameNo) {
		return std::abs(p.weight - p1.weight);
	}
	// 線形補間したときの予測ウェイト
	float t = static_cast<float>(p.frameNo - p1.frameNo) / static_cast<float>(p2.frameNo - p1.frameNo);
	float interpolatedWeight = p1.weight + (p2.weight - p1.weight) * t;
	return std::abs(p.weight - interpolatedWeight);
}

// RDP法による再帰的なキーフレーム間引き
static void SimplifyRDP(const std::vector<MorphP>& points, size_t startIdx, size_t endIdx, float epsilon, std::vector<bool>& keep) {
	if (endIdx <= startIdx + 1) return;

	float maxError = 0.0f;
	size_t maxIdx = startIdx;

	for (size_t i = startIdx + 1; i < endIdx; ++i) {
		float err = CalcWeightError(points[i], points[startIdx], points[endIdx]);
		if (err > maxError) {
			maxError = err;
			maxIdx = i;
		}
	}

	// 許容誤差(epsilon)を超える点があれば、その点を残して左右に分割
	if (maxError > epsilon) {
		keep[maxIdx] = true;
		SimplifyRDP(points, startIdx, maxIdx, epsilon, keep);
		SimplifyRDP(points, maxIdx, endIdx, epsilon, keep);
	}
}

struct Animation {
	char filesignature[30]{};
	char modelname[20]{};
	std::vector<Motion> motion{};
	std::vector<Morph> morph{};

	std::vector<MotionAnim> motionP{};
	std::vector<MorphAnim> morphP{};
	std::vector<MorphAnim> armAnimP{};
private:
	// 文字列を特定の区切り文字で分割するヘルパー関数
	static std::vector<std::string> SplitString(const std::string& str, char delim) {
		std::vector<std::string> elems;
		std::stringstream ss(str);
		std::string item;
		while (std::getline(ss, item, delim)) {
			elems.push_back(item);
		}
		return elems;
	}

	// RDP法用の軽量キャッシュ構造体（毎回行列→クォータニオン変換するのを防ぐ）
	struct MotionKeyCache {
		size_t frameNo{};
		Util::VECTOR3D pos{};
		Quat rot{};
	};

	// 誤差計算（将来的にスプライン補間へ差し替える場合はここを変更する）
	static void CalcMotionError(
		const MotionKeyCache& p,
		const MotionKeyCache& p1,
		const MotionKeyCache& p2,
		float& outPosError,
		float& outRotErrorRad)
	{
		if (p1.frameNo == p2.frameNo) {
			outPosError = 0.0f;
			outRotErrorRad = 0.0f;
			return;
		}

		// ※将来スプライン補間にする場合は、この t を補間カーブで変換した値にする
		float t = static_cast<float>(p.frameNo - p1.frameNo) / static_cast<float>(p2.frameNo - p1.frameNo);

		// 1. 位置の線形補間と誤差（距離）
		Util::VECTOR3D interpPos = Util::VECTOR3D::vget(
			p1.pos.x + (p2.pos.x - p1.pos.x) * t,
			p1.pos.y + (p2.pos.y - p1.pos.y) * t,
			p1.pos.z + (p2.pos.z - p1.pos.z) * t
		);
		float dx = p.pos.x - interpPos.x;
		float dy = p.pos.y - interpPos.y;
		float dz = p.pos.z - interpPos.z;
		outPosError = std::sqrt(dx * dx + dy * dy + dz * dz);

		// 2. 回転の球面線形補間と誤差（角度ラジアン）
		Quat interpRot = SlerpQuat(p1.rot, p2.rot, t);
		outRotErrorRad = CalcQuatAngleDiff(p.rot, interpRot);
	}

	static void SimplifyMotionRDP(
		const std::vector<MotionKeyCache>& points,
		size_t startIdx,
		size_t endIdx,
		float posEpsilon,
		float rotEpsilonRad,
		std::vector<bool>& keep)
	{
		if (endIdx <= startIdx + 1) return;

		float maxNormalizedError = 0.0f;
		size_t maxIdx = startIdx;

		for (size_t i = startIdx + 1; i < endIdx; ++i) {
			float posErr = 0.0f;
			float rotErr = 0.0f;
			CalcMotionError(points[i], points[startIdx], points[endIdx], posErr, rotErr);

			// 位置と回転の誤差を許容値で割って正規化し、大きい方を採用
			float normErr = std::max(posErr / posEpsilon, rotErr / rotEpsilonRad);
			if (normErr > maxNormalizedError) {
				maxNormalizedError = normErr;
				maxIdx = i;
			}
		}

		// どちらかの誤差が許容値(1.0)を超えていたら分割
		if (maxNormalizedError > 1.0f) {
			keep[maxIdx] = true;
			SimplifyMotionRDP(points, startIdx, maxIdx, posEpsilon, rotEpsilonRad, keep);
			SimplifyMotionRDP(points, maxIdx, endIdx, posEpsilon, rotEpsilonRad, keep);
		}
	}
public:
	auto GetAnimTotalTime() const noexcept {
		uint32_t frameMax = 0;
		for (auto& mp : armAnimP) {
			for (auto& mpp : mp.morph) {
				if (frameMax <= mpp.frameNo) {
					frameMax = mpp.frameNo;
				}
			}
		}
		for (auto& mp : morphP) {
			for (auto& mpp : mp.morph) {
				if (frameMax <= mpp.frameNo) {
					frameMax = mpp.frameNo;
				}
			}
		}
		for (auto& mp : motionP) {
			for (auto& mpp : mp.motion) {
				if (frameMax <= mpp.frameNo) {
					frameMax = mpp.frameNo;
				}
			}
		}
		return frameMax;
	}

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
	//vmd空の読み書き
	void Load(std::string FilePath) {
		std::ifstream file(FilePath, std::ios::binary);
		if (file) {
			file.read(filesignature, sizeof(filesignature));
			file.read(modelname, sizeof(modelname));
			uint32_t motioncount{};
			file.read(reinterpret_cast<char*>(&motioncount), sizeof(motioncount));
			if (motioncount > 0) {
				motion.resize(motioncount);
				file.read(reinterpret_cast<char*>(motion.data()),
					static_cast<std::streamsize>(motion.size() * sizeof(Motion)));
			}
			uint32_t morphcount{};
			file.read(reinterpret_cast<char*>(&morphcount), sizeof(morphcount));
			if (morphcount > 0) {
				morph.resize(morphcount);
				file.read(reinterpret_cast<char*>(morph.data()),
					static_cast<std::streamsize>(morph.size() * sizeof(Morph)));
			}
		}
	}
	void Perse() {
		if (motion.size() > 0) {
			motionP.clear();
			motionP.reserve(motion.size());
			for (auto& m : motion) {
				std::string Name = m.Name;
				MotionAnim* pMotionP = GetMotionP(Name);
				if (!pMotionP) {
					motionP.emplace_back();
					motionP.back().id = -1;
					motionP.back().Name = Name;
					pMotionP = &motionP.back();
				}
				//
				pMotionP->motion.emplace_back();
				auto& mpp = pMotionP->motion.back();
				mpp.frameNo = m.frameNo;
				mpp.LocalMatrix = ((Util::Matrix4x4)CreateRotationMatrixFromMMDQuaternion(m.RotationX, m.RotationY, m.RotationZ, m.RotationW)) *
					Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(m.PositionX, m.PositionY, m.PositionZ));
				mpp.Interpolation = VmdInterpolation::FromRawData(m.EasingData);
			}
		}
		if (morph.size() > 0) {
			morphP.clear();
			morphP.reserve(morph.size());
			for (auto& m : morph) {
				std::string Name = m.Name;
				MorphAnim* pMorphP = GetMorphP(Name);
				if (!pMorphP) {
					morphP.emplace_back();
					morphP.back().Name = Name;
					morphP.back().id = -1;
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
	//datからの読み書き
	static void SaveMotion(const char* Path, std::vector<MotionAnim>* MotionList) {
		std::ofstream out(Path);
		if (!out.is_open()) return;
		out << std::fixed << std::setprecision(6);
		for (auto& mp : *MotionList) {
			for (auto& mpa : mp.motion) {
				// 回転をクォータニオンとして取得
				auto q = CreateMMDQuaternionFromRotationMatrix(mpa.LocalMatrix.rotation().get());
				auto pos = mpa.LocalMatrix.pos();

				// フォーマット: 名前:フレーム番号:posX,posY,posZ:rotX,rotY,rotZ,rotW
				out << std::string(mp.Name).substr(0, 14) << ":"
					<< mpa.frameNo << ":"
					<< pos.x << "," << pos.y << "," << pos.z << ":"
					<< q.x << "," << q.y << "," << q.z << "," << q.w << "\n";
			}
			out << "\n";
		}
	}
	static void SaveMorph(const char* Path, std::vector<MorphAnim>* MorphList) {
		std::ofstream out(Path);
		for (auto& mp : *MorphList) {
			for (auto& mpa : mp.morph) {
				std::string Mes;
				Mes += std::string(mp.Name).substr(0, 14);
				Mes += ":";
				Mes += std::to_string(mpa.frameNo);
				Mes += ":";
				Mes += std::format("{:.2f}", mpa.weight);
				out << Mes << "\n";
			}
			out << "\n";
		}
	}

	static void LoadMorph(const char* Path, std::vector<MorphAnim>* MorphList) {
		std::ifstream in(Path);
		if (!in.is_open()) return;
		MorphList->clear();
		std::string line;
		MorphAnim* pMorphP = nullptr;

		while (std::getline(in, line)) {
			// 改行コード(\r)が残っている場合の対策
			if (!line.empty() && line.back() == '\r') {
				line.pop_back();
			}

			// 空行はモーフの区切りなので、現在のポインタをリセットして次の行へ
			if (line.empty()) {
				pMorphP = nullptr;
				continue;
			}

			// ':' の位置を検索して文字列を分割
			size_t pos1 = line.find(':');
			size_t pos2 = line.find(':', pos1 + 1);

			if (pos1 != std::string::npos && pos2 != std::string::npos) {
				std::string nameStr = line.substr(0, pos1);
				std::string frameStr = line.substr(pos1 + 1, pos2 - pos1 - 1);
				std::string weightStr = line.substr(pos2 + 1);

				// 新しいモーフの開始、または名前が変わった場合に要素を追加
				if (pMorphP == nullptr || pMorphP->Name != nameStr) {
					MorphList->emplace_back();
					pMorphP = &MorphList->back();
					pMorphP->Name = nameStr;
					pMorphP->id = -1;
				}

				// フレームとウェイトを追加
				pMorphP->morph.emplace_back();
				auto& mpp = pMorphP->morph.back();
				mpp.frameNo = std::stoi(frameStr); // frameNoの型がunsigned long等の場合はstd::stoulに変更
				mpp.weight = std::stof(weightStr);
			}
		}
	}
	static void LoadMotion(const char* Path, std::vector<MotionAnim>* MotionList) {
		std::ifstream in(Path);
		if (!in.is_open()) return;

		MotionList->clear();
		std::string line;
		MotionAnim* pMotionP = nullptr;

		while (std::getline(in, line)) {
			if (!line.empty() && line.back() == '\r') {
				line.pop_back();
			}
			if (line.empty()) {
				pMotionP = nullptr;
				continue;
			}

			// ':' で大きく4つに分割 [0]:名前, [1]:フレーム, [2]:位置, [3]:回転
			std::vector<std::string> parts = SplitString(line, ':');
			if (parts.size() >= 4) {
				std::string nameStr = parts[0];
				int frameNo = std::stoi(parts[1]);

				std::vector<std::string> posParts = SplitString(parts[2], ',');
				std::vector<std::string> rotParts = SplitString(parts[3], ',');

				if (posParts.size() >= 3 && rotParts.size() >= 4) {
					if (pMotionP == nullptr || pMotionP->Name != nameStr) {
						MotionList->emplace_back();
						pMotionP = &MotionList->back();
						pMotionP->id = -1;
						pMotionP->Name = nameStr;
					}

					pMotionP->motion.emplace_back();
					auto& mpp = pMotionP->motion.back();
					mpp.frameNo = frameNo;

					// 位置の復元
					float px = std::stof(posParts[0]);
					float py = std::stof(posParts[1]);
					float pz = std::stof(posParts[2]);
					Util::VECTOR3D Pos = Util::VECTOR3D::vget(px, py, pz);

					// 回転の復元（クォータニオンから行列へ）
					float rx = std::stof(rotParts[0]);
					float ry = std::stof(rotParts[1]);
					float rz = std::stof(rotParts[2]);
					float rw = std::stof(rotParts[3]);
					Util::Matrix4x4 Rot = CreateRotationMatrixFromMMDQuaternion(rx,ry,rz,rw);

					mpp.LocalMatrix = Rot * Util::Matrix4x4::Mtrans(Pos);
				}
			}
		}
	}

	static void OptimizeMorph(std::vector<MorphAnim>* MorphList, float epsilon = 0.005f) {
		if (!MorphList) return;

		// 1. キーフレームの間引き (RDP法)
		for (auto& mp : *MorphList) {
			if (mp.morph.size() <= 2) continue;

			std::vector<bool> keep(mp.morph.size(), false);
			keep.front() = true; // 最初は必ず残す
			keep.back() = true;  // 最後は必ず残す

			SimplifyRDP(mp.morph, 0, mp.morph.size() - 1, epsilon, keep);

			std::vector<MorphP> morphBuffer;
			morphBuffer.reserve(mp.morph.size());
			for (size_t i = 0; i < mp.morph.size(); ++i) {
				if (keep[i]) {
					morphBuffer.push_back(mp.morph[i]);
				}
			}
			mp.morph = std::move(morphBuffer);
		}

		// 2. ウェイトがすべてほぼ0のモーフを削除 (erase-removeイディオムで高速化)
		MorphList->erase(
			std::remove_if(MorphList->begin(), MorphList->end(), [epsilon](const MorphAnim& mp) {
				if (mp.morph.empty()) return true;
				for (const auto& mps : mp.morph) {
					if (std::abs(mps.weight) > epsilon) {
						return false; // 0以外のウェイトがあるので残す
					}
				}
				return true; // すべて0なので削除
				}),
			MorphList->end()
		);
	}
	static void OptimizeMotion(
		std::vector<MotionAnim>* MotionList,
		float posEpsilon = 0.000005f,                  // 位置の許容誤差（MMD単位なら0.005〜0.01程度）
		float rotEpsilonRad = Util::deg2rad(0.005f))  // 回転の許容誤差（0.5度程度）
	{
		if (!MotionList) return;

		// 1. ほぼ初期値（移動なし・回転なし）のボーンを丸ごと排除
		MotionList->erase(
			std::remove_if(MotionList->begin(), MotionList->end(), [](const MotionAnim& mp) {
				if (mp.motion.empty()) return true;
				for (const auto& mpa : mp.motion) {
					if (!mpa.LocalMatrix.isIdentity()) {
						return false;

					}
				}
				return true; // すべて初期値付近なら削除
				}),
			MotionList->end()
		);
		// 2. 各ボーンのキーフレームをRDP法で間引き
		for (auto& mp : *MotionList) {
			if (mp.motion.size() <= 2) continue;

			// 計算高速化のため事前に座標とクォータニオンを抽出
			std::vector<MotionKeyCache> cache(mp.motion.size());
			for (size_t i = 0; i < mp.motion.size(); ++i) {
				cache[i].frameNo = mp.motion[i].frameNo;
				cache[i].pos = mp.motion[i].LocalMatrix.pos();
				cache[i].rot = CreateMMDQuaternionFromRotationMatrix(mp.motion[i].LocalMatrix.rotation().get());
			}

			std::vector<bool> keep(mp.motion.size(), false);
			keep.front() = true;
			keep.back() = true;

			SimplifyMotionRDP(cache, 0, cache.size() - 1, posEpsilon, rotEpsilonRad, keep);

			// 残すキーだけを新しい配列に詰める
			std::vector<decltype(mp.motion)::value_type> motionBuffer;
			motionBuffer.reserve(mp.motion.size());
			for (size_t i = 0; i < mp.motion.size(); ++i) {
				if (keep[i]) {
					motionBuffer.push_back(std::move(mp.motion[i]));
				}
			}
			mp.motion = std::move(motionBuffer);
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

	SlingPos,
	SlingZVec,
	SlingYVec,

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

	"SlingPos",//todo
	"SlingZVec",//todo
	"SlingYVec",//todo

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

class Base {
public:
	Draw::MV1 model;
	std::vector<Frames>							m_Frames;
public:
	auto GetFrameLocalMatC(size_t frame) const noexcept { return model.GetFrameLocalMatrix(m_Frames[frame].FrameID); }
	auto GetFrameWorldMatC(size_t frame) const noexcept { return model.GetFrameLocalWorldMatrix(m_Frames[frame].FrameID); }
public:
	void LoadC() {
		Draw::MV1::Load("data/model_rig.pmx", &model);
		Draw::MV1::SetAnime(&model, model);

		{
			m_Frames.clear();
			m_Frames.resize(static_cast<size_t>(sizeof(CharaFrameName) / sizeof(CharaFrameName[0])));
			for (auto& f : m_Frames) {
				f.FrameID = InvalidID;
			}
			size_t count = 0;
			for (int frameNum = 0, Max = model.GetFrameNum(); frameNum < Max; ++frameNum) {
				if (model.GetFrameName(frameNum) == CharaFrameName[static_cast<int>(count)]) {
					// そのフレームを登録
					m_Frames[count].FrameID = frameNum;
					//m_Frames[count].LocalMat = Util::Matrix4x4::Mtrans(model.GetFrameLocalMatrix(m_Frames[count].FrameID).pos());
					m_Frames[count].LocalMat = model.GetFrameLocalMatrix(m_Frames[count].FrameID);
					m_Frames[count].WorldMat = GetFrameWorldMatC(count);
				}
				else if (frameNum < Max - 1) {
					continue;// 飛ばす
				}
				++count;
				frameNum = 0;
				if (count >= m_Frames.size()) {
					break;
				}
			}
		}
	}
};

class Gun : public Base {
public:
	void Load() {
		Draw::MV1::Load("data/Mod870/model.pmd", &model);
		Draw::MV1::SetAnime(&model, model);
		{
			m_Frames.clear();
			m_Frames.resize(static_cast<size_t>(sizeof(GunFrameName) / sizeof(GunFrameName[0])));
			for (auto& f : m_Frames) {
				f.FrameID = InvalidID;
			}
			size_t count = 0;
			for (int frameNum = 0, Max = model.GetFrameNum(); frameNum < Max; ++frameNum) {
				if (model.GetFrameName(frameNum) == GunFrameName[static_cast<int>(count)]) {
					// そのフレームを登録
					m_Frames[count].FrameID = frameNum;
					//m_Frames[count].LocalMat = Util::Matrix4x4::Mtrans(model.GetFrameLocalMatrix(m_Frames[count].FrameID).pos());
					m_Frames[count].LocalMat = model.GetFrameLocalMatrix(m_Frames[count].FrameID);
					m_Frames[count].WorldMat = GetFrameWorldMatC(count);
				}
				else if (frameNum < Max - 1) {
					continue;// 飛ばす
				}
				++count;
				frameNum = 0;
				if (count >= m_Frames.size()) {
					break;
				}
			}
		}
	}
	auto GetFrameLocalMat(GunFrame frame) const noexcept { return GetFrameLocalMatC(static_cast<size_t>(frame)); }
	auto GetFrameWorldMat(GunFrame frame) const noexcept { return GetFrameWorldMatC(static_cast<size_t>(frame)); }
public:
	//手のリグ設定
	auto			GetBaseLeftHandMat(void) const noexcept {
		Util::VECTOR3D HandPos = GetFrameWorldMat(GunFrame::LeftHandPos).pos();
		Util::VECTOR3D Handyvec = GetFrameWorldMat(GunFrame::LeftHandYVec).pos() - HandPos;
		Util::VECTOR3D Handzvec = GetFrameWorldMat(GunFrame::LeftHandZVec).pos() - HandPos;
		return (
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::forward(), Util::deg2rad(45)) *
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(90))
			) *
			Util::Matrix4x4::Axis1(Handyvec.normalized(), Handzvec.normalized() * -1.f, HandPos);
	}
	auto			GetBaseRightHandMat(void) const noexcept {
		Util::VECTOR3D HandPos = GetFrameWorldMat(GunFrame::RightHandPos).pos();
		Util::VECTOR3D Handyvec = GetFrameWorldMat(GunFrame::RightHandYVec).pos() - HandPos;
		Util::VECTOR3D Handzvec = GetFrameWorldMat(GunFrame::RightHandZVec).pos() - HandPos;


		return (
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::forward(), Util::deg2rad(-45)) *
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-90))
			) *
			Util::Matrix4x4::Axis1(Handyvec.normalized(), Handzvec.normalized() * -1.f, HandPos);
	}
};

class ReferenceChara : public Base {
public:
	void Load() {
		Draw::MV1::Load("data/model_rig.pmx", &model);
		Draw::MV1::SetAnime(&model, model);

		{
			m_Frames.clear();
			m_Frames.resize(static_cast<size_t>(sizeof(CharaFrameName) / sizeof(CharaFrameName[0])));
			for (auto& f : m_Frames) {
				f.FrameID = InvalidID;
			}
			size_t count = 0;
			for (int frameNum = 0, Max = model.GetFrameNum(); frameNum < Max; ++frameNum) {
				if (model.GetFrameName(frameNum) == CharaFrameName[static_cast<int>(count)]) {
					// そのフレームを登録
					m_Frames[count].FrameID = frameNum;
					//m_Frames[count].LocalMat = Util::Matrix4x4::Mtrans(model.GetFrameLocalMatrix(m_Frames[count].FrameID).pos());
					m_Frames[count].LocalMat = model.GetFrameLocalMatrix(m_Frames[count].FrameID);
					m_Frames[count].WorldMat = GetFrameWorldMatC(count);
				}
				else if (frameNum < Max - 1) {
					continue;// 飛ばす
				}
				++count;
				frameNum = 0;
				if (count >= m_Frames.size()) {
					break;
				}
			}
		}
	}
public:
	auto GetFrameLocalMat(CharaFrame frame) const noexcept { return GetFrameLocalMatC(static_cast<size_t>(frame)); }
	auto GetFrameWorldMat(CharaFrame frame) const noexcept { return GetFrameWorldMatC(static_cast<size_t>(frame)); }
	auto GetGunLeftHandMat() const noexcept { return GetFrameWorldMat(CharaFrame::LeftWrist); }
	auto GetGunRightHandMat() const noexcept { return GetFrameWorldMat(CharaFrame::RightWrist); }
	//銃の座標設定
	auto			GetGunBaseMat() noexcept {
		return Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-90))
			* GetFrameWorldMat(CharaFrame::Dummy);
	}
	//Referenceモデルの更新
	void ReferenceSetup(float Frame, Animation* pAnim) {
		model.SetAnim(0).SetTime(Frame);
		model.SetAnim(0).SetPer(1.f);
		model.SetAnim(1).SetPer(pAnim->GetMorphP("右手グー")->GetNow(Frame).weight);		//モーフをぐーに
		model.SetAnim(2).SetPer(pAnim->GetMorphP("左手グー")->GetNow(Frame).weight);		//モーフをぐーに
		model.SetAnim(3).SetPer(pAnim->GetMorphP("右手パー")->GetNow(Frame).weight);		//モーフをぐーに
		model.FlipAnimAll();
		model.SetMatrix(Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(-1.f, -1.f, -2.0f)));		//位置調整
	}
};

class Chara : public Base {
public:
	Animation anim;
public:
	void Load() {
		Draw::MV1::Load("data/Main/model.mv1", &model);
		Draw::MV1::SetAnime(&model, model);

		{
			m_Frames.clear();
			m_Frames.resize(static_cast<size_t>(sizeof(CharaFrameName) / sizeof(CharaFrameName[0])));
			for (auto& f : m_Frames) {
				f.FrameID = InvalidID;
			}
			size_t count = 0;
			for (int frameNum = 0, Max = model.GetFrameNum(); frameNum < Max; ++frameNum) {
				if (model.GetFrameName(frameNum) == CharaFrameName[static_cast<int>(count)]) {
					// そのフレームを登録
					m_Frames[count].FrameID = frameNum;
					//m_Frames[count].LocalMat = Util::Matrix4x4::Mtrans(model.GetFrameLocalMatrix(m_Frames[count].FrameID).pos());
					m_Frames[count].LocalMat = model.GetFrameLocalMatrix(m_Frames[count].FrameID);
					m_Frames[count].WorldMat = GetFrameWorldMatC(count);
				}
				else if (frameNum < Max - 1) {
					continue;// 飛ばす
				}
				++count;
				frameNum = 0;
				if (count >= m_Frames.size()) {
					break;
				}
			}
		}
	}
public:
	void MakeFinger(ReferenceChara* pReferenceChara);
	void MakeAnim(ReferenceChara* pReferenceChara);
public:
	auto GetFrameLocalMat(CharaFrame frame) const noexcept { return GetFrameLocalMatC(static_cast<size_t>(frame)); }
	auto GetFrameWorldMat(CharaFrame frame) const noexcept { return GetFrameWorldMatC(static_cast<size_t>(frame)); }

	void SetRightArmMat(const Util::Matrix4x4& Mat) {
		Draw::IK_RightArm(&model,
			m_Frames[static_cast<size_t>(CharaFrame::RightArm)].FrameID,
			m_Frames[static_cast<size_t>(CharaFrame::RightArm)].LocalMat,
			m_Frames[static_cast<size_t>(CharaFrame::RightArm2)].FrameID,
			m_Frames[static_cast<size_t>(CharaFrame::RightArm2)].LocalMat,
			m_Frames[static_cast<size_t>(CharaFrame::RightWrist)].FrameID,
			m_Frames[static_cast<size_t>(CharaFrame::RightWrist)].LocalMat,
			Mat
		);
	}
	void SetLeftArmMat(const Util::Matrix4x4& Mat) {
		Draw::IK_LeftArm(&model,
			m_Frames[static_cast<size_t>(CharaFrame::LeftArm)].FrameID,
			m_Frames[static_cast<size_t>(CharaFrame::LeftArm)].LocalMat,
			m_Frames[static_cast<size_t>(CharaFrame::LeftArm2)].FrameID,
			m_Frames[static_cast<size_t>(CharaFrame::LeftArm2)].LocalMat,
			m_Frames[static_cast<size_t>(CharaFrame::LeftWrist)].FrameID,
			m_Frames[static_cast<size_t>(CharaFrame::LeftWrist)].LocalMat,
			Mat
		);
	}
	//銃の座標設定
	auto			GetSlingMat(void) const noexcept {
		Util::VECTOR3D Pos = GetFrameWorldMat(CharaFrame::SlingPos).pos();
		Util::VECTOR3D yvec = GetFrameWorldMat(CharaFrame::SlingYVec).pos() - Pos;
		Util::VECTOR3D zvec = GetFrameWorldMat(CharaFrame::SlingZVec).pos() - Pos;
		return Util::Matrix4x4::Axis1(yvec.normalized(), zvec.normalized() * -1.f, Pos);
	}
};

struct FingerAnimInfo {
	CharaFrame startFrame;
	CharaFrame endFrame;
	int animIndex;
	VECTOR bendAxis; // その指が「曲がる」ときのローカル回転軸// ※bendAxis はMMD標準ボーン（左手系）を想定した初期値です。
};
const FingerAnimInfo fingerList[] = {
	{ CharaFrame::RightThumb1,  CharaFrame::RightThumb2,  14,     VNorm(VGet(0.f, 0.5f, 1.f)) }, // 右親指
	{ CharaFrame::RightIndex1,  CharaFrame::RightIndex3,  15,     VGet(0.f,  0.f,  1.f) },        // 右人指
	{ CharaFrame::RightMiddle1, CharaFrame::RightMiddle3, 16,     VGet(0.f,  0.f,  1.f) },        // 右中指
	{ CharaFrame::RightRing1,   CharaFrame::RightRing3,   17,     VGet(0.f,  0.f,  1.f) },        // 右薬指
	{ CharaFrame::RightLittle1, CharaFrame::RightLittle3, 18,     VGet(0.f,  0.f,  1.f) },        // 右小指
	{ CharaFrame::LeftThumb1,   CharaFrame::LeftThumb2,   14 + 5, VNorm(VGet(0.f,  -0.5f,  -1.f)) }, // 左親指
	{ CharaFrame::LeftIndex1,   CharaFrame::LeftIndex3,   20,     VGet(0.f,  0.f,   -1.f) },        // 左人指
	{ CharaFrame::LeftMiddle1,  CharaFrame::LeftMiddle3,  21,     VGet(0.f,  0.f,   -1.f) },        // 左中指
	{ CharaFrame::LeftRing1,    CharaFrame::LeftRing3,    22,     VGet(0.f,  0.f,   -1.f) },        // 左薬指
	{ CharaFrame::LeftLittle1,  CharaFrame::LeftLittle3,  23,     VGet(0.f,  0.f,   -1.f) },        // 左小指
};
