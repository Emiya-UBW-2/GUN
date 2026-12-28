#pragma once
#pragma warning(disable:4464)
#include "Util.hpp"

namespace Camera {
	class Camera3DInfo {
		Util::VECTOR3D	m_pos{};
		Util::VECTOR3D	m_vec{};
		Util::VECTOR3D	m_up{ Util::VECTOR3D::up() };	// カメラ
		float		m_fov{ DX_PI_F / 2 };		// カメラ
		float		m_near{ 0.1f };
		float		m_far{ 10.f };	// ニアファー
	public:
		const auto& GetCamPos(void)const noexcept { return this->m_pos; }
		const auto& GetCamVec(void)const noexcept { return this->m_vec; }
		const auto& GetCamUp(void)const noexcept { return this->m_up; }
		const auto& GetCamFov(void)const noexcept { return this->m_fov; }
		const auto& GetCamNear(void)const noexcept { return this->m_near; }
		const auto& GetCamFar(void)const noexcept { return this->m_far; }
	public:
		void			SetCamPos(const Util::VECTOR3D& cam_pos, const Util::VECTOR3D& cam_vec, const Util::VECTOR3D& cam_up) noexcept {
			this->m_pos = cam_pos;
			this->m_vec = cam_vec;
			this->m_up = cam_up;
		}
		void			SetNowCamPos(void) noexcept {
			SetCamPos(DxLib::GetCameraPosition(), DxLib::GetCameraTarget(), DxLib::GetCameraUpVector());
		}
		void			SetCamInfo(float cam_fov_, float cam_near_, float cam_far_) noexcept {
			this->m_fov = cam_fov_;
			this->m_near = cam_near_;
			this->m_far = cam_far_;
		}
		void FlipCamInfo(void) const noexcept {
			SetUpCamInfo(this->m_pos, this->m_vec, this->m_up, this->m_fov, this->m_near, this->m_far);
		}

		const Util::Matrix4x4 GetViewMatrix(void) const noexcept {
			DxLib::MATRIX mat_view;					// ビュー行列
			DxLib::VECTOR vec_from = this->m_pos.get();		// カメラの位置
			DxLib::VECTOR vec_lookat = this->m_vec.get();  // カメラの注視点
			DxLib::VECTOR vec_up = this->m_up.get();    // カメラの上方向
			CreateLookAtMatrix(&mat_view, &vec_from, &vec_lookat, &vec_up);
			return mat_view;
		}

		const Util::Matrix4x4 GetProjectionMatrix(void) const noexcept {
			DxLib::MATRIX mat_view;					// プロジェクション行列
			CreatePerspectiveFovMatrix(&mat_view, this->m_fov, this->m_near, this->m_far);
			return mat_view;
		}

		static void SetUpCamInfo(const Util::VECTOR3D& campos, const Util::VECTOR3D& camvec, const Util::VECTOR3D& camup, float fov, float near_, float far_) noexcept {
			DxLib::SetCameraNearFar(near_, far_);
			DxLib::SetupCamera_Perspective(fov);
			DxLib::SetCameraPositionAndTargetAndUpVec(campos.get(), camvec.get(), camup.get());
		}
	};
	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	// カメラシェイク込み
	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	class Camera3D {
	private:
		float						m_SendShakeTime{ 1.f };
		float						m_SendShakePower{ 1.f };
		float						m_Timer{ 0.f };
		char		padding[4]{};
		Util::VECTOR3D				m_Shake1{};
		Util::VECTOR3D				m_Shake2{};
		Camera3DInfo				m_Camera{};
		Camera3DInfo				m_CameraForDraw{};
	public:
		const auto& GetCamera(void) const noexcept { return this->m_Camera; }
		const auto& GetCameraForDraw(void) const noexcept { return this->m_CameraForDraw; }
	public:
		void			SetCamPos(const Util::VECTOR3D& cam_pos, const Util::VECTOR3D& cam_vec, const Util::VECTOR3D& cam_up) noexcept {
			auto Shake = Util::Matrix3x3::Vtrans(this->m_Shake2, Util::Matrix3x3::Axis1(cam_up.normalized(), (cam_vec - cam_pos).normalized()));
			this->m_Camera.SetCamPos(cam_pos, cam_vec, cam_up);
			this->m_CameraForDraw.SetCamPos(cam_pos + Shake, cam_vec + Shake, cam_up);
		}
		void			SetCamInfo(float cam_fov_, float cam_near_, float cam_far_) noexcept {
			this->m_Camera.SetCamInfo(cam_fov_, cam_near_, cam_far_);
			this->m_CameraForDraw.SetCamInfo(cam_fov_, cam_near_, cam_far_);
		}
		void			SetCamShake(float time, float power) noexcept {
			this->m_SendShakeTime = time;
			this->m_SendShakePower = power;
			this->m_Timer = this->m_SendShakeTime;
		}
		void			StopCamShake(void) noexcept {
			this->m_SendShakeTime = 1.f;
			this->m_SendShakePower = 1.f;
			this->m_Timer = 0.f;
			this->m_Shake1 = Util::VECTOR3D::zero();
			this->m_Shake2 = Util::VECTOR3D::zero();
		}
	public:
		Camera3D(void) noexcept {}
		Camera3D(const Camera3D&) = delete;
		Camera3D(Camera3D&&) = delete;
		Camera3D& operator=(const Camera3D&) = delete;
		Camera3D& operator=(Camera3D&&) = delete;

		virtual ~Camera3D(void) noexcept {}
	public:
		void Update(void) noexcept {
			if (this->m_SendShakeTime == 0.f) { return; }
			auto RandRange = this->m_Timer / this->m_SendShakeTime * this->m_SendShakePower;
			Easing(&this->m_Shake1, Util::VECTOR3D::vget(Util::GetRandf(RandRange), Util::GetRandf(RandRange),0.f), 0.9f);
			Easing(&this->m_Shake2, this->m_Shake1, 0.9f);
			this->m_Timer = std::max(this->m_Timer - 1.f / 60.f, 0.f);
		}
	};
}
