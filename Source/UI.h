#pragma once
#define NOMINMAX
#include "Chara.h"

namespace {
	// キー入力状態管理用ヘルパー（1フレームにつき1回 Update() を呼んで使用）
	class KeyInput {
		static constexpr int kRepeatStartFrame = 30; // リピート開始までの待機フレーム数
		static constexpr int kRepeatInterval = 3;    // リピート発生間隔（フレーム）

		int m_keyCode;
		int m_holdFrames = 0; // 押し続けられているフレーム数（0: 未押下, 1: 押した瞬間, 2以上: 押し続け）
	public:
		explicit KeyInput(int keyCode) noexcept : m_keyCode(keyCode) {}

		// 毎フレーム1回呼び出して入力状態を更新
		void Update() noexcept {
			if (DxLib::CheckHitKey(m_keyCode) != 0) {
				++m_holdFrames;
			}
			else {
				m_holdFrames = 0;
			}
		}

		// 押した瞬間（従来の Trigger に相当）
		bool Press() const noexcept {
			return m_holdFrames == 1;
		}

		// 押し続けている間ずっと有効
		bool Down() const noexcept {
			return m_holdFrames > 0;
		}

		// 押した瞬間(1F)と、押してから30F経過後(31F目以降)に3F間隔で有効
		bool Repeat() const noexcept {
			if (m_holdFrames == 1) return true;
			if (m_holdFrames > kRepeatStartFrame) {
				return ((m_holdFrames - (kRepeatStartFrame + 1)) % kRepeatInterval) == 0;
			}
			return false;
		}
	};

	// モーフ編集用アンドゥ履歴管理（Ctrl+Z専用）
	class MorphUndoHistory {
		static constexpr size_t kMaxHistory = 50;
		std::vector<std::vector<AnimTrack<MorphKey>>> m_snapshots;

	public:
		// 編集操作の直前に現在のトラック状態を保存
		void PushSnapshot(const MorphList& animList) {
			if (m_snapshots.size() >= kMaxHistory) {
				m_snapshots.erase(m_snapshots.begin());
			}
			m_snapshots.push_back(animList.m_tracks);
		}

		// 直前の状態へ復元（履歴があれば true を返す）
		bool Undo(MorphList& animList) {
			if (m_snapshots.empty()) return false;
			animList.m_tracks = std::move(m_snapshots.back());
			m_snapshots.pop_back();
			return true;
		}

		size_t GetCount() const noexcept { return m_snapshots.size(); }
	};

	// モーフ値調整用スライダーUI
	class MorphSlider {
		std::string m_label;     // 表示名
		std::string m_trackName; // m_animList 内のトラック名（指の場合は "14"〜"23"）
		int m_x, m_y, m_w, m_h;
		float m_minVal, m_maxVal;
		bool m_isDragging = false;
		bool m_isHovered = false;

	public:
		MorphSlider(std::string label, std::string trackName, int x, int y, int w = 175, int h = 18, float minVal = 0.0f, float maxVal = 1.0f)
			: m_label(std::move(label)), m_trackName(std::move(trackName)), m_x(x), m_y(y), m_w(w), m_h(h), m_minVal(minVal), m_maxVal(maxVal) {
		}

		bool IsHovered(int mouseX, int mouseY) const noexcept {
			return (mouseX >= m_x && mouseX <= m_x + m_w && mouseY >= m_y && mouseY <= m_y + m_h);
		}

		const std::string& GetLabel() const noexcept { return m_label; }
		const std::string& GetTrackName() const noexcept { return m_trackName; }
		float GetMinVal() const noexcept { return m_minVal; }
		float GetMaxVal() const noexcept { return m_maxVal; }

		bool Update(int mouseX, int mouseY, bool isLeftDown, bool isLeftPress, bool isRightPress,
			MorphList& animList, uint32_t frameNo, std::string& selectedTrackName, MorphUndoHistory& undoHistory) {
			m_isHovered = IsHovered(mouseX, mouseY);

			if (isRightPress && m_isHovered) {
				selectedTrackName = (selectedTrackName == m_trackName) ? "" : m_trackName;
			}

			const int delBtnX1 = m_x + m_w - 16;
			bool hoveredDelete = (mouseX >= delBtnX1 && mouseX <= m_x + m_w && mouseY >= m_y && mouseY <= m_y + m_h);

			if (isLeftPress && m_isHovered) {
				auto* track = animList.GetOrCreate(m_trackName);
				auto it = std::find_if(track->keys.begin(), track->keys.end(), [frameNo](const MorphKey& k) {
					return k.GetFrameNo() == frameNo;
					});

				// 削除またはドラッグ編集を開始する直前にスナップショットを保存
				undoHistory.PushSnapshot(animList);

				if (it != track->keys.end() && hoveredDelete) {
					track->keys.erase(it);
					return false;
				}
				m_isDragging = true;
			}
			if (!isLeftDown) {
				m_isDragging = false;
			}

			if (m_isDragging) {
				float ratio = std::clamp(static_cast<float>(mouseX - m_x) / static_cast<float>(m_w), 0.0f, 1.0f);
				float newVal = m_minVal + (m_maxVal - m_minVal) * ratio;
				newVal = std::round(newVal * 100.f) / 100.f;

				auto* track = animList.GetOrCreate(m_trackName);
				if (track->targetId == -1) {
					try {
						std::size_t pos = 0;
						int value = std::stoi(track->name, &pos);
						if (pos == track->name.length()) track->targetId = value;
					}
					catch (...) {}
				}

				auto it = std::find_if(track->keys.begin(), track->keys.end(), [frameNo](const MorphKey& k) {
					return k.GetFrameNo() == frameNo;
					});

				if (it != track->keys.end()) {
					it->weight = newVal;
				}
				else {
					MorphKey key{};
					key.frameNo = frameNo;
					key.weight = newVal;
					track->keys.push_back(key);
					track->Sort();
				}
			}
			return m_isDragging;
		}

		// スライダー描画（原色・高彩度カラー版）
		void Draw(int fontHandle, const MorphList& animList, float currentFrame, bool isSelected) const {
			float currentVal = 0.0f;
			bool hasKey = false;
			const uint32_t frameNo = static_cast<uint32_t>(currentFrame);

			for (const auto& track : animList.GetList()) {
				if (track.name == m_trackName) {
					currentVal = track.Evaluate(currentFrame).GetWeight();
					hasKey = std::any_of(track.keys.begin(), track.keys.end(), [frameNo](const MorphKey& k) {
						return k.GetFrameNo() == frameNo;
						});
					break;
				}
			}

			// 背景枠（濃い黒）
			DxLib::DrawBox(m_x, m_y, m_x + m_w, m_y + m_h, GetColor(15, 15, 20), TRUE);

			// 双方向ゲージ（原色シアン / 原色マゼンタ / ドラッグ中は原色オレンジ）
			float clampedVal = std::clamp(currentVal, m_minVal, m_maxVal);
			if (m_minVal < 0.0f && m_maxVal > 0.0f) {
				float zeroRatio = (0.0f - m_minVal) / (m_maxVal - m_minVal);
				float valRatio = (clampedVal - m_minVal) / (m_maxVal - m_minVal);
				int zeroX = m_x + static_cast<int>(m_w * zeroRatio);
				int valX = m_x + static_cast<int>(m_w * valRatio);

				unsigned int barColor = m_isDragging ? GetColor(255, 140, 0)
					: (clampedVal >= 0.0f ? GetColor(0, 180, 255) : GetColor(255, 0, 140));
				DxLib::DrawBox(std::min(zeroX, valX), m_y, std::max(zeroX, valX), m_y + m_h, barColor, TRUE);
				DxLib::DrawLine(zeroX, m_y, zeroX, m_y + m_h, GetColor(255, 255, 255));
			}
			else {
				float ratio = (clampedVal - m_minVal) / (m_maxVal - m_minVal);
				int fillW = static_cast<int>(m_w * ratio);
				unsigned int barColor = m_isDragging ? GetColor(255, 140, 0) : GetColor(0, 220, 80);
				DxLib::DrawBox(m_x, m_y, m_x + fillW, m_y + m_h, barColor, TRUE);
			}

			// 外枠線（選択中: 原色ライムグリーン太枠 / キー有り: 原色イエロー / 通常: 白）
			if (isSelected) {
				DxLib::DrawBox(m_x - 1, m_y - 1, m_x + m_w + 1, m_y + m_h + 1, GetColor(0, 255, 0), FALSE);
				DxLib::DrawBox(m_x, m_y, m_x + m_w, m_y + m_h, GetColor(0, 255, 0), FALSE);
			}
			else {
				unsigned int borderColor = hasKey ? GetColor(255, 255, 0) : GetColor(200, 200, 200);
				DxLib::DrawBox(m_x, m_y, m_x + m_w, m_y + m_h, borderColor, FALSE);
			}

			// 現在フレームにキーがある場合：右端にマーカー描画（削除可能時は原色レッド＋白バツ）
			if (hasKey) {
				bool canDelete = (m_isHovered || isSelected);
				int cx = m_x + m_w - 8;
				int cy = m_y + m_h / 2;
				unsigned int markerColor = canDelete ? GetColor(255, 0, 0) : GetColor(255, 255, 0);

				DxLib::DrawBox(cx - 5, cy - 5, cx + 6, cy + 6, markerColor, TRUE);
				if (canDelete) {
					DxLib::DrawLine(cx - 3, cy - 3, cx + 4, cy + 4, GetColor(255, 255, 255));
					DxLib::DrawLine(cx + 3, cy - 3, cx - 4, cy + 4, GetColor(255, 255, 255));
				}
			}

			// ラベルと現在値テキスト
			DxLib::DrawFormatStringToHandle(m_x + 4, m_y + 1, GetColor(255, 255, 255), fontHandle, "%s: %.2f", m_label.c_str(), currentVal);
		}
	};

	// モーフ編集UI一式（スライダー・波形グラフ・アンドゥ・ショートカット・ステータス表示）を統合管理するクラス
	class MorphEditorUI {
		// 波形グラフの配置・表示範囲定数
		static constexpr int kGraphX = 16;
		static constexpr int kGraphY = kWindowHeight - 172;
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

		int m_fontHandle = -1;
		std::vector<MorphSlider> m_sliders;
		std::string m_selectedTrackName;
		WaveformGraphState m_graphState;
		MorphUndoHistory m_undoHistory;

		KeyInput m_keyDelete{ KEY_INPUT_DELETE };
		KeyInput m_keyZ{ KEY_INPUT_Z };
		KeyInput m_keyS{ KEY_INPUT_S };
		KeyInput m_keyH{ KEY_INPUT_H };

		int m_saveNoticeTimer = 0; // 保存完了メッセージの表示残りフレーム数
		bool m_showHelp = true;    // 操作説明の表示フラグ
		int m_mouseX = 0;
		int m_mouseY = 0;

		static bool IsMouseOverGraph(int mouseX, int mouseY) noexcept {
			return (mouseX >= kGraphX && mouseX <= kGraphX + kGraphW && mouseY >= kGraphY && mouseY <= kGraphY + kGraphH);
		}

		// グラフ上の操作更新（キー上下ドラッグ・ダブルクリック追加・フレームシーク）
		bool UpdateWaveformGraph(int mouseX, int mouseY, bool isLeftDown, bool isLeftPress,
			MorphList& animList, const MorphSlider& selectedSlider, float& currentFrame, float maxFrame) {
			++m_graphState.framesSinceLastClick;

			const float minVal = selectedSlider.GetMinVal();
			const float maxVal = selectedSlider.GetMaxVal();
			const float startF = currentFrame - kGraphHalfRangeF;
			const float endF = currentFrame + kGraphHalfRangeF;

			auto valToY = [&](float val) -> int {
				float t = std::clamp((val - minVal) / (maxVal - minVal), 0.0f, 1.0f);
				return kGraphY + kGraphH - static_cast<int>(t * kGraphH);
				};
			auto yToVal = [&](int y) -> float {
				float t = std::clamp(static_cast<float>((kGraphY + kGraphH) - y) / static_cast<float>(kGraphH), 0.0f, 1.0f);
				float v = minVal + (maxVal - minVal) * t;
				return std::round(v * 100.f) / 100.f;
				};
			auto frameToX = [&](float f) -> int {
				float t = (f - startF) / (endF - startF);
				return kGraphX + static_cast<int>(t * kGraphW);
				};

			auto* track = animList.GetOrCreate(selectedSlider.GetTrackName());
			if (track->targetId == -1) {
				try {
					std::size_t pos = 0;
					int value = std::stoi(track->name, &pos);
					if (pos == track->name.length()) track->targetId = value;
				}
				catch (...) {}
			}

			if (isLeftPress && IsMouseOverGraph(mouseX, mouseY)) {
				bool isDoubleClick = (m_graphState.framesSinceLastClick <= 20 &&
					std::abs(mouseX - m_graphState.lastClickX) <= 5 &&
					std::abs(mouseY - m_graphState.lastClickY) <= 5);
				m_graphState.framesSinceLastClick = 0;
				m_graphState.lastClickX = mouseX;
				m_graphState.lastClickY = mouseY;

				// 1. 既存のキー打点にヒットするか判定
				const MorphKey* hitKey = nullptr;
				int minDistSq = 8 * 8;
				for (const auto& key : track->keys) {
					float kf = static_cast<float>(key.GetFrameNo());
					if (kf < startF || kf > endF) continue;
					int dx = mouseX - frameToX(kf);
					int dy = mouseY - valToY(key.GetWeight());
					int distSq = dx * dx + dy * dy;
					if (distSq <= minDistSq) {
						minDistSq = distSq;
						hitKey = &key;
					}
				}
				if (hitKey) {
					m_undoHistory.PushSnapshot(animList);
					m_graphState.mode = WaveformGraphState::DragMode::DragKey;
					m_graphState.draggingKeyFrame = hitKey->GetFrameNo();
					currentFrame = static_cast<float>(hitKey->GetFrameNo());
				}
				else if (isDoubleClick) {
					// 2. ダブルクリックで新規キーを追加して即ドラッグ編集可能に
					m_undoHistory.PushSnapshot(animList);
					float ratioX = std::clamp(static_cast<float>(mouseX - kGraphX) / static_cast<float>(kGraphW), 0.0f, 1.0f);
					float clickedF = std::clamp(std::round(startF + (endF - startF) * ratioX), 0.0f, maxFrame);
					uint32_t newFrameNo = static_cast<uint32_t>(clickedF);
					float newVal = yToVal(mouseY);

					auto it = std::find_if(track->keys.begin(), track->keys.end(), [newFrameNo](const MorphKey& k) {
						return k.GetFrameNo() == newFrameNo;
						});
					if (it != track->keys.end()) {
						it->weight = newVal;
					}
					else {
						MorphKey key{};
						key.frameNo = newFrameNo;
						key.weight = newVal;
						track->keys.push_back(key);
						track->Sort();
					}

					currentFrame = clickedF;
					m_graphState.mode = WaveformGraphState::DragMode::DragKey;
					m_graphState.draggingKeyFrame = newFrameNo;
				}
				else {
					// 3. シングルクリックでフレームシーク
					m_graphState.mode = WaveformGraphState::DragMode::Seek;
					m_graphState.dragStartFrame = currentFrame;
				}
			}

			if (!isLeftDown) {
				m_graphState.mode = WaveformGraphState::DragMode::None;
			}

			if (m_graphState.mode == WaveformGraphState::DragMode::DragKey) {
				float newVal = yToVal(mouseY);
				auto it = std::find_if(track->keys.begin(), track->keys.end(), [&](const MorphKey& k) {
					return k.GetFrameNo() == m_graphState.draggingKeyFrame;
					});
				if (it != track->keys.end()) {
					it->weight = newVal;
				}
			}
			else if (m_graphState.mode == WaveformGraphState::DragMode::Seek) {
				float ratio = std::clamp(static_cast<float>(mouseX - kGraphX) / static_cast<float>(kGraphW), 0.0f, 1.0f);
				float sF = m_graphState.dragStartFrame - kGraphHalfRangeF;
				float eF = m_graphState.dragStartFrame + kGraphHalfRangeF;
				currentFrame = std::clamp(std::round(sF + (eF - sF) * ratio), 0.0f, maxFrame);
			}

			return m_graphState.mode != WaveformGraphState::DragMode::None;
		}

		// 選択中スライダーの前後60F波形グラフを画面左下に描画
		void DrawWaveformGraph(const MorphList& animList, const MorphSlider& selectedSlider, float currentFrame) const {
			const float minVal = selectedSlider.GetMinVal();
			const float maxVal = selectedSlider.GetMaxVal();
			const float startF = currentFrame - kGraphHalfRangeF;
			const float endF = currentFrame + kGraphHalfRangeF;

			DxLib::DrawBox(kGraphX, kGraphY, kGraphX + kGraphW, kGraphY + kGraphH, GetColor(10, 12, 16), TRUE);

			auto valToY = [&](float val) -> int {
				float t = std::clamp((val - minVal) / (maxVal - minVal), 0.0f, 1.0f);
				return kGraphY + kGraphH - static_cast<int>(t * kGraphH);
				};
			auto frameToX = [&](float f) -> int {
				float t = (f - startF) / (endF - startF);
				return kGraphX + static_cast<int>(t * kGraphW);
				};

			// グリッド線
			int firstGridF = static_cast<int>(std::ceil(startF / 10.0f)) * 10;
			for (int gf = firstGridF; gf <= static_cast<int>(endF); gf += 10) {
				if (gf < 0) continue;
				int gx = frameToX(static_cast<float>(gf));
				unsigned int gridColor = (gf % 30 == 0) ? GetColor(75, 80, 95) : GetColor(40, 44, 52);
				DxLib::DrawLine(gx, kGraphY, gx, kGraphY + kGraphH, gridColor);
			}
			if (minVal < -0.5f) {
				int yNegHalf = valToY(-0.5f);
				DxLib::DrawLine(kGraphX, yNegHalf, kGraphX + kGraphW, yNegHalf, GetColor(45, 50, 60));
			}
			if (maxVal > 0.5f) {
				int yPosHalf = valToY(0.5f);
				DxLib::DrawLine(kGraphX, yPosHalf, kGraphX + kGraphW, yPosHalf, GetColor(45, 50, 60));
			}
			int zeroY = valToY(0.0f);
			DxLib::DrawLine(kGraphX, zeroY, kGraphX + kGraphW, zeroY, GetColor(140, 145, 160));

			// 中央（現在フレーム）縦カーソル線
			int centerX = kGraphX + kGraphW / 2;
			DxLib::DrawLine(centerX, kGraphY, centerX, kGraphY + kGraphH, GetColor(255, 0, 0));

			// 補間波形とキー打点の描画
			const AnimTrack<MorphKey>* targetTrack = nullptr;
			for (const auto& track : animList.GetList()) {
				if (track.name == selectedSlider.GetTrackName()) {
					targetTrack = &track;
					break;
				}
			}

			if (targetTrack && !targetTrack->keys.empty()) {
				int prevPx = kGraphX;
				int prevPy = valToY(targetTrack->Evaluate(std::max(0.0f, startF)).GetWeight());
				for (int dx = 1; dx <= kGraphW; ++dx) {
					float sampleF = startF + (endF - startF) * (static_cast<float>(dx) / static_cast<float>(kGraphW));
					float val = (sampleF < 0.0f) ? 0.0f : targetTrack->Evaluate(sampleF).GetWeight();
					int px = kGraphX + dx;
					int py = valToY(val);
					DxLib::DrawLine(prevPx, prevPy, px, py, GetColor(0, 255, 255));
					prevPx = px;
					prevPy = py;
				}

				const uint32_t nowFrameNo = static_cast<uint32_t>(currentFrame);
				for (const auto& key : targetTrack->keys) {
					float kf = static_cast<float>(key.GetFrameNo());
					if (kf < startF || kf > endF) continue;

					int kx = frameToX(kf);
					int ky = valToY(key.GetWeight());
					bool isNowKey = (key.GetFrameNo() == nowFrameNo);
					bool isDraggingThis = (m_graphState.mode == WaveformGraphState::DragMode::DragKey && m_graphState.draggingKeyFrame == key.GetFrameNo());
					bool isHoveredKey = (std::abs(m_mouseX - kx) <= 7 && std::abs(m_mouseY - ky) <= 7);

					if (isDraggingThis || isHoveredKey) {
						DxLib::DrawBox(kx - 5, ky - 5, kx + 6, ky + 6, GetColor(255, 0, 255), TRUE);
						DxLib::DrawBox(kx - 5, ky - 5, kx + 6, ky + 6, GetColor(255, 255, 255), FALSE);
					}
					else if (isNowKey) {
						DxLib::DrawBox(kx - 4, ky - 4, kx + 5, ky + 5, GetColor(255, 0, 0), TRUE);
						DxLib::DrawLine(kx - 3, ky - 3, kx + 4, ky + 4, GetColor(255, 255, 255));
						DxLib::DrawLine(kx + 3, ky - 3, kx - 4, ky + 4, GetColor(255, 255, 255));
					}
					else {
						DxLib::DrawBox(kx - 3, ky - 3, kx + 4, ky + 4, GetColor(255, 255, 0), TRUE);
					}
				}
			}

			DxLib::DrawBox(kGraphX, kGraphY, kGraphX + kGraphW, kGraphY + kGraphH, GetColor(0, 255, 0), FALSE);
			DxLib::DrawFormatStringToHandle(kGraphX, kGraphY + kGraphH + 6, GetColor(0, 255, 0), m_fontHandle,
				"[%s] %dF ~ %dF (DblClick: Add / DragKey: Edit / Del: Remove)", selectedSlider.GetLabel().c_str(),
				static_cast<int>(std::max(0.0f, startF)), static_cast<int>(endF));
		}

		// 左上のステータス・操作説明UIを描画
		void DrawStatusAndHelp(float currentFrame, int totalFrames) const {
			DxLib::DrawFormatStringToHandle(0, 0, GetColor(255, 255, 255), m_fontHandle, "%5.2f fps", DxLib::GetFPS());
			DxLib::DrawFormatStringToHandle(0, 18, GetColor(255, 255, 255), m_fontHandle, "%d/%d frame(%5.2f s)",
				static_cast<int>(currentFrame), totalFrames, currentFrame / 30.f);

			if (m_saveNoticeTimer > 0) {
				DxLib::DrawFormatStringToHandle(0, 36, GetColor(100, 255, 140), m_fontHandle, "Saved! (data/anim.dat, data/motion.dat)");
			}

			if (m_showHelp) {
				constexpr std::array<const char*, 9> kHelpLines = {
					"[H] 操作説明 表示/非表示",
					"[Space] 再生 / 一時停止",
					"[A / D] 1F戻る / 進む (長押し連続)",
					"[B] 先頭(0F)へリセット",
					"[右ドラッグ] カメラ回転",
					"[左ドラッグ] スライダー値変更",
					"[右クリック] グラフ表示切替 (背景で解除)",
					"[グラフ] クリック:シーク / 点ドラッグ:編集 / DblClick:追加",
					"[Del] キー削除  [Ctrl+Z] 元に戻す  [Ctrl+S] 保存",
				};

				constexpr int kHelpX = 6;
				constexpr int kHelpY = 58;
				constexpr int kLineH = 18;
				constexpr int kBoxW = 430;
				const int boxH = static_cast<int>(kHelpLines.size()) * kLineH + 8;

				DxLib::SetDrawBlendMode(DX_BLENDMODE_ALPHA, 160);
				DxLib::DrawBox(kHelpX, kHelpY, kHelpX + kBoxW, kHelpY + boxH, GetColor(15, 18, 24), TRUE);
				DxLib::SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
				DxLib::DrawBox(kHelpX, kHelpY, kHelpX + kBoxW, kHelpY + boxH, GetColor(90, 100, 115), FALSE);

				for (size_t i = 0; i < kHelpLines.size(); ++i) {
					DxLib::DrawStringToHandle(kHelpX + 6, kHelpY + 4 + static_cast<int>(i) * kLineH,
						kHelpLines[i], GetColor(225, 230, 240), m_fontHandle);
				}
			}
			else {
				DxLib::DrawStringToHandle(6, 58, "[H] 操作説明を表示", GetColor(180, 185, 195), m_fontHandle);
			}
		}

	public:
		struct UpdateResult {
			bool rightClickedOnUi = false; // UI上で右クリックが消費されたか（カメラ回転の抑止判定用）
			bool stopPlayback = false;     // UI操作やUndoにより再生を一時停止すべきか
		};

		void Init() {
			m_fontHandle = DxLib::CreateFontToHandle("MSゴシック", 16, 10, DX_FONTTYPE_EDGE);

			constexpr int kSliderW = 175;
			constexpr int kSliderCol2X = kWindowWidth - kSliderW - 10; // 右列（指10本）
			constexpr int kSliderCol1X = kSliderCol2X - kSliderW - 10; // 左列（銃・弾薬）

			m_sliders = {
				// 左列：銃・弾薬ウェイト（0.0 〜 1.0）
				MorphSlider("Sling",    "Sling",    kSliderCol1X, 20,  kSliderW),
				MorphSlider("RightGun", "RightGun", kSliderCol1X, 42,  kSliderW),
				MorphSlider("LeftGun",  "LeftGun",  kSliderCol1X, 64,  kSliderW),

				MorphSlider("Ammo0_0",  "Ammo0_0",  kSliderCol1X, 96,  kSliderW),
				MorphSlider("Ammo0_1",  "Ammo0_1",  kSliderCol1X, 118, kSliderW),
				MorphSlider("Ammo0_2",  "Ammo0_2",  kSliderCol1X, 140, kSliderW),

				MorphSlider("Ammo1_0",  "Ammo1_0",  kSliderCol1X, 172, kSliderW),
				MorphSlider("Ammo1_1",  "Ammo1_1",  kSliderCol1X, 194, kSliderW),

				MorphSlider("Ammo2_0",  "Ammo2_0",  kSliderCol1X, 226, kSliderW),
				MorphSlider("Ammo2_1",  "Ammo2_1",  kSliderCol1X, 248, kSliderW),

				MorphSlider("Ammo3_0",  "Ammo3_0",  kSliderCol1X, 280, kSliderW),
				MorphSlider("Ammo3_1",  "Ammo3_1",  kSliderCol1X, 302, kSliderW),

				// 右列：左右10本の指モーフ（-1.0 〜 1.0、番号は kFingerList に準拠）
				MorphSlider("R_Thumb",  "14", kSliderCol2X, 20,  kSliderW, 18, -1.0f, 1.0f),
				MorphSlider("R_Index",  "15", kSliderCol2X, 42,  kSliderW, 18, -1.0f, 1.0f),
				MorphSlider("R_Middle", "16", kSliderCol2X, 64,  kSliderW, 18, -1.0f, 1.0f),
				MorphSlider("R_Ring",   "17", kSliderCol2X, 86,  kSliderW, 18, -1.0f, 1.0f),
				MorphSlider("R_Little", "18", kSliderCol2X, 108, kSliderW, 18, -1.0f, 1.0f),

				MorphSlider("L_Thumb",  "19", kSliderCol2X, 140, kSliderW, 18, -1.0f, 1.0f),
				MorphSlider("L_Index",  "20", kSliderCol2X, 162, kSliderW, 18, -1.0f, 1.0f),
				MorphSlider("L_Middle", "21", kSliderCol2X, 184, kSliderW, 18, -1.0f, 1.0f),
				MorphSlider("L_Ring",   "22", kSliderCol2X, 206, kSliderW, 18, -1.0f, 1.0f),
				MorphSlider("L_Little", "23", kSliderCol2X, 228, kSliderW, 18, -1.0f, 1.0f),
			};
		}

		~MorphEditorUI() {
			if (m_fontHandle != -1) {
				DxLib::DeleteFontToHandle(m_fontHandle);
			}
		}

		UpdateResult Update(int mouseX, int mouseY, bool isLeftDown, bool isLeftPress, bool isRightPress,
			Chara& chara, float& currentFrame) {
			UpdateResult result{};
			m_mouseX = mouseX;
			m_mouseY = mouseY;

			const uint32_t frameNo = static_cast<uint32_t>(currentFrame);
			const float maxFrame = static_cast<float>(chara.GetAnimTotalTime());

			// 1. スライダー更新
			for (auto& slider : m_sliders) {
				if (isRightPress && slider.IsHovered(mouseX, mouseY)) {
					result.rightClickedOnUi = true;
				}
				if (slider.Update(mouseX, mouseY, isLeftDown, isLeftPress, isRightPress,
					chara.m_animList, frameNo, m_selectedTrackName, m_undoHistory)) {
					result.stopPlayback = true;
				}
			}

			// 2. 選択中トラックの波形グラフ更新
			if (!m_selectedTrackName.empty()) {
				if (isRightPress && IsMouseOverGraph(mouseX, mouseY)) {
					result.rightClickedOnUi = true;
				}
				for (const auto& slider : m_sliders) {
					if (slider.GetTrackName() == m_selectedTrackName) {
						if (UpdateWaveformGraph(mouseX, mouseY, isLeftDown, isLeftPress,
							chara.m_animList, slider, currentFrame, maxFrame)) {
							result.stopPlayback = true;
						}
						break;
					}
				}
			}
			else {
				m_graphState.mode = WaveformGraphState::DragMode::None;
			}

			// スライダー・グラフ以外の場所を右クリックしたら選択解除
			if (isRightPress && !result.rightClickedOnUi) {
				m_selectedTrackName.clear();
			}

			// 3. キーボードショートカット（Del / Ctrl+Z / Ctrl+S / H）
			m_keyDelete.Update();
			if (m_keyDelete.Press() && !m_selectedTrackName.empty()) {
				auto* track = chara.m_animList.GetOrCreate(m_selectedTrackName);
				auto it = std::find_if(track->keys.begin(), track->keys.end(), [frameNo](const MorphKey& k) {
					return k.GetFrameNo() == frameNo;
					});
				if (it != track->keys.end()) {
					m_undoHistory.PushSnapshot(chara.m_animList);
					track->keys.erase(it);
				}
			}

			bool isCtrlDown = (DxLib::CheckHitKey(KEY_INPUT_LCONTROL) != 0 || DxLib::CheckHitKey(KEY_INPUT_RCONTROL) != 0);

			m_keyZ.Update();
			if (isCtrlDown && m_keyZ.Press()) {
				if (m_undoHistory.Undo(chara.m_animList)) {
					result.stopPlayback = true;
				}
			}

			m_keyS.Update();
			if (isCtrlDown && m_keyS.Press()) {
				chara.m_animList.Save("data/anim.dat");
				chara.m_motionList.Save("data/motion.dat");
				m_saveNoticeTimer = 120;
			}

			m_keyH.Update();
			if (m_keyH.Press()) {
				m_showHelp = !m_showHelp;
			}

			if (m_saveNoticeTimer > 0) {
				--m_saveNoticeTimer;
			}

			return result;
		}

		void Draw(const Chara& chara, float currentFrame) const {
			for (const auto& slider : m_sliders) {
				bool isSelected = (!m_selectedTrackName.empty() && slider.GetTrackName() == m_selectedTrackName);
				slider.Draw(m_fontHandle, chara.m_animList, currentFrame, isSelected);
				if (isSelected) {
					DrawWaveformGraph(chara.m_animList, slider, currentFrame);
				}
			}
			DrawStatusAndHelp(currentFrame, chara.GetAnimTotalTime());
		}
	};
}
