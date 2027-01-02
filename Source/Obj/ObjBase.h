#pragma once
#include "../Util/MV1.hpp"

enum class ObjectType {
	Chara,
	Gun,
	AnimAmmo,
	EmptyAmmo,
	Bullet,
	BreakableObject,
	Max,
};

class IModelBase {
protected:
	bool		m_IsActive{ false };
	std::string	m_FilePath;
public:
	virtual ~IModelBase() {}
protected:
	virtual size_t GetBoneNum() const noexcept = 0;
	virtual const char* GetBoneNameStr(size_t) const noexcept = 0;
public:
	virtual ObjectType GetObjectType() const noexcept = 0;

	virtual void OnSpawn() noexcept {}
	virtual void OnRelease() noexcept {}

	virtual void LoadSub() noexcept = 0;
	virtual void Update() noexcept = 0;
	virtual void Draw() const noexcept = 0;
	virtual void DrawFront() const noexcept = 0;
	virtual void DrawShadow() const noexcept = 0;
public:
	void SetActive(bool value) noexcept { m_IsActive = value; }
public:
	const auto& GetIsActive() const noexcept { return m_IsActive; }
	const auto& GetFilePath() const noexcept { return m_FilePath; }
};

// MV1モデルとボーン配列を管理する共通基底クラス
template<class BoneT>
class ModelBase : public IModelBase {
public:
	Util::MV1 model;
	std::vector<Util::BoneInfo> m_BoneInfo;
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
	const Util::BoneInfo& GetBoneInfo(BoneT bone) const noexcept { return m_BoneInfo[static_cast<size_t>(bone)]; }
	std::string GetBoneName(BoneT bone) const noexcept { return model.GetFrameName(GetBoneInfo(bone).boneId); }
	Util::Matrix4x4 GetBoneLocalMat(BoneT bone) const noexcept { return model.GetFrameLocalMatrix(GetBoneInfo(bone).boneId); }
	Util::Matrix4x4 GetBoneWorldMat(BoneT bone) const noexcept { return model.GetFrameLocalWorldMatrix(GetBoneInfo(bone).boneId); }
	void SetBoneLocalMatrix(BoneT bone, const Util::Matrix4x4& mat) const noexcept { model.SetFrameLocalMatrix(GetBoneInfo(bone).boneId, mat); }
	void ResetBoneLocalMatrix(BoneT bone) const noexcept { model.ResetFrameUserLocalMatrix(GetBoneInfo(bone).boneId); }

	// モデルのロードと定義済みボーンのID・初期行列のキャッシュ
	void Load(const char* filePath) {
		m_FilePath = filePath;
		if (m_FilePath == "") {
			LoadSub();
			return;
		}
		Util::MV1::Load(m_FilePath, &model);
		if (!model.IsActive()) { return; }
		Util::MV1::SetAnime(&model, model);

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
		LoadSub();
	}

	// 標準的な描画処理（必要に応じて派生クラスで上書き可能）
	void Draw() const noexcept override {
		if (m_IsActive) {
			for (int loop = 0; loop < model.GetMeshNum(); ++loop) {
				if (!model.GetMeshSemiTransState(loop)) {
					model.DrawMesh(loop);
				}
			}
		}
	}
	void DrawFront() const noexcept override {
		if (m_IsActive) {
			for (int loop = 0; loop < model.GetMeshNum(); ++loop) {
				if (model.GetMeshSemiTransState(loop)) {
					model.DrawMesh(loop);
				}
			}
		}
	}
	void DrawShadow() const noexcept override {
		if (m_IsActive) {
			model.DrawModel();
		}
	}
};
