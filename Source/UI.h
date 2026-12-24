#pragma once
#define NOMINMAX
#include <string>
#include <vector>
#include <cstdint>
#include "Chara.h"

// 繧ｭ繝ｼ蜈･蜉帷憾諷狗ｮ｡逅・畑繝倥Ν繝代・・・繝輔Ξ繝ｼ繝縺ｫ縺､縺・蝗・Update() 繧貞他繧薙〒菴ｿ逕ｨ・・
class KeyInput {
	static constexpr int kRepeatStartFrame = 30; // 繝ｪ繝斐・繝磯幕蟋九∪縺ｧ縺ｮ蠕・ｩ溘ヵ繝ｬ繝ｼ繝謨ｰ
	static constexpr int kRepeatInterval = 3;    // 繝ｪ繝斐・繝育匱逕滄俣髫費ｼ医ヵ繝ｬ繝ｼ繝・・

	int m_keyCode;
	int m_holdFrames = 0; // 謚ｼ縺礼ｶ壹￠繧峨ｌ縺ｦ縺・ｋ繝輔Ξ繝ｼ繝謨ｰ・・: 譛ｪ謚ｼ荳・ 1: 謚ｼ縺励◆迸ｬ髢・ 2莉･荳・ 謚ｼ縺礼ｶ壹￠・・

public:
	explicit KeyInput(int keyCode) noexcept;

	void Update() noexcept;
	bool Press() const noexcept;
	bool Down() const noexcept;
	bool Repeat() const noexcept;
};

// 繝｢繝ｼ繝慕ｷｨ髮・畑繧｢繝ｳ繝峨ぇ螻･豁ｴ邂｡逅・ｼ・trl+Z蟆ら畑・・
class MorphUndoHistory {
	static constexpr size_t kMaxHistory = 50;
	std::vector<std::vector<AnimTrack<MorphKey>>> m_snapshots;

public:
	void PushSnapshot(const MorphList& animList);
	bool Undo(MorphList& animList);
	size_t GetCount() const noexcept { return m_snapshots.size(); }
};

// 繝｢繝ｼ繝募､隱ｿ謨ｴ逕ｨ繧ｹ繝ｩ繧､繝繝ｼUI
class MorphSlider {
	std::string m_label;     // 陦ｨ遉ｺ蜷・
	std::string m_trackName; // m_animList 蜀・・繝医Λ繝・け蜷搾ｼ域欠縺ｮ蝣ｴ蜷医・ "14"?"23"・・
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

// 繝｢繝ｼ繝慕ｷｨ髮・I荳蠑擾ｼ医せ繝ｩ繧､繝繝ｼ繝ｻ豕｢蠖｢繧ｰ繝ｩ繝輔・繧｢繝ｳ繝峨ぇ繝ｻ繧ｷ繝ｧ繝ｼ繝医き繝・ヨ繝ｻ繧ｹ繝・・繧ｿ繧ｹ陦ｨ遉ｺ・峨ｒ邨ｱ蜷育ｮ｡逅・☆繧九け繝ｩ繧ｹ
class MorphEditorUI {
	static constexpr int kGraphX = 16;
	static constexpr int kGraphY = kWindowHeight - 172;
	static constexpr int kGraphW = 360;
	static constexpr int kGraphH = 140;
	static constexpr float kGraphHalfRangeF = 60.0f; // 蜑榊ｾ・0F

	struct WaveformGraphState {
		enum class DragMode { None, Seek, DragKey };
		DragMode mode = DragMode::None;
		float dragStartFrame = 0.0f;
		uint32_t draggingKeyFrame = 0;

		// 繝繝悶Ν繧ｯ繝ｪ繝・け讀懷・逕ｨ
		int framesSinceLastClick = 999;
		int lastClickX = 0;
		int lastClickY = 0;
	};

	int m_fontHandle = -1;
	std::vector<MorphSlider> m_sliders;
	std::string m_selectedTrackName;
	WaveformGraphState m_graphState;
	MorphUndoHistory m_undoHistory;

	KeyInput m_keyDelete{ KEY_INPUT_DELETE };
	KeyInput m_keyZ{ KEY_INPUT_Z };
	KeyInput m_keyS{ KEY_INPUT_S };
	KeyInput m_keyH{ KEY_INPUT_H };

	int m_saveNoticeTimer = 0; // 菫晏ｭ伜ｮ御ｺ・Γ繝・そ繝ｼ繧ｸ縺ｮ陦ｨ遉ｺ谿九ｊ繝輔Ξ繝ｼ繝謨ｰ
	bool m_showHelp = true;    // 謫堺ｽ懆ｪｬ譏弱・陦ｨ遉ｺ繝輔Λ繧ｰ
	int m_mouseX = 0;
	int m_mouseY = 0;

	static bool IsMouseOverGraph(int mouseX, int mouseY) noexcept;
	bool UpdateWaveformGraph(int mouseX, int mouseY, bool isLeftDown, bool isLeftPress,
		MorphList& animList, const MorphSlider& selectedSlider, float& currentFrame, float maxFrame);
	void DrawWaveformGraph(const MorphList& animList, const MorphSlider& selectedSlider, float currentFrame) const;
	void DrawStatusAndHelp(float currentFrame, int totalFrames) const;

public:
	struct UpdateResult {
		bool rightClickedOnUi = false; // UI荳翫〒蜿ｳ繧ｯ繝ｪ繝・け縺梧ｶ郁ｲｻ縺輔ｌ縺溘°・医き繝｡繝ｩ蝗櫁ｻ｢縺ｮ謚第ｭ｢蛻､螳夂畑・・
		bool stopPlayback = false;     // UI謫堺ｽ懊ｄUndo縺ｫ繧医ｊ蜀咲函繧剃ｸ譎ょ●豁｢縺吶∋縺阪°
	};

	MorphEditorUI() = default;
	~MorphEditorUI();

	MorphEditorUI(const MorphEditorUI&) = delete;
	MorphEditorUI& operator=(const MorphEditorUI&) = delete;

	void Init();
	UpdateResult Update(int mouseX, int mouseY, bool isLeftDown, bool isLeftPress, bool isRightPress,
		Chara& chara, Gun& gun, float& currentFrame);
	void Draw(const Chara& chara, float currentFrame) const;
};
