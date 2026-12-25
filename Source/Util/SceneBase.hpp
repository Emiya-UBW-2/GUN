#pragma once

#include "Util.hpp"

class SceneBase {
protected:
	Camera3DInfo m_Camera3DInfo;
public:
	const auto& GetCamera3DInfo() const noexcept { return m_Camera3DInfo; }
public:
	virtual void Load() = 0;
	virtual void StartUpdate() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;
	virtual void Dispose() = 0;
};
