#pragma once

#include "ObjBase.h"
#include "ObjectPool.hpp"
#include "../Game/GameBackGround.hpp"
#include "../Util/EffekseerEffectHandle.hpp"

// 弾薬・空薬莢モデルクラス
class BreakableObject : public ModelBase <size_t> {
	bool m_IsBreak = false;
	float	m_Timer{};
	Util::VECTOR3D	m_RotAxis;
	Util::VECTOR3D	m_Vec;
	Util::VECTOR3D	m_Vel{};          // 押し出しによる並進速度（ワールドXZ + 落下Y）
	float			m_AngVelY{};      // 押し出しによるY軸角速度（ラジアン/フレーム）
	Util::VECTOR3D	m_GroundNormal{ Util::VECTOR3D::up() }; // 現在の接地法線（傾斜補間用）
	bool			m_IsGrounded{ true };
	BackGround* m_backGround{};
	Util::EffectControl* m_EffectControl{};
	int m_AnimSelect{};
public:
	Util::MV1	col;
private:
	size_t GetBoneNum() const noexcept override { return 0; }
	const char* GetBoneNameStr(size_t targetId) const noexcept override { return nullptr; }
public:
	ObjectType GetObjectType() const noexcept override { return ObjectType::BreakableObject; }

	const auto GetIsBreaking() const noexcept { return m_IsBreak; }
public:
	void SetMatrix(const Util::Matrix4x4& CartMat, bool snapInstant = false) {
		// 地面判定
		auto NowPos = CartMat.pos();
		Util::VECTOR3D targetNormal = Util::VECTOR3D::up();
		bool IsHitGround = false;

		// 段差を飛び出した直後など、極端に高い位置へワープしないようレイ開始点を現在位置+0.5mに設定
		const float rayUp = 0.5f * Scale3DRate;
		const float rayDown = (m_IsGrounded ? 0.4f : 0.05f) * Scale3DRate;

		for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
			if (cols.second != 0) { continue; }
			auto Ret = cols.first->CollCheck_Line(NowPos + Util::VECTOR3D::up() * rayUp, NowPos - Util::VECTOR3D::up() * rayDown);
			if (Ret.HitFlag == TRUE) {
				// 落下中は地面の高さ以下に達したときだけ着地とみなす
				if (m_IsGrounded || NowPos.y <= Ret.HitPosition.y + 0.05f) {
					IsHitGround = true;
					NowPos.y = Ret.HitPosition.y;
					targetNormal = Util::VECTOR3D(Ret.Normal).normalized();
					// 壁に近い急斜面（60度超）は傾斜追従の対象外にする
					if (targetNormal.y < std::cos(Util::deg2rad(60.0f))) {
						targetNormal = Util::VECTOR3D::up();
					}
				}
			}
		}

		m_IsGrounded = IsHitGround;
		if (IsHitGround) {
			m_Vel.y = 0.0f;
		}
		else {
			// 空中に飛び出した場合は水平に戻しつつ重力を適用
			targetNormal = Util::VECTOR3D::up();
		}

		// 地面の法線（傾斜）へ姿勢を滑らかに追従させる
		if (snapInstant) {
			m_GroundNormal = targetNormal;
		}
		else {
			Util::Easing(&m_GroundNormal, targetNormal, 0.75f);
			m_GroundNormal = m_GroundNormal.normalized();
		}

		// 現在のY軸回転（水平向き）を保ったまま、上方向ベクトルを m_GroundNormal に合わせる
		Util::VECTOR3D zDir = CartMat.zvec();
		zDir = (zDir - m_GroundNormal * Util::VECTOR3D::Dot(zDir, m_GroundNormal));
		if (zDir.sqrMagnitude() < 1e-6f) {
			zDir = Util::VECTOR3D::forward();
		}
		Util::Matrix4x4 alignedRot = Util::Matrix4x4::Axis1(m_GroundNormal, zDir.normalized());

		Util::Matrix4x4 Mat = alignedRot * Util::Matrix4x4::Mtrans(NowPos);
		model.SetMatrix(Mat);
		col.SetMatrix(Mat);
		col.RefreshCollInfo();
	}
	void Set(const Util::Matrix4x4& CartMat) {
		m_IsGrounded = true;
		m_GroundNormal = Util::VECTOR3D::up();
		SetMatrix(CartMat, true); // 初期配置時は即座に地面の傾斜へ合わせる
		m_Vel = Util::VECTOR3D::zero();
		m_AngVelY = 0.0f;
		m_Timer = 3.f;
		m_IsBreak = false;
	}
	// 押し出しによるインパルス（速度・角速度）を加算
	void AddPushImpulse(const Util::VECTOR3D& deltaPos, float deltaRotY) noexcept {
		m_Vel.x += deltaPos.x * 0.9f; // 押し出し量に応じた滑り初速係数（0.4〜0.8で調整）
		m_Vel.z += deltaPos.z * 0.9f;
		m_AngVelY = std::clamp(m_AngVelY + deltaRotY * 0.9f, -Util::deg2rad(12.0f), Util::deg2rad(12.0f));
	}
	void Hit(const Util::VECTOR3D& ShotVector) {
		if (m_IsBreak) { return; }
		auto Vec = model.GetMatrix().zvec(); Vec.y = 0.f; Vec = Vec.normalized();
		auto ShotVec = ShotVector; ShotVec.y = 0.f; ShotVec = ShotVec.normalized();
		auto rad = Util::rad2deg(Util::VECTOR3D::SignedAngle(Vec, ShotVec, Util::VECTOR3D::up()));
		if (-45.f < rad && rad <= 45.f) {
			model.SetMatrix(Util::Matrix4x4::RotVec2(Util::Matrix4x4::Vtrans(Vec, Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(0))), ShotVec) * model.GetMatrix());
			m_AnimSelect = 0;
		}
		if (45.f < rad && rad <= 135.f) {
			model.SetMatrix(Util::Matrix4x4::RotVec2(Util::Matrix4x4::Vtrans(Vec, Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-90))), ShotVec) * model.GetMatrix());
			m_AnimSelect = 2;
		}
		if (135.f < rad || rad <= -135.f) {
			model.SetMatrix(Util::Matrix4x4::RotVec2(Util::Matrix4x4::Vtrans(Vec, Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(180))), ShotVec) * model.GetMatrix());
			m_AnimSelect = 1;
		}
		if (-135.f < rad && rad <= -45.f) {
			model.SetMatrix(Util::Matrix4x4::RotVec2(Util::Matrix4x4::Vtrans(Vec, Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(90))), ShotVec) * model.GetMatrix());
			m_AnimSelect = 3;
		}

		m_IsBreak = true;
	}
	void SetBackGround(BackGround* ptr) { m_backGround = ptr; }
	void SetEffectControl(Util::EffectControl* ptr) { m_EffectControl = ptr; }
public:
	void OnSpawn() noexcept override {
		for (int loop = 0; loop < 4; ++loop) {
			model.SetAnim(loop).SetPer(0.f);
		}
		model.FlipAnimAll();
		model.SetOpacityRate(1.f);
		m_Vel = Util::VECTOR3D::zero();
		m_AngVelY = 0.0f;
		m_GroundNormal = Util::VECTOR3D::up();
		m_IsGrounded = true;
	}
	void LoadSub() noexcept override {
		std::filesystem::path path = m_FilePath;
		path.replace_filename("col.mv1");
		Util::MV1::Load(path.string(), &col);
		col.SetupCollInfo();
	}
	void Update() noexcept override {
		if (!m_IsBreak) {
			// 空中にある場合は重力加速度を適用
			if (!m_IsGrounded) {
				m_Vel.y -= GravAccel;
			}

			// 慣性による並進移動・Y軸回転と摩擦減衰（60FPS基準）
			if (m_Vel.sqrMagnitude() > 1e-6f || std::abs(m_AngVelY) > 1e-5f || !m_IsGrounded) {
				auto mat = model.GetMatrix();
				auto minP = col.GetMeshMinPosition(0);
				auto maxP = col.GetMeshMaxPosition(0);
				Util::VECTOR3D localCenter = (maxP + minP) * 0.5f;

				// OBBのワールド重心を軸に回転＆並進移動
				Util::VECTOR3D worldCenter = Util::Matrix4x4::Vtrans(localCenter, mat) + m_Vel;
				Util::Matrix4x4 newRot = mat.rotation() * Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), m_AngVelY);
				Util::VECTOR3D worldOffset = Util::Matrix4x4::Vtrans(localCenter, newRot);
				SetMatrix(newRot * Util::Matrix4x4::Mtrans(worldCenter - worldOffset));

				// 床との摩擦による減衰（接地時のみ水平速度を減衰）
				if (m_IsGrounded) {
					m_Vel.x *= 0.85f;
					m_Vel.z *= 0.85f;
					m_AngVelY *= 0.85f;
				}
				else {
					m_Vel.x *= 0.98f;
					m_Vel.z *= 0.98f;
					m_AngVelY *= 0.98f;
				}

				// 微小になったら完全停止
				if (m_IsGrounded && (m_Vel.x * m_Vel.x + m_Vel.z * m_Vel.z) < 1e-5f) {
					m_Vel.x = 0.0f;
					m_Vel.z = 0.0f;
				}
				if (std::abs(m_AngVelY) < 1e-4f) {
					m_AngVelY = 0.0f;
				}
			}
		}
		//*
		if (m_IsBreak) {
			model.SetAnim(m_AnimSelect).Update(false, 1.f);
			model.SetAnim(m_AnimSelect).SetPer(1.f);
			model.FlipAnimAll();
			m_Timer -= 1.f / 60.f;
		}
		//*/
		if (m_Timer <= 1.f) {
			model.SetOpacityRate(m_Timer);
		}
		if (m_Timer <= 0.f) {
			ObjectPool::Instance()->Sub(this);
		}
	}
};
