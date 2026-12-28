#pragma once
#define NOMINMAX
#include <string>
#include <vector>
#include <cstdint>
#include "../Obj/Chara.h"

// モーフ編集用アンドゥ履歴管理（Ctrl+Z専用）
class MorphUndoHistory {
	static constexpr size_t kMaxHistory = 50;
	std::vector<std::vector<AnimTrack<MorphKey>>> m_snapshots;

public:
	void PushSnapshot(const MorphList& animList);
	bool Undo(MorphList& animList);
	size_t GetCount() const noexcept { return m_snapshots.size(); }
};

// モーション編集用アンドゥ履歴管理（Ctrl+Z専用）
class MotionUndoHistory {
	static constexpr size_t kMaxHistory = 50;
	std::vector<std::vector<AnimTrack<MotionKey>>> m_snapshots;

public:
	void PushSnapshot(const MotionList& motionList);
	bool Undo(MotionList& motionList);
	size_t GetCount() const noexcept { return m_snapshots.size(); }
};

// モーフ値調整用スライダーUI
class MorphSlider {
	std::string m_label;     // 表示名
	std::string m_trackName; // m_animList 内のトラック名（指の場合は "14"~"23"）
	int m_x, m_y, m_w, m_h;
	float m_minVal, m_maxVal;
	bool m_isDragging = false;
	bool m_isHovered = false;

public:
	MorphSlider(std::string label, std::string trackName, int x, int y, int w = 175, int h = 18, float minVal = 0.0f, float maxVal = 1.0f);

	bool IsHovered() const noexcept;
	const std::string& GetLabel() const noexcept { return m_label; }
	const std::string& GetTrackName() const noexcept { return m_trackName; }
	float GetMinVal() const noexcept { return m_minVal; }
	float GetMaxVal() const noexcept { return m_maxVal; }

	bool Update(MorphList& animList, uint32_t frameNo, std::string& selectedTrackName, MorphUndoHistory& undoHistory);
	void Draw(int fontHandle, const MorphList& animList, float currentFrame, bool isSelected) const;
};

// モーフ＆モーション編集UI一式を統合管理するクラス
class MorphEditorUI {
	// 全体シークバー＆範囲切り出しUIレイアウト（画面下部）
	static constexpr int kTimelineX = 16;
	static constexpr int kTimelineY = kWindowHeight - 36;
	static constexpr int kTimelineW = kWindowWidth - 150;
	static constexpr int kTimelineH = 18;
	static constexpr int kExportBtnX = kTimelineX + kTimelineW + 10;
	static constexpr int kExportBtnY = kTimelineY - 2;
	static constexpr int kExportBtnW = 110;
	static constexpr int kExportBtnH = 22;

	// 選択トラック用波形グラフ（シークバーのすぐ上に配置）
	static constexpr int kGraphX = 16;
	static constexpr int kGraphY = kTimelineY - 166;
	static constexpr int kGraphW = 360;
	static constexpr int kGraphH = 140;
	static constexpr float kGraphHalfRangeF = 60.0f; // 前後60F

	struct WaveformGraphState {
		enum class DragMode { None, Seek, DragKey };
		DragMode mode = DragMode::None;
		float dragStartFrame = 0.0f;
		uint32_t draggingKeyFrame = 0;

		// ダブルクリック検出用
		int framesSinceLastClick = 999;
		int lastClickX = 0;
		int lastClickY = 0;
	};

	struct TimelineState {
		enum class DragMode { None, Seek, RangeStart, RangeEnd };
		DragMode mode = DragMode::None;
		uint32_t rangeStart = 0;
		uint32_t rangeEnd = 0;
		bool initialized = false;
	};

	// 3Dモーション編集点の状態管理（m_motionList 全トラック対応）
	struct MotionPointState {
		struct ScreenPointCache {
			std::string trackName;
			float screenX = 0.0f;
			float screenY = 0.0f;
			float screenZ = 0.0f;
			Util::VECTOR3D worldPos{};
		};

		std::string selectedTrackName;
		std::string hoveredTrackName;
		bool isDragging = false;
		Util::VECTOR3D worldPerPixelX{};
		Util::VECTOR3D worldPerPixelY{};
		int framesSinceLastClick = 999;
		int lastClickX = 0;
		int lastClickY = 0;

		// ホイール連続回転時のアンドゥ履歴まとめ用（60F以内は同一操作とみなす）
		int wheelUndoTimer = 0;
		std::string wheelUndoTrackName;
		uint32_t wheelUndoFrameNo = 0;

		mutable std::vector<ScreenPointCache> screenPoints;
		mutable Util::VECTOR3D cachedWorldPerPixelX{};
		mutable Util::VECTOR3D cachedWorldPerPixelY{};
		mutable Util::VECTOR3D cachedLocalViewAxis{ Util::VECTOR3D::forward() };
	};


	int m_fontHandle = -1;
	std::vector<MorphSlider> m_sliders;
	std::string m_selectedTrackName;
	WaveformGraphState m_graphState;
	TimelineState m_timelineState;
	MorphUndoHistory m_undoHistory;
	MotionUndoHistory m_motionUndoHistory;
	MotionPointState m_motionPointState;
	std::string m_lastExportDir = "data/anim";

	int m_saveNoticeTimer = 0;
	std::string m_saveNoticeText;
	bool m_showHelp = true;

	static bool IsMouseOverGraph() noexcept;
	static bool IsMouseOverTimeline() noexcept;
	static bool IsMouseOverExportBtn() noexcept;
	static bool SelectFolderDialog(std::string& outPath, const std::string& initialDir);

	static Util::Matrix4x4 GetMotionPointParentWorldMat(const CharaMotion& charaMotion, const Chara& chara, const AnimTrack<MotionKey>& track, float currentFrame) noexcept;
	static Util::VECTOR3D CalcMotionPointWorldPos(const CharaMotion& charaMotion, const Chara& chara, const AnimTrack<MotionKey>& track, float currentFrame) noexcept;
	bool UpdateMotionPoint(CharaMotion& charaMotion, const Chara& chara, float& currentFrame, float maxFrame, bool& rightClickedOnUi);
	void DrawMotionPointAndGraph(const CharaMotion& charaMotion, const Chara& chara, float currentFrame) const;

	bool UpdateTimeline(
		CharaMotion& charaMotion, float& currentFrame, uint32_t totalFrames);
	void DrawTimeline(float currentFrame, uint32_t totalFrames) const;

	bool UpdateWaveformGraph(
		MorphList& animList, const MorphSlider& selectedSlider, float& currentFrame, float maxFrame);
	void DrawWaveformGraph(const MorphList& animList, const MorphSlider& selectedSlider, float currentFrame) const;
	void DrawStatusAndHelp(float currentFrame, int totalFrames) const;

public:
	struct UpdateResult {
		bool rightClickedOnUi = false; // UI上で右クリックが消費されたか（カメラ回転の抑止判定用）
		bool stopPlayback = false;     // UI操作やUndoにより再生を一時停止すべきか
	};

	MorphEditorUI() = default;
	~MorphEditorUI();

	MorphEditorUI(const MorphEditorUI&) = delete;
	MorphEditorUI& operator=(const MorphEditorUI&) = delete;

	void Init();
	UpdateResult Update(CharaMotion& charaMotion, const Chara& chara, float& currentFrame);
	void Draw(const CharaMotion& charaMotion, const Chara& chara, float currentFrame) const;
};
