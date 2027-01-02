#pragma once
#include "../../Util/EffekseerEffectHandle.hpp"
#include "../../Util/MV1.hpp"
#include "../../Util/Key.hpp"
#include "../../Game/GameBackGround.hpp"

#include "../ObjBase.h"
#include "../ObjectPool.hpp"

#include "../Gun.h"

#include "CharaMotion.h"
#include "CharaEnum.h"
#include "Event.hpp"

class EventManager;
// 描画対象メインキャラクター（プロシージャルIK・カスタムモーション再生・リグからのモーションベイクを担当）
class Chara : public ModelBase <CharaBone> {
	static constexpr float kScopeMinZoom = 1.0f;
	static constexpr float kScopeMaxZoom = 4.0f;
private:
	struct ScopeVignetteOffset {
		float offsetX = 0.0f;      // ケラレ円の中心Xズレ（px）
		float offsetY = 0.0f;      // ケラレ円の中心Yズレ（px）
		float radiusScale = 1.0f;  // アイボックスの有効半径スケール
		float sharpness = 0.5f;    // 倍率に応じたアンシャープマスク強度
	};
private:
	int m_AmmoCount{ 6 };
	float m_AddRecoilPowerBuffer{ 0.f };

	float m_RotatePer{ 0.f };

	float m_GunStackPer{ 0.f };
	float m_GunStackTimer{ 0.f };
	bool m_CanShot{ false };
	bool m_IsADS{ false };
	MotionList m_AnyMotion;
	BooleanList m_AnyBoolean;

	bool m_IsSquat{ false };
	float m_SquatPer{ 0.f };

	bool m_LFootOnGroundSwitchOn{};
	bool m_LFootOnGround{};

	bool m_RFootOnGroundSwitchOn{};
	bool m_RFootOnGround{};

	bool m_CartEjectSwitchOn{};
	bool m_CartEject{};

	bool m_PunchRightSwitchOn{};
	bool m_PunchRight{};

	bool m_PunchLeftSwitchOn{};
	bool m_PunchLeft{};

	Util::Matrix4x4 LFootOfs{};
	Util::Matrix4x4 RFootOfs{};

	Util::Matrix4x4 LFootPoint{};
	Util::Matrix4x4 RFootPoint{};
	bool m_LFootMovingSwitch{ false };
	bool m_RFootMovingSwitch{ false };
	Util::Matrix4x4 LFootPointReal{};
	Util::Matrix4x4 RFootPointReal{};

	float m_walkAnimFrame{};
	float m_runAnimFrame{};

	float m_XRad = 0.f, m_YRad = 0.f;

	float m_XRadReal = 0.f, m_YRadReal = 0.f;

	float m_XRadGun = 0.f, m_YRadGun = 0.f;

	float m_FrontInput = 0.f, m_SideInput = 0.f;
	Util::VECTOR3D m_LocalVec{};
	Util::VECTOR3D m_BottomVecStamp{};
	Util::VECTOR3D m_BottomVec{};
	Util::VECTOR3D m_BottomVecReal{};
	Util::VECTOR3D m_MoveVector{};
	Util::VECTOR3D m_MoveVectorReal{};

	float m_WalkPer{};

	float m_StackPer{};

	float m_RunPer{};

	const float m_BaseSpeed = 0.35f;
	const float m_RunSpeed = 0.9f;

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
	Util::Matrix4x4 m_CamMatLocalReal;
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

	Util::MV1	shadow;

	float m_ScopeTargetZoom{ 2.0f };  // 目標倍率 (1.0f ~ 4.0f)
	float m_ScopeCurrentZoom{ 2.0f }; // 現在の補間済み倍率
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
	void SendGunReverseFov() {
		this->m_SendGunReverseFov = 1.f;
	}
public:
	const auto GetGunReverseFov() const noexcept { return m_SendGunReverseFovReal * 15.f; }
	const auto* GetGun() const noexcept { return m_pGun; }
	const auto GetCamMat() const noexcept { return m_CamMat; }
	void ChangeCharaMotion(CharaAnim);
	void Calc(const CharaMotion& charaMotion, float frame, bool IsControl) noexcept;
	void SetBackGround(BackGround* ptr) { m_backGround = ptr; }
	void SetEffectControl(Util::EffectControl* ptr) { m_EffectControl = ptr; }

	const auto& GetEventManager() const noexcept { return eventManager; }
	const auto& GetAmmoCount() const noexcept { return m_AmmoCount; }
	const auto GetAmmoLimit() const noexcept { return 5 + 1; }

	const auto GetIsGunStack() const noexcept { return m_GunStackTimer > 0.f; }
	const auto GetIsRun() const noexcept { return m_WalkPer > 0.5f && m_RunPer > 0.1f; }

	const auto& GetCanShot() const noexcept { return m_CanShot; }
	const auto& GetIsADS() const noexcept { return m_IsADS; }
	const auto& GetADSPer() const noexcept { return m_ADSPer; }
	const auto& GetLFootOnGroundSwitchOn() const noexcept { return m_LFootOnGroundSwitchOn; }
	const auto& GetRFootOnGroundSwitchOn() const noexcept { return m_RFootOnGroundSwitchOn; }

	float GetScopeZoom() const noexcept { return m_ScopeCurrentZoom; }
	// 倍率変更（ホイール入力や切替ボタンから呼び出す）
	void StepScopeZoom(float delta) noexcept { m_ScopeTargetZoom = std::clamp(m_ScopeTargetZoom + delta, kScopeMinZoom, kScopeMaxZoom); }
	void SetScopeTargetZoom(float zoom) noexcept { m_ScopeTargetZoom = std::clamp(zoom, kScopeMinZoom, kScopeMaxZoom); }
public:
	ScopeVignetteOffset CalcScopeShadowOffset(float scopeRadiusPx) const noexcept {
		ScopeVignetteOffset out{};

		// 倍率正規化係数 (1.0倍 -> 0.0f, 4.0倍 -> 1.0f)
		const float zoomT = std::clamp(
			(m_ScopeCurrentZoom - kScopeMinZoom) / (kScopeMaxZoom - kScopeMinZoom),
			0.0f, 1.0f
		);

		// 1. 倍率が高いほどアイボックスがシビアになる（1倍時は1.0倍感度、4倍時は2.2倍感度）
		const float zoomSensitivityScale = Util::Lerp(1.0f, 2.2f, zoomT);

		const float yawLag = (m_YRadGun - m_YRadReal);
		const float pitchLag = (m_XRadGun - m_XRadReal);
		const float recoilPitch = Util::deg2rad(m_VisualRecoil * m_AddRecoilPowerReal);
		const float recoilYaw = Util::deg2rad(m_HorizontalRecoil * m_AddHorizontalRecoilReal * 0.15f);
		const float strafeShift = -m_LocalVec.x * 0.12f;

		constexpr float kBaseSens = 2.4f;
		float normShiftX = ((yawLag + recoilYaw) * kBaseSens + strafeShift) * zoomSensitivityScale;
		float normShiftY = ((pitchLag + recoilPitch) * kBaseSens) * zoomSensitivityScale;

		const float maxShift = scopeRadiusPx * 0.85f;
		out.offsetX = std::clamp(normShiftX * scopeRadiusPx, -maxShift, maxShift);
		out.offsetY = std::clamp(normShiftY * scopeRadiusPx, -maxShift, maxShift);

		// 2. 有効視野半径：高倍率ほど周囲の影が少し厚くなり、リコイル時の縮小も大きくなる
		const float baseRadiusScale = Util::Lerp(1.05f, 0.94f, zoomT);
		const float recoilBack = std::clamp(m_AddRecoilPowerReal * Util::Lerp(0.08f, 0.22f, zoomT), 0.0f, 0.30f);
		out.radiusScale = std::clamp(baseRadiusScale - recoilBack, 0.5f, 1.1f);

		// 3. シャープネス強度：1倍時は控えめ(0.25)、4倍時は強く(1.10)して拡大ボケを相殺
		out.sharpness = Util::Lerp(0.25f, 1.10f, zoomT);

		return out;
	}
	void AddAmmoCount(int value) {
		m_AmmoCount += value;
		m_AmmoCount = std::clamp(m_AmmoCount, 0, GetAmmoLimit());
	}
	void SetCanShot(bool value) { m_CanShot = value; }
	void SetIsADS(bool value) { m_IsADS = value; }
	void Shot() {
		AddAmmoCount(-1);
		auto Mat = GetGun()->GetBoneWorldMat(GunBone::Muzzle);
		m_EffectControl->SetOnce_Any((Util::EffectControl::EffectID)Effect::ef_fire2, Mat.pos(), Mat.zvec2(), 0.1f * Scale3DRate);
		this->m_pGun->AddBullet();
		SendGunReverseFov();
		this->m_AddRecoilPowerBuffer = 1.f;
		SetCamShake(0.25f, 0.25f * Scale3DRate);
		if (m_backGround) {
			m_backGround->AddGrassBlastBend(
				Mat.pos(),
				Mat.zvec2(),
				3.5f * Scale3DRate, // 前方への到達距離（約3.5m）
				5.f,               // 5.0秒間倒れる
				55.0f,              // 左右55度（計110度）の扇状範囲
				1.0f
			);
		}

	}
	bool StartReload() {
		if (GetAmmoCount() < GetAmmoLimit()) {
			SetCanShot(false);
			bool select = (GetAmmoLimit() - GetAmmoCount()) % 2 == 0;

			if (GetAmmoCount() > 0) {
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
	//todo
	/*
	void SetMatrix(const Util::Matrix4x4& CartMat) {
		FlipEyeMatrix();
	}
	//*/
	void FlipEyeMatrix() {
		auto BaseMat = GetBoneWorldMat(CharaBone::UpperBody);
		BaseMat = Util::Lerp(BaseMat, m_UpperLocalRot.rotation() * model.GetMatrix().rotation() * BaseMat.translate(), std::clamp(m_RunPer * 20.f, 0.f, 1.f));
		auto AimLocal = m_UpperLocalRot * GetBoneLocalMat(CharaBone::UpperBody).rotation().inverse();

		auto GunLocalMat = m_pGun->GetBoneInfo(GunBone::EyePos).worldMat * m_GunEasingMat;
		auto EyeLocalMat = GetBoneWorldMat(CharaBone::RightEye) * BaseMat.inverse();
		auto CamMatLocal = Util::Lerp(EyeLocalMat, GunLocalMat, GetADSPer());
		if (GetCanShot()) {
			//銃の方を向く
			CamMatLocal = GunLocalMat.rotation() * CamMatLocal.translate();
		}

		CamMatLocal = Util::Matrix4x4::Axis1(AimLocal.yvec(), CamMatLocal.zvec(), CamMatLocal.pos());//真上固定

		m_CamMatLocal = CamMatLocal.rotation() *
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad(m_VisualRecoil * m_AddRecoilPowerReal)) *
			CamMatLocal.translate();
	}public:
	void OnSpawn() noexcept override {}
	void OnRelease() noexcept override {
		ObjectPool::Instance()->Sub(m_pGun);
		m_pGun = nullptr;
	}
public:
	void InitEditor() noexcept;
	void Init() noexcept;
	void LoadSub() noexcept override {
		std::filesystem::path path = m_FilePath;
		path.replace_filename("shadow.mv1");
		Util::MV1::Load(path.string(), &shadow);
	}
	void Update() noexcept override;

	void Draw() const noexcept override {
		//SetUseHalfLambertLighting(TRUE);
		ModelBase::Draw();
		//SetUseHalfLambertLighting(FALSE);
	}

	void DrawShadow() const noexcept override {
		if (m_IsActive) {
			shadow.DrawModel();
		}
	}
};
