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

#include "CharaEnum.h"
#include "Event.hpp"

class EventManager;
// 描画対象メインキャラクター（プロシージャルIK・カスタムモーション再生・リグからのモーションベイクを担当）
class Chara : public ModelBase<CharaBone> {
public:
	bool m_IsADS{ false };
	int m_AmmoCount{ 6 };
	const auto GetAmmoLimit() const noexcept { return 5 + 1; }
private:
	static constexpr size_t kBaseAnimIndex = 13; // ベースポーズ用アニメーションインデックス

	Gun gun;

	std::array<Ammo, 4> ammo;
	std::array<Util::Matrix4x4, 4> m_ammoEasingMat;

	float m_ADSPer{ 0.f };

	Util::Matrix4x4 m_CamMat;

	std::vector<Util::Matrix4x4> m_CharaBoneEasingMat;
	std::vector<Util::Matrix4x4> m_GunBoneEasingMat;
	Util::Matrix4x4 m_GunEasingMat;

	Util::Matrix4x4 m_CharaRightHandEasingMat;
	Util::Matrix4x4 m_CharaLeftHandEasingMat;
	std::unique_ptr<EventManager> eventManager;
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
	const auto& GetGun() const noexcept { return gun; }
	const auto GetCamMat() const noexcept { return m_CamMat; }
	void ChangeCharaMotion(CharaAnim);
	void Calc(const CharaMotion& charaMotion, float frame) noexcept;
public:
	void LoadChara() noexcept {
		Load("data/Model/Main/model.pmx");
		gun.Load("data/Model/Mod870/model.pmx");
		for (auto& a : ammo) {
			a.Load("data/Model/Ammo/model.pmx");
		}
	}
	void Init() noexcept;
	void Update() noexcept;

	void Draw() noexcept {
		for (const auto& a : ammo) { a.model.DrawModel(); }
		GetGun().model.DrawModel();
		model.DrawModel();
	}
};
