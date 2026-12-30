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
#include "Gun.h"
#include "CharaMotion.h"

#include "CharaEnum.h"
#include "Event.hpp"
#include "ObjectPool.hpp"
#include "../Game/GameBackGround.hpp"
#include "../Util/EffekseerEffectHandle.hpp"

class EventManager;
// 描画対象メインキャラクター（プロシージャルIK・カスタムモーション再生・リグからのモーションベイクを担当）
class Chara : public ModelBase <CharaBone> {
public:
	bool m_CanShot{ false };
	bool m_IsADS{ false };
	bool m_Run{ false };
	int m_AmmoCount{ 6 };
	const auto GetAmmoLimit() const noexcept { return 5 + 1; }

	float m_AddRecoilPowerBuffer{ 0.f };
private:
	MotionList m_walkOfs;
	BooleanList m_walkBoolean;

	bool m_LFootOnGroundSwitchOn{};
	bool m_RFootOnGroundSwitchOn{};

	bool m_LFootOnGround{};
	bool m_RFootOnGround{};

	bool m_CartEjectSwitchOn{};
	bool m_CartEject{};

	Util::Matrix4x4 LFootOfs{};
	Util::Matrix4x4 RFootOfs{};

	float m_walkAnimFrame{};
	float m_runAnimFrame{};

	float m_XRad = 0.f, m_YRad = 0.f;

	float m_XRadReal = 0.f, m_YRadReal = 0.f;

	float m_XRadGun = 0.f, m_YRadGun = 0.f;

	float m_FrontInput = 0.f, m_SideInput = 0.f;
	Util::VECTOR3D m_LocalVec{};
	Util::VECTOR3D m_BottomVec{};
	Util::VECTOR3D m_Pos{};
	Util::VECTOR3D m_MoveVector{};
	Util::VECTOR3D m_MoveVectorReal{};

	float m_WalkPer{};

	float m_StackPer{};

	float m_RunPer{};

	const float m_BaseSpeed = 0.35f;
	const float m_RunSpeed = 0.8f;

	const float m_VisualRecoil{ 10.f };
	const float m_VerticalRecoil{ 90.f };
	const float m_HorizontalRecoil{ 90.f };

	float m_AddHorizontalRecoil{ 0.f };
	float m_AddHorizontalRecoilReal{ 0.f };

	float m_AddRecoilPower{ 0.f };
	float m_AddRecoilPowerReal{ 0.f };

	static constexpr size_t kBaseAnimIndex = 13; // ベースポーズ用アニメーションインデックス

	Gun* m_pGun{};

	std::array<AnimAmmo*, 4>			m_pAmmo{};
	std::array<Util::Matrix4x4, 4>	m_ammoEasingMat;

	float m_ADSPer{ 0.f };

	Util::Matrix4x4 m_CamMatLocal;
	Util::Matrix4x4 m_CamMat;

	std::vector<Util::Matrix4x4> m_CharaBoneEasingMat;
	std::vector<Util::Matrix4x4> m_GunBoneEasingMat;
	Util::Matrix4x4 m_GunEasingMat;

	Util::Matrix4x4 m_CharaRightHandEasingMat;
	Util::Matrix4x4 m_CharaLeftHandEasingMat;
	std::unique_ptr<EventManager> eventManager;

	Util::Matrix4x4 m_UpperLocalRot;

	bool						m_SwitchShake{ false };
	float						m_SendShakeTime{ 1.f };
	float						m_SendShakePower{ 1.f };

	float						m_SendGunReverseFov{ 0.f };
	float						m_SendGunReverseFovReal{ 0.f };

	BackGround* m_backGround{};
	int WaterCounter{};
	Util::EffectControl* m_EffectControl{};
private:
	size_t GetBoneNum() const noexcept override { return static_cast<size_t>(CharaBone::Max); }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return CharaBoneName[targetId]; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::Chara; }
private:
	// キャラの胸元スリング位置・向きから銃を吊るす際のワールド行列を算出
	const auto GetSlingMat() const noexcept {
		Util::VECTOR3D pos = GetBoneWorldMat(CharaBone::SlingPos).pos();
		Util::VECTOR3D yVec = GetBoneWorldMat(CharaBone::SlingYVec).pos() - pos;
		Util::VECTOR3D zVec = GetBoneWorldMat(CharaBone::SlingZVec).pos() - pos;
		return Util::Matrix4x4::Axis1(yVec.normalized(), zVec.normalized() * -1.f, pos);
	}
public:
	const auto GetGunReverseFov() const noexcept { return m_SendGunReverseFovReal * 15.f; }
	const auto* GetGun() const noexcept { return m_pGun; }
	const auto GetCamMat() const noexcept { return m_CamMat; }
	void ChangeCharaMotion(CharaAnim);
	void Calc(const CharaMotion& charaMotion, float frame, bool IsControl) noexcept;
	void SetBackGround(BackGround* ptr) { m_backGround = ptr; }
	void SetEffectControl(Util::EffectControl* ptr) { m_EffectControl = ptr; }

	const auto& GetLFootOnGroundSwitchOn() const noexcept { return m_LFootOnGroundSwitchOn; }
	const auto& GetRFootOnGroundSwitchOn() const noexcept { return m_RFootOnGroundSwitchOn; }
public:
	void Shot() {
		auto Mat = GetGun()->GetBoneWorldMat(GunBone::Muzzle);
		m_EffectControl->SetOnce_Any((Util::EffectControl::EffectID)Effect::ef_fire2, Mat.pos(), Mat.zvec2(), 0.1f * Scale3DRate);
		this->m_pGun->AddBullet();
		this->m_SendGunReverseFov = 1.f;
		this->m_AddRecoilPowerBuffer = 1.f;
		SetCamShake(0.25f, 0.25f * Scale3DRate);
	}
	bool StartReload() {
		if (m_AmmoCount < GetAmmoLimit()) {
			m_CanShot = false;
			bool select = (GetAmmoLimit() - m_AmmoCount) % 2 == 0;

			if (m_AmmoCount > 0) {
				ChangeCharaMotion(select ? CharaAnim::Load2Start : CharaAnim::Load1Start);
			}
			else {
				ChangeCharaMotion((select && GetRand(100) < 50) ? CharaAnim::Load2Empty : CharaAnim::Load1Empty);
			}
			return true;
		}
		return false;
	}
	std::pair<float, float> PopCamShake() noexcept {
		std::pair<float, float> Result;
		Result.first = 0.f;
		if (this->m_SwitchShake) {
			this->m_SwitchShake = false;
			Result.first = this->m_SendShakeTime;
			Result.second = this->m_SendShakePower;
		}
		return Result;
	}
	void			SetCamShake(float time, float power) noexcept {
		this->m_SwitchShake = true;
		this->m_SendShakeTime = time;
		this->m_SendShakePower = power;
	}
public:
	void OnSpawn() noexcept override {
	}
	void OnRelease() noexcept override {
		ObjectPool::Instance()->Sub(m_pGun);
		m_pGun = nullptr;
	}
public:
	void InitEditor() noexcept;
	void Init() noexcept;
	void Update() noexcept override;

	void Draw() const noexcept override {
		//SetUseHalfLambertLighting(TRUE);
		ModelBase::Draw();
		//SetUseHalfLambertLighting(FALSE);
	}
};
