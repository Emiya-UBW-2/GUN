#pragma once
#define NOMINMAX
#include <string>
#include <vector>
#include <cstdint>
#include "Chara.h"

// キー入力状態管理用ヘルパー（1フレームにつき1回 Update() を呼んで使用）
class KeyInput {
	static constexpr int kRepeatStartFrame = 30; // リピート開始までの待機フレーム数
	static constexpr int kRepeatInterval = 3;    // リピート発生間隔（フレーム）

	int m_keyCode;
	int m_holdFrames = 0; // 押し続けられているフレーム数（0: 未押下, 1: 押した瞬間, 2以上: 押し続け）

public:
	explicit KeyInput(int keyCode) noexcept;

	void Update() noexcept;
	bool Press() const noexcept;
	bool Down() const noexcept;
	bool Repeat() const noexcept;
};

// モーフ編集用アンドゥ履歴管理（Ctrl+Z専用）
class MorphUndoHistory {
	static constexpr size_t kMaxHistory = 50;
	std::vector<std::vector<AnimTrack<MorphKey>>> m_snapshots;

public:
	void PushSnapshot(const MorphList& animList);
	bool Undo(MorphList& animList);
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

	bool IsHovered(int mouseX, int mouseY) const noexcept;
	const std::string& GetLabel() const noexcept { return m_label; }
	const std::string& GetTrackName() const noexcept { return m_trackName; }
	float GetMinVal() const noexcept { return m_minVal; }
	float GetMaxVal() const noexcept { return m_maxVal; }

	bool Update(int mouseX, int mouseY, bool isLeftDown, bool isLeftPress, bool isRightPress,
		MorphList& animList, uint32_t frameNo, std::string& selectedTrackName, MorphUndoHistory& undoHistory);
	void Draw(int fontHandle, const MorphList& animList, float currentFrame, bool isSelected) const;
};

// モーフ編集UI一式（スライダー・波形グラフ・タイムライン切り出し・アンドゥ・ショートカット）を統合管理するクラス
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

	int m_fontHandle = -1;
	std::vector<MorphSlider> m_sliders;
	std::string m_selectedTrackName;
	WaveformGraphState m_graphState;
	TimelineState m_timelineState;
	MorphUndoHistory m_undoHistory;

	KeyInput m_keyDelete{ KEY_INPUT_DELETE };
	KeyInput m_keyZ{ KEY_INPUT_Z };
	KeyInput m_keyS{ KEY_INPUT_S };
	KeyInput m_keyE{ KEY_INPUT_E };
	KeyInput m_keyH{ KEY_INPUT_H };
	KeyInput m_keyLBracket{ KEY_INPUT_LBRACKET }; // [ キー（@位置）
	KeyInput m_keyRBracket{ KEY_INPUT_RBRACKET }; // ] キー（[位置）

	int m_saveNoticeTimer = 0; // 保存完了メッセージの表示残りフレーム数
	std::string m_saveNoticeText;
	bool m_showHelp = true;    // 操作説明の表示フラグ
	int m_mouseX = 0;
	int m_mouseY = 0;

	static bool IsMouseOverGraph(int mouseX, int mouseY) noexcept;
	static bool IsMouseOverTimeline(int mouseX, int mouseY) noexcept;
	static bool IsMouseOverExportBtn(int mouseX, int mouseY) noexcept;
	static bool SelectFolderDialog(std::string& outPath);

	bool UpdateTimeline(int mouseX, int mouseY, bool isLeftDown, bool isLeftPress,
		Chara& chara, float& currentFrame, uint32_t totalFrames);
	void DrawTimeline(float currentFrame, uint32_t totalFrames) const;

	bool UpdateWaveformGraph(int mouseX, int mouseY, bool isLeftDown, bool isLeftPress,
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
	UpdateResult Update(int mouseX, int mouseY, bool isLeftDown, bool isLeftPress, bool isRightPress,
		Chara& chara, float& currentFrame);
	void Draw(const Chara& chara, float currentFrame) const;
};
