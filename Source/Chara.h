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

//ReplaceVmdBoneName("data/Model/Mod870/model000.vmd", "data/Model/Mod870/model000.vmd","ポンプアクショ","ポンプアクショ");
//ReplaceVmdBoneName("data/Model/Mod870/model000.vmd", "data/Model/Mod870/model000.vmd", "ローディングカ", "ローディングカ");

static bool ReplaceVmdBoneName(const std::string& inputPath, const std::string& outputPath,
	const std::string& targetPrefix, const std::string& newName) {
	if (newName.size() > 14) {
		return false;
	}

	std::ifstream ifs(inputPath, std::ios::binary);
	if (!ifs) return false;

	std::vector<char> buffer((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
	ifs.close();

	// VMDヘッダ(30 + 20 = 50バイト)の直後にボーンフレーム数(4バイト)がある
	if (buffer.size() < 54) return false;

	uint32_t frameCount = 0;
	std::memcpy(&frameCount, &buffer[50], sizeof(uint32_t));

	size_t offset = 54;
	const size_t recordSize = 111;

	for (uint32_t loop = 0; loop < frameCount; ++loop) {
		if (offset + recordSize > buffer.size()) break;

		// 先頭15バイトが targetPrefix で始まっているか判定
		if (std::strncmp(&buffer[offset], targetPrefix.c_str(), targetPrefix.size()) == 0) {
			// 15バイト領域を一度 0x00 でクリアしてから新しい名前をコピー
			std::memset(&buffer[offset], 0, 15);
			std::memcpy(&buffer[offset], newName.c_str(), newName.size());
		}
		offset += recordSize;
	}

	// 親ディレクトリが指定されていて、存在しない場合は作成
	std::filesystem::path path = outputPath;
	if (path.has_parent_path()) {
		std::filesystem::create_directories(path.parent_path());
	}
	std::ofstream ofs(outputPath, std::ios::binary);
	if (!ofs) return false;
	ofs.write(buffer.data(), buffer.size());
	return true;
}

// ==========================================
// 数学・クォータニオンユーティリティ
// ==========================================
namespace MathUtil {
	struct Quat {
		float x{ 0.f }, y{ 0.f }, z{ 0.f }, w{ 1.f };
	};

	// MMD(VMD)のクォータニオンからDxLibの回転行列を生成
	inline MATRIX CreateRotationMatrixFromMMDQuaternion(float x, float y, float z, float w) noexcept {
		w = std::clamp(w, -1.0f, 1.0f);
		float angle = 2.0f * std::acos(w);
		float sinHalfAngle = std::sqrt(x * x + y * y + z * z);

		if (sinHalfAngle < 1e-6f) {
			return MGetIdent();
		}
		VECTOR axis = VGet(x / sinHalfAngle, y / sinHalfAngle, z / sinHalfAngle);
		return MGetRotAxis(axis, angle);
	}

	// クォータニオンの正規化
	inline Quat Normalize(const Quat& q) noexcept {
		float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
		if (len <= 1e-6f) return { 0.0f, 0.0f, 0.0f, 1.0f };
		float inv = 1.0f / len;
		return { q.x * inv, q.y * inv, q.z * inv, q.w * inv };
	}

	// 回転行列からMMD形式のクォータニオンへ逆変換（datファイル保存用）
	inline Quat CreateMMDQuaternionFromRotationMatrix(const MATRIX& mat) noexcept {
		const auto& m = mat.m;
		Quat q{};
		float trace = m[0][0] + m[1][1] + m[2][2];

		if (trace > 0.0f) {
			float s = 0.5f / std::sqrt(trace + 1.0f);
			q.w = 0.25f / s;
			q.x = (m[1][2] - m[2][1]) * s;
			q.y = (m[2][0] - m[0][2]) * s;
			q.z = (m[0][1] - m[1][0]) * s;
		}
		else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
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
		return Normalize(q);
	}

	// クォータニオンの球面線形補間（Slerp）
	inline Quat Slerp(const Quat& q1, const Quat& q2, float t) noexcept {
		float dot = q1.x * q2.x + q1.y * q2.y + q1.z * q2.z + q1.w * q2.w;
		Quat target = q2;
		// 最短経路を通るように符号を反転
		if (dot < 0.0f) {
			dot = -dot;
			target = { -q2.x, -q2.y, -q2.z, -q2.w };
		}
		dot = std::clamp(dot, -1.0f, 1.0f);

		// 角度差が極めて小さい場合は線形補間（NLerp）で代用
		if (dot > 0.9995f) {
			return Normalize({
				q1.x + (target.x - q1.x) * t,
				q1.y + (target.y - q1.y) * t,
				q1.z + (target.z - q1.z) * t,
				q1.w + (target.w - q1.w) * t
			});
		}

		float theta0 = std::acos(dot);
		float theta = theta0 * t;
		float sinTheta = std::sin(theta);
		float sinTheta0 = std::sin(theta0);

		float s0 = std::cos(theta) - dot * sinTheta / sinTheta0;
		float s1 = sinTheta / sinTheta0;

		return {
			s0 * q1.x + s1 * target.x,
			s0 * q1.y + s1 * target.y,
			s0 * q1.z + s1 * target.z,
			s0 * q1.w + s1 * target.w
		};
	}

	// 2つのクォータニオン間の角度差（ラジアン）を算出（キーフレーム間引きの誤差判定用）
	inline float CalcAngleDiff(const Quat& q1, const Quat& q2) noexcept {
		float dot = std::abs(q1.x * q2.x + q1.y * q2.y + q1.z * q2.z + q1.w * q2.w);
		return 2.0f * std::acos(std::clamp(dot, 0.0f, 1.0f));
	}

	// 回転行列から指定の曲げ軸（bendAxis）に対する符号付き回転角を抽出（指の曲げ具合算出用）
	inline float GetSignedMatrixRotationAngle(const MATRIX& mat, const VECTOR& bendAxis) noexcept {
		float trace = mat.m[0][0] + mat.m[1][1] + mat.m[2][2];
		float cosTheta = std::clamp((trace - 1.0f) * 0.5f, -1.0f, 1.0f);
		float angle = std::acos(cosTheta);

		VECTOR rotAxis{
			mat.m[1][2] - mat.m[2][1],
			mat.m[2][0] - mat.m[0][2],
			mat.m[0][1] - mat.m[1][0]
		};

		float dot = rotAxis.x * bendAxis.x + rotAxis.y * bendAxis.y + rotAxis.z * bendAxis.z;
		return (dot < 0.0f) ? -angle : angle;
	}
}

// ==========================================
// VMD補間・バイナリ構造体
// ==========================================
// MMDの3次ベジェ補間曲線パラメータ
struct BezierParam {
	float x1, y1;
	float x2, y2;

	// 時間割合 t (0.0～1.0) に対するベジェ曲線上の補間値 y を二分探索で計算
	float EvaluateBezier(float t) const noexcept {
		if (t <= 0.0f) return 0.0f;
		if (t >= 1.0f) return 1.0f;
		if (x1 == y1 && x2 == y2) return t; // 直線補間なら即リターン

		float low = 0.0f, high = 1.0f, s = t;
		for (int loop = 0; loop < 16; ++loop) {
			s = (low + high) * 0.5f;
			float invS = 1.0f - s;
			float x = 3.0f * invS * invS * s * x1 + 3.0f * invS * s * s * x2 + s * s * s;
			if (x < t) low = s;
			else high = s;
		}
		float invS = 1.0f - s;
		return 3.0f * invS * invS * s * y1 + 3.0f * invS * s * s * y2 + s * s * s;
	}
};

// xyz移動および回転(R)の4軸分の補間曲線
struct VmdInterpolation {
	BezierParam x, y, z, r;

	// VMDの64バイト補間データから各軸の制御点(0～127)を0.0～1.0に正規化して抽出
	static VmdInterpolation FromRawData(const uint8_t raw[64]) noexcept {
		auto extract = [&](int idx) -> BezierParam {
			return {
				raw[16 + idx + 0] / 127.0f,
				raw[16 + idx + 4] / 127.0f,
				raw[16 + idx + 8] / 127.0f,
				raw[16 + idx + 12] / 127.0f
			};
		};
		return { extract(0), extract(1), extract(2), extract(3) };
	}
};

// MMD標準のデフォルト線形補間パラメータ (20, 20, 107, 107)
constexpr BezierParam kDefaultBezierParam = { 20.0f / 127.0f, 20.0f / 127.0f, 107.0f / 127.0f, 107.0f / 127.0f };
constexpr VmdInterpolation kDefaultVmdInterpolation = { kDefaultBezierParam, kDefaultBezierParam, kDefaultBezierParam, kDefaultBezierParam };

// VMDバイナリファイルのレコード構造体（パディングなし1バイトアライメント）
#pragma pack(push, 1)
struct VmdMotionRecord {
	char name[15];
	uint32_t frameNo;
	float posX, posY, posZ;
	float rotX, rotY, rotZ, rotW;
	uint8_t easingData[64];
};
struct VmdMorphRecord {
	char name[15];
	uint32_t frameNo;
	float weight;
};
#pragma pack(pop)

// ==========================================
// キーフレーム基底・派生クラス
// ==========================================
// ボーン(MotionKey)とモーフ(MorphKey)のキーフレーム共通基底クラス（CRTP）
template<class T, class BaseT>
class KeyframeBase {
public:
	uint32_t frameNo{};
	virtual ~KeyframeBase() = default;
protected:
	virtual void LerpSub(const T* startKey, const T* endKey, float ratio) = 0;
	virtual void GetSub(const BaseT& data) = 0;
public:
	virtual std::string SerializePayload() const = 0;
	virtual bool DeserializePayload(const std::vector<std::string>& parts) = 0;
	virtual bool IsDefault(float epsilon) const = 0;

	uint32_t GetFrameNo() const noexcept { return frameNo; }
	void FromVmd(const BaseT& data) {
		frameNo = data.frameNo;
		GetSub(data);
	}

	// 前後のキーフレームから現在フレーム(targetFrame)の補間済みキーフレームを生成
	static T Interpolate(const T* startKey, const T* endKey, uint32_t targetFrame) {
		T result{};
		if (endKey) {
			float ratio = 0.f;
			if (endKey->frameNo != startKey->frameNo) {
				ratio = static_cast<float>(targetFrame - startKey->frameNo) / static_cast<float>(endKey->frameNo - startKey->frameNo);
				ratio = std::clamp(ratio, 0.f, 1.f);
			}
			result.LerpSub(startKey, endKey, ratio);
		}
		else {
			result = *startKey;
		}
		result.frameNo = targetFrame;
		return result;
	}
};

// ボーン用キーフレームデータ（ローカル変換行列＋VMDベジェ補間）
class MotionKey : public KeyframeBase<MotionKey, VmdMotionRecord> {
	friend class KeyframeBase<MotionKey, VmdMotionRecord>;
public:
	Util::Matrix4x4 localMatrix{ Util::Matrix4x4::identity() };
	VmdInterpolation interpolation{ kDefaultVmdInterpolation };
protected:
	void LerpSub(const MotionKey* pStart, const MotionKey* pEnd, float ratio) override {
		float x = Util::Lerp(pStart->localMatrix.pos().x, pEnd->localMatrix.pos().x, pStart->interpolation.x.EvaluateBezier(ratio));
		float y = Util::Lerp(pStart->localMatrix.pos().y, pEnd->localMatrix.pos().y, pStart->interpolation.y.EvaluateBezier(ratio));
		float z = Util::Lerp(pStart->localMatrix.pos().z, pEnd->localMatrix.pos().z, pStart->interpolation.z.EvaluateBezier(ratio));
		auto rot = Util::Lerp(pStart->localMatrix.rotation(), pEnd->localMatrix.rotation(), pStart->interpolation.r.EvaluateBezier(ratio));
		localMatrix = rot * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(x, y, z));
	}
	void GetSub(const VmdMotionRecord& data) override {
		localMatrix = static_cast<Util::Matrix4x4>(MathUtil::CreateRotationMatrixFromMMDQuaternion(data.rotX, data.rotY, data.rotZ, data.rotW)) *
			Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(data.posX, data.posY, data.posZ));
		interpolation = VmdInterpolation::FromRawData(data.easingData);
	}
public:
	// テキスト形式（posX:posY:posZ:rotX:rotY:rotZ:rotW）へのシリアライズ
	std::string SerializePayload() const override {
		auto q = MathUtil::CreateMMDQuaternionFromRotationMatrix(localMatrix.rotation().get());
		auto pos = localMatrix.pos();
		auto TruncateTo5Decimals = [](float v) { return static_cast<float>(static_cast<int>(v * 100000.f)) / 100000.f; };
		return std::format("{:.5f}:{:.5f}:{:.5f}:{:.5f}:{:.5f}:{:.5f}:{:.5f}",
			TruncateTo5Decimals(pos.x), TruncateTo5Decimals(pos.y), TruncateTo5Decimals(pos.z),
			TruncateTo5Decimals(q.x), TruncateTo5Decimals(q.y), TruncateTo5Decimals(q.z), TruncateTo5Decimals(q.w));
	}
	bool DeserializePayload(const std::vector<std::string>& parts) override {
		if (parts.size() < 9) return false;
		try {
			Util::VECTOR3D pos = Util::VECTOR3D::vget(std::stof(parts[2]), std::stof(parts[3]), std::stof(parts[4]));
			Util::Matrix4x4 rot = MathUtil::CreateRotationMatrixFromMMDQuaternion(
				std::stof(parts[5]), std::stof(parts[6]), std::stof(parts[7]), std::stof(parts[8]));
			localMatrix = rot * Util::Matrix4x4::Mtrans(pos);
			return true;
		}
		catch (...) {
			return false;
		}
	}
	bool IsDefault(float /*epsilon*/) const override {
		return localMatrix.isIdentity();
	}
	const auto& GetLocalMatrix() const noexcept { return localMatrix; }

	// SimplifyByRDP法によるキーフレーム削減用の正規化誤差計算（位置誤差と回転角度差の最大比を返す）
	static float CalcNormalizedError(const MotionKey& p, const MotionKey& p1, const MotionKey& p2, float posEps, float rotEpsRad) {
		if (p1.GetFrameNo() == p2.GetFrameNo()) return 0.0f;
		float t = static_cast<float>(p.GetFrameNo() - p1.GetFrameNo()) / static_cast<float>(p2.GetFrameNo() - p1.GetFrameNo());

		auto pos = p.localMatrix.pos(), pos1 = p1.localMatrix.pos(), pos2 = p2.localMatrix.pos();
		float posErr = Util::VECTOR3D::Distance(pos, pos1 + (pos2 - pos1) * t);

		auto rot = MathUtil::CreateMMDQuaternionFromRotationMatrix(p.localMatrix.rotation().get());
		auto rot1 = MathUtil::CreateMMDQuaternionFromRotationMatrix(p1.localMatrix.rotation().get());
		auto rot2 = MathUtil::CreateMMDQuaternionFromRotationMatrix(p2.localMatrix.rotation().get());
		float rotErr = MathUtil::CalcAngleDiff(rot, MathUtil::Slerp(rot1, rot2, t));

		return std::max(posErr / posEps, rotErr / rotEpsRad);
	}
};

// モーフ（表情・カスタムウェイトトラック）用キーフレームデータ
class MorphKey : public KeyframeBase<MorphKey, VmdMorphRecord> {
	friend class KeyframeBase<MorphKey, VmdMorphRecord>;
public:
	float weight{0.f};
protected:
	void LerpSub(const MorphKey* pStart, const MorphKey* pEnd, float ratio) override {
		weight = Util::Lerp(pStart->weight, pEnd->weight, ratio);
	}
	void GetSub(const VmdMorphRecord& data) override { weight = data.weight; }
public:
	std::string SerializePayload() const override { return std::format("{:.2f}", weight); }
	bool DeserializePayload(const std::vector<std::string>& parts) override {
		if (parts.size() < 3) return false;
		try {
			weight = std::stof(parts[2]);
			return true;
		}
		catch (...) {
			return false;
		}
	}
	bool IsDefault(float epsilon) const override { return std::abs(weight) <= epsilon; }
	const auto& GetWeight() const noexcept { return weight; }

	// SimplifyByRDP法によるキーフレーム削減用の正規化誤差計算
	static float CalcNormalizedError(const MorphKey& p, const MorphKey& p1, const MorphKey& p2, float epsilon, float /*unused*/) {
		if (p1.GetFrameNo() == p2.GetFrameNo()) return std::abs(p.weight - p1.weight) / epsilon;
		float t = static_cast<float>(p.GetFrameNo() - p1.GetFrameNo()) / static_cast<float>(p2.GetFrameNo() - p1.GetFrameNo());
		float interp = p1.weight + (p2.weight - p1.weight) * t;
		return std::abs(p.weight - interp) / epsilon;
	}
};

// ==========================================
// トラック・リスト管理
// ==========================================
// 1つのボーンまたはモーフに対応するキーフレーム列（トラック）
template<class T>
class AnimTrack {
public:
	std::string name;
	int targetId = -1; // モデル側のフレームIDまたはアニメーションインデックス
	std::vector<T> keys;
private:
	// Ramer-Douglas-Peucker法による再帰的なキーフレーム間引き処理
	static void SimplifyRDP(const std::vector<T>& points, size_t startIdx, size_t endIdx, float eps1, float eps2, std::vector<bool>& keep) {
		if (endIdx <= startIdx + 1) return;
		float maxNormErr = 0.0f;
		size_t maxIdx = startIdx;

		for (size_t loop = startIdx + 1; loop < endIdx; ++loop) {
			float normErr = T::CalcNormalizedError(points[loop], points[startIdx], points[endIdx], eps1, eps2);
			if (normErr > maxNormErr) {
				maxNormErr = normErr;
				maxIdx = loop;
			}
		}
		// 許容誤差(1.0)を超えるキーのみ残し、区間を分割して再帰
		if (maxNormErr > 1.0f) {
			keep[maxIdx] = true;
			SimplifyRDP(points, startIdx, maxIdx, eps1, eps2, keep);
			SimplifyRDP(points, maxIdx, endIdx, eps1, eps2, keep);
		}
	}
public:
	void Sort() noexcept {
		std::sort(keys.begin(), keys.end(), [](const T& a, const T& b) { return a.GetFrameNo() < b.GetFrameNo(); });
	}
	bool IsDefault(float eps1) const noexcept {
		return std::all_of(keys.begin(), keys.end(), [eps1](const T& item) { return item.IsDefault(eps1); });
	}
	// 不要な中間キーフレームを削減してデータ量を圧縮
	void SimplifyByRDP(float eps1, float eps2) {
		if (keys.size() <= 2) return;
		std::vector<bool> keep(keys.size(), false);
		keep.front() = keep.back() = true;
		SimplifyRDP(keys, 0, keys.size() - 1, eps1, eps2, keep);

		std::vector<T> buffer;
		buffer.reserve(keys.size());
		for (size_t loop = 0; loop < keys.size(); ++loop) {
			if (keep[loop]) buffer.push_back(std::move(keys[loop]));
		}
		keys = std::move(buffer);
	}
	uint32_t GetTotalTime() const noexcept {
		uint32_t frameMax = 0;
		for (const auto& key : keys) frameMax = std::max(frameMax, key.GetFrameNo());
		return frameMax;
	}
	int GetTargetId() const noexcept { return targetId; }

	// 指定時間(AnimTime)における補間済みのキーフレーム値を取得
	T Evaluate(float frameTime) const {
		if (keys.empty()) return T{};
		uint32_t nowFrame = static_cast<uint32_t>(frameTime);
		if (keys.front().GetFrameNo() > nowFrame) return keys.front();
		if (nowFrame >= keys.back().GetFrameNo()) return keys.back();

		auto it = std::upper_bound(keys.begin(), keys.end(), nowFrame, [](uint32_t val, const T& item) {
			return item.GetFrameNo() > val;
		});
		return T::Interpolate(&(*(it - 1)), &(*it), nowFrame);
	}
};

// 複数トラックの保持・最適化・テキスト形式(.dat)での永続化を担う基底リスト
template<class T, class BaseT>
class TrackListBase {
public:
	std::vector<AnimTrack<T>> m_tracks{};
	virtual ~TrackListBase() = default;
protected:
	static std::vector<std::string> SplitString(const std::string& str, char delim) {
		std::vector<std::string> elems;
		std::stringstream ss(str);
		std::string item;
		while (std::getline(ss, item, delim)) elems.push_back(item);
		return elems;
	}
	// 初期値のみのトラック削除とSimplifyByRDPによるキーフレーム間引き
	void Optimize(float eps1, float eps2 = 0.0f) {
		std::erase_if(m_tracks, [eps1](const AnimTrack<T>& track) { return track.IsDefault(eps1); });
		for (auto& track : m_tracks) track.SimplifyByRDP(eps1, eps2);
	}
public:
	const auto& GetList() const noexcept { return m_tracks; }
	uint32_t GetTotalTime() const noexcept {
		uint32_t frameMax = 0;
		for (const auto& track : m_tracks) frameMax = std::max(frameMax, track.GetTotalTime());
		return frameMax;
	}
	// 名前でトラックを検索
	const AnimTrack<T>* Get(const std::string& name) const {
		for (auto& track : m_tracks) {
			if (track.name == name) return &track;
		}
		return nullptr;
	}
	// 名前でトラックを検索（存在しない場合は新規作成して返す）
	AnimTrack<T>* GetOrCreate(const std::string& name) {
		for (auto& track : m_tracks) {
			if (track.name == name) return &track;
		}
		m_tracks.emplace_back();
		m_tracks.back().name = name;
		return &m_tracks.back();
	}
	// VMDバイナリ配列からのパース
	void Parse(const std::vector<BaseT>& base) {
		if (base.empty()) return;
		m_tracks.clear();
		for (const auto& m : base) {
			std::string name(m.name, strnlen(m.name, sizeof(m.name)));
			auto* targetTrack = GetOrCreate(name);
			targetTrack->keys.emplace_back();
			targetTrack->keys.back().FromVmd(m);
		}
	}
	// 独自のテキスト形式(.dat)でファイル保存
	void Save(const char* filePath) const {
		// 親ディレクトリが指定されていて、存在しない場合は作成
		std::filesystem::path path = filePath;
		if (path.has_parent_path()) {
			std::filesystem::create_directories(path.parent_path());
		}
		std::ofstream out(filePath);
		if (!out.is_open()) return;
		for (const auto& track : m_tracks) {
			std::string shortName = track.name.substr(0, 14);
			for (const auto& key : track.keys) {
				out << shortName << ":" << key.GetFrameNo() << ":" << key.SerializePayload() << "\n";
			}
			out << "\n";
		}
	}
	// 独自のテキスト形式(.dat)からファイル読み込み
	void Load(const char* filePath) {
		std::ifstream in(filePath);
		if (!in.is_open()) return;

		m_tracks.clear();
		std::string line;
		AnimTrack<T>* targetTrack = nullptr;

		while (std::getline(in, line)) {
			if (!line.empty() && line.back() == '\r') line.pop_back();
			if (line.empty()) {
				targetTrack = nullptr;
				continue;
			}
			auto parts = SplitString(line, ':');
			if (parts.size() >= 3) {
				if (!targetTrack || targetTrack->name != parts[0]) {
					targetTrack = GetOrCreate(parts[0]);
				}
				if (targetTrack) {
					try {
						T item{};
						item.frameNo = static_cast<uint32_t>(std::stoul(parts[1]));
						if (item.DeserializePayload(parts)) {
							targetTrack->keys.emplace_back(std::move(item));
						}
					}
					catch (...) {}
				}
			}
		}
		OnAfterSetup();
	}
	virtual void OnAfterSetup() = 0;
public:
	// 指定区間 [startFrame, endFrame] を切り出し、0フレーム始まりにシフトしたトラックリストを生成
	static void ExtractRange(const TrackListBase& base, TrackListBase* target, uint32_t startFrame, uint32_t endFrame) {
		if (startFrame > endFrame) return;
		const uint32_t duration = endFrame - startFrame;

		for (const auto& track : base.m_tracks) {
			if (track.keys.empty()) continue;

			AnimTrack<T> newTrack;
			newTrack.name = track.name;
			newTrack.targetId = track.targetId;

			// 1. 開始境界 (0F) のキーを補間値で打点（区間全体の初期姿勢を確定）
			T startItem = track.Evaluate(static_cast<float>(startFrame));
			startItem.frameNo = 0;
			newTrack.keys.push_back(std::move(startItem));

			// 2. 区間内部 (startFrame < f < endFrame) の既存キーをシフトしてコピー
			for (const auto& key : track.keys) {
				const uint32_t f = key.GetFrameNo();
				if (f > startFrame && f < endFrame) {
					T midItem = key;
					midItem.frameNo = f - startFrame;
					newTrack.keys.push_back(std::move(midItem));
				}
			}

			// 3. 終了境界 (endFrame - startFrame) のキーを補間値で打点
			if (duration > 0) {
				T endItem = track.Evaluate(static_cast<float>(endFrame));
				endItem.frameNo = duration;
				newTrack.keys.push_back(std::move(endItem));
			}

			target->m_tracks.push_back(std::move(newTrack));
		}

		target->OnAfterSetup();
	}
public:
	const auto GetNow(const std::string& Name, float frame) const noexcept {
		auto* pTrack = Get(Name);
		if (pTrack) {
			return pTrack->Evaluate(frame);
		}
		else {
			return T();
		}
	}
};

// ボーンアニメーションリスト
class MotionList : public TrackListBase<MotionKey, VmdMotionRecord> {
public:
	void OnAfterSetup() override {
		for (auto& track : m_tracks) track.Sort();
		// 位置誤差0.01、回転誤差0.5度以内のキーを最適化で間引く
		Optimize(0.01f, Util::deg2rad(0.5f));
	}
	// VMDファイルからボーンモーションデータのみを抽出してパース
	void LoadByVMD(const std::string& filePath) {
		std::ifstream file(filePath, std::ios::binary);
		if (!file) return;

		file.seekg(50, std::ios::beg);
		uint32_t motionCount{};
		file.read(reinterpret_cast<char*>(&motionCount), sizeof(motionCount));
		if (motionCount > 0) {
			std::vector<VmdMotionRecord> motion(motionCount);
			file.read(reinterpret_cast<char*>(motion.data()), static_cast<std::streamsize>(motion.size() * sizeof(VmdMotionRecord)));
			Parse(motion);
		}
	}
};

// モーフ・カスタムウェイトトラックリスト（スリング・手持ち・弾薬補間ウェイト等もここで管理）
class MorphList : public TrackListBase<MorphKey, VmdMorphRecord> {
public:
	void OnAfterSetup() override {
		for (auto& track : m_tracks) track.Sort();
		Optimize(0.005f);
		// トラック名が数値（"14"～"23"の指アニメーション番号など）ならtargetIdにバインド
		for (auto& track : m_tracks) {
			try {
				std::size_t pos = 0;
				int value = std::stoi(track.name, &pos);
				if (pos == track.name.length()) track.targetId = value;
			}
			catch (...) {}
		}
	}
	// VMDファイルからモーフ（表情）データのみを抽出してパース
	void LoadByVMD(const std::string& filePath) {
		std::ifstream file(filePath, std::ios::binary);
		if (!file) return;

		file.seekg(50, std::ios::beg); // signature(30) + modelname(20)
		uint32_t motionCount{};
		file.read(reinterpret_cast<char*>(&motionCount), sizeof(motionCount));
		if (motionCount > 0) {
			file.seekg(static_cast<std::streamoff>(motionCount * sizeof(VmdMotionRecord)), std::ios::cur);//モーション部分をスキップ
		}
		uint32_t morphCount{};
		file.read(reinterpret_cast<char*>(&morphCount), sizeof(morphCount));
		if (morphCount > 0) {
			std::vector<VmdMorphRecord> morph(morphCount);
			file.read(reinterpret_cast<char*>(morph.data()), static_cast<std::streamsize>(morph.size() * sizeof(VmdMorphRecord)));
			Parse(morph);
		}
	}
};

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

class CharaMotion {
public:
	MorphList m_animList;   // 指アニメや各種ブレンドウェイト（Sling, RightGun, LeftGun, Ammo等）
	MotionList m_motionList; // 上半身ボーンや手首IKターゲット軌道のキーフレームリスト
	MotionList m_gunMotionList; // 上半身ボーンや手首IKターゲット軌道のキーフレームリスト
public:
	void LoadDat(const std::string& Path) {
		m_animList.Load((Path + "/anim.dat").c_str());
		m_gunMotionList.Load((Path + "/gunmotion.dat").c_str());
		m_motionList.Load((Path + "/motion.dat").c_str());
	}
	void Save(const std::string& Path) {
		m_animList.Save((Path + "/anim.dat").c_str());
		m_gunMotionList.Save((Path + "/gunmotion.dat").c_str());
		m_motionList.Save((Path + "/motion.dat").c_str());
	}
	void SaveRange(const std::string& Path, uint32_t startFrame, uint32_t endFrame) {
		{
			MorphList tmp;
			MorphList::ExtractRange(m_animList, &tmp, startFrame, endFrame);
			tmp.Save((Path + "/anim.dat").c_str());
		}
		{
			MotionList tmp;
			MotionList::ExtractRange(m_gunMotionList, &tmp, startFrame, endFrame);
			tmp.Save((Path + "/gunmotion.dat").c_str());
		}
		{
			MotionList tmp;
			MotionList::ExtractRange(m_motionList, &tmp, startFrame, endFrame);
			tmp.Save((Path + "/motion.dat").c_str());
		}
	}
public:
	const auto GetAnimTotalTime() const noexcept { return std::max(m_motionList.GetTotalTime(), m_animList.GetTotalTime()); }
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
