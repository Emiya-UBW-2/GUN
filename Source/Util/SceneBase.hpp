#pragma once

#include "Util.hpp"
#include "Camera.hpp"

class SceneBase {
protected:
	Camera::Camera3D m_Camera3D;
public:
	const auto& GetCamera3D() const noexcept { return m_Camera3D; }
protected:
	virtual void UpdateSub() = 0;
public:
	virtual void Load() = 0;
	virtual void StartUpdate() = 0;
	void Update() {
		UpdateSub();
		m_Camera3D.Update();
	}
	virtual void DrawBG() = 0;
	virtual void Draw() = 0;
	virtual void DrawShadow() = 0;
	virtual void DrawShadowRigid() = 0;
	virtual void Dispose() = 0;
};
