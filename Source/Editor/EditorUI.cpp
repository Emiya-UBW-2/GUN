#include "EditorUI.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <utility>
#include <shlobj.h>
#include "DxLib.h"
#include "Editor.hpp"

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")

namespace {
	int CALLBACK BrowseFolderCallback(HWND hwnd, UINT uMsg, LPARAM /*lParam*/, LPARAM lpData) {
		if (uMsg == BFFM_INITIALIZED && lpData != 0) {
			SendMessageA(hwnd, BFFM_SETSELECTIONA, TRUE, lpData);
		}
		return 0;
	}
}

// ============================================================================
// MorphUndoHistory
// ============================================================================
void MorphUndoHistory::PushSnapshot(const MorphList& animList) {
	if (m_snapshots.size() >= kMaxHistory) {
		m_snapshots.erase(m_snapshots.begin());
	}
	m_snapshots.push_back(animList.m_tracks);
}

bool MorphUndoHistory::Undo(MorphList& animList) {
	if (m_snapshots.empty()) return false;
	animList.m_tracks = std::move(m_snapshots.back());
	m_snapshots.pop_back();
	return true;
}

// ============================================================================
// MotionUndoHistory
// ============================================================================
void MotionUndoHistory::PushSnapshot(const MotionList& motionList) {
	if (m_snapshots.size() >= kMaxHistory) {
		m_snapshots.erase(m_snapshots.begin());
	}
	m_snapshots.push_back(motionList.m_tracks);
}

bool MotionUndoHistory::Undo(MotionList& motionList) {
	if (m_snapshots.empty()) return false;
	motionList.m_tracks = std::move(m_snapshots.back());
	m_snapshots.pop_back();
	return true;
}

// ============================================================================
// MorphSlider
// ============================================================================
MorphSlider::MorphSlider(std::string label, std::string trackName, int x, int y, int w, int h, float minVal, float maxVal)
	: m_label(std::move(label)), m_trackName(std::move(trackName)), m_x(x), m_y(y), m_w(w), m_h(h), m_minVal(minVal), m_maxVal(maxVal) {
}

bool MorphSlider::IsHovered() const noexcept {
	return (Util::KeyParam::Instance()->GetMouseX() >= m_x && Util::KeyParam::Instance()->GetMouseX() <= m_x + m_w && Util::KeyParam::Instance()->GetMouseY() >= m_y && Util::KeyParam::Instance()->GetMouseY() <= m_y + m_h);
}

bool MorphSlider::Update(
	MorphList& animList, uint32_t frameNo, std::string& selectedTrackName, MorphUndoHistory& undoHistory) {
	m_isHovered = IsHovered();

	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Cancel) && m_isHovered) {
		selectedTrackName = (selectedTrackName == m_trackName) ? "" : m_trackName;
	}

	const int delBtnX1 = m_x + m_w - 12;
	bool hoveredDelete = (Util::KeyParam::Instance()->GetMouseX() >= delBtnX1 && Util::KeyParam::Instance()->GetMouseX() <= m_x + m_w && Util::KeyParam::Instance()->GetMouseY() >= m_y && Util::KeyParam::Instance()->GetMouseY() <= m_y + m_h);

	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Diside) && m_isHovered) {
		auto* track = animList.GetOrCreate(m_trackName);
		auto it = std::find_if(track->keys.begin(), track->keys.end(), [frameNo](const MorphKey& k) {
			return k.GetFrameNo() == frameNo;
			});

		undoHistory.PushSnapshot(animList);

		if (it != track->keys.end() && hoveredDelete) {
			track->keys.erase(it);
			return false;
		}
		m_isDragging = true;
	}
	if (!Util::KeyParam::Instance()->GetMenuKeyPress(Util::EnumMenu::Diside)) {
		m_isDragging = false;
	}

	if (m_isDragging) {
		float ratio = std::clamp(static_cast<float>(Util::KeyParam::Instance()->GetMouseX() - m_x) / static_cast<float>(m_w), 0.0f, 1.0f);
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

void MorphSlider::Draw(int fontHandle, const MorphList& animList, float currentFrame, bool isSelected) const {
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

	DxLib::DrawBox(m_x, m_y, m_x + m_w, m_y + m_h, DxLib::GetColor(15, 15, 20), TRUE);

	float clampedVal = std::clamp(currentVal, m_minVal, m_maxVal);
	if (m_minVal < 0.0f && m_maxVal > 0.0f) {
		float zeroRatio = (0.0f - m_minVal) / (m_maxVal - m_minVal);
		float valRatio = (clampedVal - m_minVal) / (m_maxVal - m_minVal);
		int zeroX = m_x + static_cast<int>(m_w * zeroRatio);
		int valX = m_x + static_cast<int>(m_w * valRatio);

		unsigned int barColor = m_isDragging ? DxLib::GetColor(255, 140, 0)
			: (clampedVal >= 0.0f ? DxLib::GetColor(0, 180, 255) : DxLib::GetColor(255, 0, 140));
		DxLib::DrawBox(std::min(zeroX, valX), m_y, std::max(zeroX, valX), m_y + m_h, barColor, TRUE);
		DxLib::DrawLine(zeroX, m_y, zeroX, m_y + m_h, DxLib::GetColor(255, 255, 255));
	}
	else {
		float ratio = (clampedVal - m_minVal) / (m_maxVal - m_minVal);
		int fillW = static_cast<int>(m_w * ratio);
		unsigned int barColor = m_isDragging ? DxLib::GetColor(255, 140, 0) : DxLib::GetColor(0, 220, 80);
		DxLib::DrawBox(m_x, m_y, m_x + fillW, m_y + m_h, barColor, TRUE);
	}

	if (isSelected) {
		DxLib::DrawBox(m_x - 1, m_y - 1, m_x + m_w + 1, m_y + m_h + 1, DxLib::GetColor(0, 255, 0), FALSE);
		DxLib::DrawBox(m_x, m_y, m_x + m_w, m_y + m_h, DxLib::GetColor(0, 255, 0), FALSE);
	}
	else {
		unsigned int borderColor = hasKey ? DxLib::GetColor(255, 255, 0) : DxLib::GetColor(200, 200, 200);
		DxLib::DrawBox(m_x, m_y, m_x + m_w, m_y + m_h, borderColor, FALSE);
	}

	if (hasKey) {
		bool canDelete = (m_isHovered || isSelected);
		int cx = m_x + m_w - 8;
		int cy = m_y + m_h / 2;
		unsigned int markerColor = canDelete ? DxLib::GetColor(255, 0, 0) : DxLib::GetColor(255, 255, 0);

		DxLib::DrawBox(cx - 5, cy - 5, cx + 6, cy + 6, markerColor, TRUE);
		if (canDelete) {
			DxLib::DrawLine(cx - 3, cy - 3, cx + 4, cy + 4, DxLib::GetColor(255, 255, 255));
			DxLib::DrawLine(cx + 3, cy - 3, cx - 4, cy + 4, DxLib::GetColor(255, 255, 255));
		}
	}

	DxLib::DrawFormatStringToHandle(m_x + 4, m_y + 1, DxLib::GetColor(255, 255, 255), fontHandle, "%s: %.2f", m_label.c_str(), currentVal);
}

// ============================================================================
// MorphEditorUI
// ============================================================================
MorphEditorUI::~MorphEditorUI() {
	if (m_fontHandle != -1) {
		DxLib::DeleteFontToHandle(m_fontHandle);
	}
}

void MorphEditorUI::Init() {
	m_fontHandle = DxLib::CreateFontToHandle("MSゴシック", 12, 10, DX_FONTTYPE_EDGE);

	constexpr int kSliderW = 175;
	constexpr int kSliderCol2X = kWindowWidth - kSliderW - 10;
	constexpr int kSliderCol1X = kSliderCol2X - kSliderW - 10;

	m_sliders = {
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

bool MorphEditorUI::IsMouseOverGraph() noexcept {
	return (Util::KeyParam::Instance()->GetMouseX() >= kGraphX && Util::KeyParam::Instance()->GetMouseX() <= kGraphX + kGraphW && Util::KeyParam::Instance()->GetMouseY() >= kGraphY && Util::KeyParam::Instance()->GetMouseY() <= kGraphY + kGraphH);
}

bool MorphEditorUI::IsMouseOverTimeline() noexcept {
	return (Util::KeyParam::Instance()->GetMouseX() >= kTimelineX - 8 && Util::KeyParam::Instance()->GetMouseX() <= kTimelineX + kTimelineW + 8 &&
		Util::KeyParam::Instance()->GetMouseY() >= kTimelineY - 8 && Util::KeyParam::Instance()->GetMouseY() <= kTimelineY + kTimelineH + 8);
}

bool MorphEditorUI::IsMouseOverExportBtn() noexcept {
	return (Util::KeyParam::Instance()->GetMouseX() >= kExportBtnX && Util::KeyParam::Instance()->GetMouseX() <= kExportBtnX + kExportBtnW &&
		Util::KeyParam::Instance()->GetMouseY() >= kExportBtnY && Util::KeyParam::Instance()->GetMouseY() <= kExportBtnY + kExportBtnH);
}

bool MorphEditorUI::SelectFolderDialog(std::string& outPath, const std::string& initialDir) {
	std::string absInitialDir;
	if (!initialDir.empty()) {
		std::error_code ec;
		auto p = std::filesystem::weakly_canonical(initialDir, ec);
		if (!ec) {
			if (!std::filesystem::exists(p, ec) && p.has_parent_path()) {
				p = p.parent_path();
			}
			absInitialDir = p.string();
		}
	}

	BROWSEINFOA bi{};
	bi.hwndOwner = DxLib::GetMainWindowHandle();
	bi.lpszTitle = "切り出しデータの保存先フォルダを選択してください";
	bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_USENEWUI;
	if (!absInitialDir.empty()) {
		bi.lpfn = BrowseFolderCallback;
		bi.lParam = reinterpret_cast<LPARAM>(absInitialDir.c_str());
	}

	LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
	if (!pidl) return false;

	char path[MAX_PATH]{};
	bool ok = (SHGetPathFromIDListA(pidl, path) != FALSE);
	CoTaskMemFree(pidl);

	if (ok) {
		outPath = path;
	}
	return ok;
}
Util::Matrix4x4 MorphEditorUI::GetMotionPointParentWorldMat(const CharaMotion& charaMotion, const Chara& chara, const AnimTrack<MotionKey>& track, float currentFrame) noexcept {
	const int targetId = track.GetTargetId();
	if (targetId >= 0 && targetId < int(CharaBone::Max)) {
		const auto bone = CharaBone(targetId);
		const int boneId = chara.GetBoneInfo(bone).boneId;
		if (boneId != -1) {
			const int parentFrame = chara.model.GetFrameParent(boneId);
			if (parentFrame != -1) {
				return chara.model.GetFrameLocalWorldMatrix(parentFrame);
			}
		}
		return chara.model.GetMatrix();
	}

	// GunBaseMat は UpperBody 基準
	if (track.name == "GunBaseMat") {
		return chara.GetBoneWorldMat(CharaBone::UpperBody);
	}
	// RIGHTARM / LEFTARM は GunBaseMat の子
	if (track.name == "RIGHTARM" || track.name == "LEFTARM") {
		const Util::Matrix4x4 gunBaseMat = charaMotion.m_motionList.GetNow("GunBaseMat", currentFrame).GetLocalMatrix() * chara.GetBoneWorldMat(CharaBone::UpperBody);
		return gunBaseMat;
	}
	// AmmoMat* は銃本体基準
	if (track.name.rfind("AmmoMat", 0) == 0) {
		return chara.GetGun().model.GetMatrix();
	}
	return chara.model.GetMatrix();
}

Util::VECTOR3D MorphEditorUI::CalcMotionPointWorldPos(const CharaMotion& charaMotion, const Chara& chara, const AnimTrack<MotionKey>& track, float currentFrame) noexcept {
	const int targetId = track.GetTargetId();
	if (targetId >= 0 && targetId < int(CharaBone::Max)) {
		return chara.GetBoneWorldMat(CharaBone(targetId)).pos();
	}
	const Util::Matrix4x4 parentWorldMat = GetMotionPointParentWorldMat(charaMotion, chara, track, currentFrame);
	const Util::Matrix4x4 pointWorldMat = track.Evaluate(currentFrame).GetLocalMatrix() * parentWorldMat;
	return pointWorldMat.pos();
}

bool MorphEditorUI::UpdateMotionPoint(CharaMotion& charaMotion, const Chara& chara,
	float& currentFrame, float maxFrame, bool& rightClickedOnUi) {
	++m_motionPointState.framesSinceLastClick;
	if (m_motionPointState.wheelUndoTimer > 0) {
		--m_motionPointState.wheelUndoTimer;
	}
	m_motionPointState.hoveredTrackName.clear();

	const float mouseX = static_cast<float>(Util::KeyParam::Instance()->GetMouseX());
	const float mouseY = static_cast<float>(Util::KeyParam::Instance()->GetMouseY());

	// 1. Draw() で確定したスクリーン座標キャッシュから最も近い点を探索
	float bestDistSq = 16.0f * 16.0f;
	float bestScreenZ = 1.0f;
	MotionPointState::ScreenPointCache hoveredCache{};

	for (const auto& sp : m_motionPointState.screenPoints) {
		const float dx = mouseX - sp.screenX;
		const float dy = mouseY - sp.screenY;
		const float distSq = dx * dx + dy * dy;

		if (distSq <= bestDistSq && (m_motionPointState.hoveredTrackName.empty() || sp.screenZ <= bestScreenZ)) {
			bestDistSq = distSq;
			bestScreenZ = sp.screenZ;
			m_motionPointState.hoveredTrackName = sp.trackName;
			hoveredCache = sp;
		}
	}

	// 2. 右クリックで選択トグル＆左下グラフ表示
	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Cancel) && !m_motionPointState.hoveredTrackName.empty()) {
		if (m_motionPointState.selectedTrackName == m_motionPointState.hoveredTrackName) {
			m_motionPointState.selectedTrackName.clear();
		}
		else {
			m_motionPointState.selectedTrackName = m_motionPointState.hoveredTrackName;
			m_selectedTrackName.clear();
		}
		rightClickedOnUi = true;
	}

	// 3. 左クリック開始でスクリーン平行ドラッグ開始
	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Diside) && !m_motionPointState.hoveredTrackName.empty()) {
		auto* track = charaMotion.m_motionList.GetOrCreate(m_motionPointState.hoveredTrackName);
		if (track) {
			m_motionUndoHistory.PushSnapshot(charaMotion.m_motionList);
			m_motionPointState.selectedTrackName = track->name;
			m_selectedTrackName.clear();
			m_motionPointState.isDragging = true;
			m_motionPointState.worldPerPixelX = m_motionPointState.cachedWorldPerPixelX;
			m_motionPointState.worldPerPixelY = m_motionPointState.cachedWorldPerPixelY;
		}
	}

	if (!Util::KeyParam::Instance()->GetMenuKeyPress(Util::EnumMenu::Diside)) {
		m_motionPointState.isDragging = false;
	}

	// 4. ドラッグ中は GetMouseMoveX / GetMouseMoveY でスクリーン平面に平行移動
	if (m_motionPointState.isDragging && !m_motionPointState.selectedTrackName.empty()) {
		const float moveX = float(Util::KeyParam::Instance()->GetMouseMoveX());
		const float moveY = float(Util::KeyParam::Instance()->GetMouseMoveY());

		if (moveX != 0.0f || moveY != 0.0f) {
			auto* track = charaMotion.m_motionList.GetOrCreate(m_motionPointState.selectedTrackName);
			if (track) {
				const Util::Matrix4x4 parentWorldMat = GetMotionPointParentWorldMat(charaMotion, chara, *track, currentFrame);
				const Util::VECTOR3D worldDelta =
					m_motionPointState.worldPerPixelX * moveX +
					m_motionPointState.worldPerPixelY * moveY;

				const Util::Matrix4x4 parentRotInv = parentWorldMat.rotation().inverse();
				const Util::VECTOR3D localDelta = Util::Matrix4x4::Vtrans(worldDelta, parentRotInv);

				Util::Matrix4x4 updatedLocalMat = track->Evaluate(currentFrame).GetLocalMatrix();
				const Util::VECTOR3D newLocalPos = updatedLocalMat.pos() + localDelta;
				updatedLocalMat = updatedLocalMat.rotation() * Util::Matrix4x4::Mtrans(newLocalPos);

				const uint32_t frameNo = uint32_t(currentFrame);
				auto it = std::find_if(track->keys.begin(), track->keys.end(), [frameNo](const MotionKey& k) {
					return k.GetFrameNo() == frameNo;
					});
				if (it != track->keys.end()) {
					it->localMatrix = updatedLocalMat;
				}
				else {
					MotionKey newKey{};
					newKey.frameNo = frameNo;
					newKey.localMatrix = updatedLocalMat;
					newKey.interpolation = kDefaultVmdInterpolation;
					track->keys.push_back(newKey);
					track->Sort();
				}
			}
		}
		return true;
	}

	// 5. 選択中トラックをマウスホイールで5度単位回転（X/Y/Zキー押下時は各ローカル軸、未押下時は視線軸）
	if (!m_motionPointState.selectedTrackName.empty()) {
		const int wheelRot = DxLib::GetMouseWheelRotVol();
		if (wheelRot != 0) {
			auto* track = charaMotion.m_motionList.GetOrCreate(m_motionPointState.selectedTrackName);
			if (track) {
				const uint32_t frameNo = uint32_t(currentFrame);
				const bool isSameWheelSession = (m_motionPointState.wheelUndoTimer > 0 &&
					m_motionPointState.wheelUndoTrackName == track->name &&
					m_motionPointState.wheelUndoFrameNo == frameNo);

				if (!isSameWheelSession) {
					m_motionUndoHistory.PushSnapshot(charaMotion.m_motionList);
				}
				m_motionPointState.wheelUndoTimer = 60;
				m_motionPointState.wheelUndoTrackName = track->name;
				m_motionPointState.wheelUndoFrameNo = frameNo;

				Util::VECTOR3D rotAxis = m_motionPointState.cachedLocalViewAxis;
				if (Util::KeyParam::Instance()->GetKeyPress(Util::EnumInput::Key_X, true)) {
					rotAxis = Util::VECTOR3D::right();
				}
				else if (Util::KeyParam::Instance()->GetKeyPress(Util::EnumInput::Key_Y, true)) {
					rotAxis = Util::VECTOR3D::up();
				}
				else if (Util::KeyParam::Instance()->GetKeyPress(Util::EnumInput::Key_Z, true)) {
					rotAxis = Util::VECTOR3D::forward();
				}

				const float rotRad = Util::deg2rad(5.0f * float(wheelRot));
				const Util::Matrix4x4 deltaRot = Util::Matrix4x4::RotAxis(rotAxis, rotRad);

				Util::Matrix4x4 updatedLocalMat = track->Evaluate(currentFrame).GetLocalMatrix();
				const Util::VECTOR3D localPos = updatedLocalMat.pos();
				updatedLocalMat = (updatedLocalMat.rotation() * deltaRot) * Util::Matrix4x4::Mtrans(localPos);

				auto it = std::find_if(track->keys.begin(), track->keys.end(), [frameNo](const MotionKey& k) {
					return k.GetFrameNo() == frameNo;
					});
				if (it != track->keys.end()) {
					it->localMatrix = updatedLocalMat;
				}
				else {
					MotionKey newKey{};
					newKey.frameNo = frameNo;
					newKey.localMatrix = updatedLocalMat;
					newKey.interpolation = kDefaultVmdInterpolation;
					track->keys.push_back(newKey);
					track->Sort();
				}
				return true;
			}
		}
	}

	return false;
}

void MorphEditorUI::DrawMotionPointAndGraph(const CharaMotion& charaMotion, const Chara& chara, float currentFrame) const {
	const uint32_t nowFrameNo = static_cast<uint32_t>(currentFrame);
	m_motionPointState.screenPoints.clear();

	// 1. 全トラックの3D編集点マーカーを描画しつつスクリーン座標をキャッシュ
	for (const auto& track : charaMotion.m_motionList.GetList()) {
		if (track.keys.empty()) continue;

		const Util::VECTOR3D worldPos = CalcMotionPointWorldPos(charaMotion, chara, track, currentFrame);
		const DxLib::VECTOR screenPos = DxLib::ConvWorldPosToScreenPos(worldPos.get());

		if (screenPos.z <= 0.0f || screenPos.z >= 1.0f) continue;

		m_motionPointState.screenPoints.push_back({
			track.name,
			screenPos.x,
			screenPos.y,
			screenPos.z,
			worldPos
			});

		const int sx = static_cast<int>(screenPos.x);
		const int sy = static_cast<int>(screenPos.y);
		const bool isSelected = (m_motionPointState.selectedTrackName == track.name);
		const bool isHovered = (m_motionPointState.hoveredTrackName == track.name);
		const bool hasKey = std::any_of(track.keys.begin(), track.keys.end(), [nowFrameNo](const MotionKey& k) {
			return k.GetFrameNo() == nowFrameNo;
			});

		unsigned int pointColor = DxLib::GetColor(0, 220, 255);
		if (isSelected && m_motionPointState.isDragging) {
			pointColor = DxLib::GetColor(255, 140, 0);
		}
		else if (isSelected) {
			pointColor = DxLib::GetColor(0, 255, 0);
		}
		else if (isHovered) {
			pointColor = DxLib::GetColor(255, 80, 220);
		}
		else if (hasKey) {
			pointColor = DxLib::GetColor(255, 230, 0);
		}

		const int radius = (isSelected || isHovered) ? 8 : 6;
		DxLib::DrawCircle(sx, sy, radius, pointColor, TRUE);
		DxLib::DrawCircle(sx, sy, radius, DxLib::GetColor(255, 255, 255), FALSE);

		// ホバー中または選択中の点はトラック名を表示
		if (isSelected || isHovered) {
			DxLib::DrawFormatStringToHandle(sx + 12, sy - 8, pointColor, m_fontHandle,
				"%s%s", track.name.c_str(), hasKey ? " [KEY]" : "");
		}
	}

	// 2. 右クリック選択中のトラックがあれば左下にキー打点フレームグラフを描画
	if (m_motionPointState.selectedTrackName.empty()) return;
	const auto* selectedTrack = charaMotion.m_motionList.Get(m_motionPointState.selectedTrackName);
	if (!selectedTrack) return;
	// 選択点の3D空間上にローカルX(赤)/Y(緑)/Z(青)軸を描画
	{
		const Util::VECTOR3D worldPos = CalcMotionPointWorldPos(charaMotion, chara, *selectedTrack, currentFrame);
		Util::Matrix4x4 worldRot = Util::Matrix4x4::identity();
		const int targetId = selectedTrack->GetTargetId();
		if (targetId >= 0 && targetId < int(CharaBone::Max)) {
			worldRot = chara.GetBoneWorldMat(CharaBone(targetId)).rotation();
		}
		else {
			const Util::Matrix4x4 parentWorldMat = GetMotionPointParentWorldMat(charaMotion, chara, *selectedTrack, currentFrame);
			worldRot = (selectedTrack->Evaluate(currentFrame).GetLocalMatrix() * parentWorldMat).rotation();
		}

		constexpr float kAxisLen = 3.0f;
		const Util::VECTOR3D axisX = worldPos + worldRot.xvec() * kAxisLen;
		const Util::VECTOR3D axisY = worldPos + worldRot.yvec() * kAxisLen;
		const Util::VECTOR3D axisZ = worldPos + worldRot.zvec() * kAxisLen;

		DxLib::DrawLine3D(worldPos.get(), axisX.get(), DxLib::GetColor(255, 40, 40)); // X軸: 赤
		DxLib::DrawLine3D(worldPos.get(), axisY.get(), DxLib::GetColor(40, 255, 40)); // Y軸: 緑
		DxLib::DrawLine3D(worldPos.get(), axisZ.get(), DxLib::GetColor(40, 140, 255)); // Z軸: 青
	}

	const float startF = currentFrame - kGraphHalfRangeF;
	const float endF = currentFrame + kGraphHalfRangeF;
	auto frameToX = [&](float f) -> int {
		const float t = (f - startF) / (endF - startF);
		return kGraphX + static_cast<int>(t * kGraphW);
		};
	DxLib::DrawBox(kGraphX, kGraphY, kGraphX + kGraphW, kGraphY + kGraphH, DxLib::GetColor(10, 12, 16), TRUE);
	// グリッド線（10F / 30F）
	const int firstGridF = static_cast<int>(std::ceil(startF / 10.0f)) * 10;
	for (int gf = firstGridF; gf <= static_cast<int>(endF); gf += 10) {
		if (gf < 0) continue;
		const int gx = frameToX(static_cast<float>(gf));
		const unsigned int gridColor = (gf % 30 == 0) ? DxLib::GetColor(75, 80, 95) : DxLib::GetColor(40, 44, 52);
		DxLib::DrawLine(gx, kGraphY, gx, kGraphY + kGraphH, gridColor);
		if (gf % 30 == 0) {
			DxLib::DrawFormatStringToHandle(gx + 2, kGraphY + kGraphH - 12, DxLib::GetColor(140, 150, 170), m_fontHandle, "%dF", gf);
		}
	}
	// 現在フレーム縦赤線
	const int centerX = kGraphX + kGraphW / 2;
	DxLib::DrawLine(centerX, kGraphY, centerX, kGraphY + kGraphH, DxLib::GetColor(255, 0, 0));
	// キー位置の推移線と打点フレーム番号を描画 //
	if (!selectedTrack->keys.empty()) {
		float maxMag = 0.01f;
		for (const auto& k : selectedTrack->keys) {
			maxMag = std::max(maxMag, k.GetLocalMatrix().pos().magnitude());
		}
		auto magToY = [&](float mag) -> int {
			const float t = std::clamp(mag / maxMag, 0.0f, 1.0f);
			return (kGraphY + kGraphH - 22) - static_cast<int>(t * (kGraphH - 44));
			};
		int prevPx = kGraphX;
		int prevPy = magToY(selectedTrack->Evaluate(std::max(0.0f, startF)).GetLocalMatrix().pos().magnitude());
		for (int dx = 1; dx <= kGraphW; ++dx) {
			const float sampleF = startF + (endF - startF) * (static_cast<float>(dx) / static_cast<float>(kGraphW));
			const float mag = (sampleF < 0.0f) ? 0.0f : selectedTrack->Evaluate(sampleF).GetLocalMatrix().pos().magnitude();
			const int px = kGraphX + dx;
			const int py = magToY(mag);
			DxLib::DrawLine(prevPx, prevPy, px, py, DxLib::GetColor(0, 220, 255));
			prevPx = px;
			prevPy = py;
		}
		for (const auto& key : selectedTrack->keys) {
			const float kf = static_cast<float>(key.GetFrameNo());
			if (kf < startF || kf > endF) continue;
			const int kx = frameToX(kf);
			const int ky = magToY(key.GetLocalMatrix().pos().magnitude());
			const bool isNowKey = (key.GetFrameNo() == nowFrameNo);
			const unsigned int keyColor = isNowKey ? DxLib::GetColor(255, 60, 60) : DxLib::GetColor(255, 230, 0);
			DxLib::DrawLine(kx, kGraphY + 18, kx, kGraphY + kGraphH - 18, keyColor);
			DxLib::DrawBox(kx - 4, ky - 4, kx + 5, ky + 5, keyColor, TRUE);
			DxLib::DrawFormatStringToHandle(kx - 10, kGraphY + 4, keyColor, m_fontHandle, "%uF", key.GetFrameNo());
		}
	}
	const Util::Matrix4x4 curLocalMat = selectedTrack->Evaluate(currentFrame).GetLocalMatrix();
	const Util::VECTOR3D curLocalPos = curLocalMat.pos();
	float radX = 0.0f, radY = 0.0f, radZ = 0.0f;
	curLocalMat.rotation().GetRadian(&radX, &radY, &radZ);

	DxLib::DrawBox(kGraphX, kGraphY, kGraphX + kGraphW, kGraphY + kGraphH, DxLib::GetColor(0, 255, 0), FALSE);
	DxLib::DrawFormatStringToHandle(kGraphX, kGraphY - 18, DxLib::GetColor(0, 255, 0), m_fontHandle,
		"[Motion:%s] Keys:%zu Pos(%.2f, %.2f, %.2f) Rot(%.1f, %.1f, %.1f)",
		selectedTrack->name.c_str(), selectedTrack->keys.size(),
		curLocalPos.x, curLocalPos.y, curLocalPos.z,
		Util::rad2deg(radX), Util::rad2deg(radY), Util::rad2deg(radZ));

	// 1. 次フレームのドラッグ移動用に、選択中またはホバー中の点の深度での「1pxあたりのワールド移動量」をキャッシュ
	const std::string& targetCacheTrack = !m_motionPointState.selectedTrackName.empty()
		? m_motionPointState.selectedTrackName
		: m_motionPointState.hoveredTrackName;
	if (!targetCacheTrack.empty()) {
		for (const auto& sp : m_motionPointState.screenPoints) {
			if (sp.trackName == targetCacheTrack) {
				const Util::VECTOR3D w0 = DxLib::ConvScreenPosToWorldPos(DxLib::VGet(sp.screenX, sp.screenY, sp.screenZ));
				const Util::VECTOR3D wx = DxLib::ConvScreenPosToWorldPos(DxLib::VGet(sp.screenX + 1.0f, sp.screenY, sp.screenZ));
				const Util::VECTOR3D wy = DxLib::ConvScreenPosToWorldPos(DxLib::VGet(sp.screenX, sp.screenY + 1.0f, sp.screenZ));
				m_motionPointState.cachedWorldPerPixelX = wx - w0;
				m_motionPointState.cachedWorldPerPixelY = wy - w0;

				const Util::VECTOR3D camPos = DxLib::GetCameraPosition();
				const Util::VECTOR3D worldViewDir = (sp.worldPos - camPos).normalized();
				const auto* cacheTrack = charaMotion.m_motionList.Get(targetCacheTrack);
				if (cacheTrack) {
					const Util::Matrix4x4 parentWorldMat = GetMotionPointParentWorldMat(charaMotion, chara, *cacheTrack, currentFrame);
					const Util::VECTOR3D localAxis = Util::Matrix4x4::Vtrans(worldViewDir, parentWorldMat.rotation().inverse());
					if (localAxis.sqrMagnitude() > 1e-6f) {
						m_motionPointState.cachedLocalViewAxis = localAxis.normalized();
					}
				}
				break;
			}
		}
	}

	// 2. 右クリック選択中のトラックがあれば左下にキー打点フレームグラフを描画
	if (m_motionPointState.selectedTrackName.empty()) return; 
}
bool MorphEditorUI::UpdateTimeline(
	CharaMotion& charaMotion, float& currentFrame, uint32_t totalFrames) {
	if (!m_timelineState.initialized) {
		m_timelineState.rangeStart = 0;
		m_timelineState.rangeEnd = totalFrames;
		m_timelineState.initialized = true;
	}
	m_timelineState.rangeStart = std::min(m_timelineState.rangeStart, totalFrames);
	m_timelineState.rangeEnd = std::clamp(m_timelineState.rangeEnd, m_timelineState.rangeStart, totalFrames);

	const float denom = static_cast<float>(std::max<uint32_t>(1, totalFrames));
	auto frameToX = [&](uint32_t f) -> int {
		float t = std::clamp(static_cast<float>(f) / denom, 0.0f, 1.0f);
		return kTimelineX + static_cast<int>(t * kTimelineW);
		};
	auto xToFrame = [&](int x) -> uint32_t {
		float t = std::clamp(static_cast<float>(x - kTimelineX) / static_cast<float>(kTimelineW), 0.0f, 1.0f);
		return static_cast<uint32_t>(std::round(t * static_cast<float>(totalFrames)));
		};

	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Diside)) {
		// 1. Exportボタンクリック判定
		if (IsMouseOverExportBtn()) {
			std::string folderPath;
			if (SelectFolderDialog(folderPath, m_lastExportDir)) {
				m_lastExportDir = folderPath;
				charaMotion.SaveRange(folderPath, m_timelineState.rangeStart, m_timelineState.rangeEnd);
				m_saveNoticeText = std::format("Exported ({}F - {}F) -> {}",
					m_timelineState.rangeStart, m_timelineState.rangeEnd, folderPath);
				m_saveNoticeTimer = 180;
			}
			return true;
		}

		// 2. タイムライン上のドラッグ開始判定（開始/終了マーカー優先、それ以外はシーク）
		if (IsMouseOverTimeline()) {
			int startX = frameToX(m_timelineState.rangeStart);
			int endX = frameToX(m_timelineState.rangeEnd);
			int distStart = std::abs(Util::KeyParam::Instance()->GetMouseX() - startX);
			int distEnd = std::abs(Util::KeyParam::Instance()->GetMouseX() - endX);

			if (distStart <= 9 && distStart <= distEnd) {
				m_timelineState.mode = TimelineState::DragMode::RangeStart;
			}
			else if (distEnd <= 9) {
				m_timelineState.mode = TimelineState::DragMode::RangeEnd;
			}
			else {
				m_timelineState.mode = TimelineState::DragMode::Seek;
			}
		}
	}

	if (!Util::KeyParam::Instance()->GetMenuKeyPress(Util::EnumMenu::Diside)) {
		m_timelineState.mode = TimelineState::DragMode::None;
	}

	if (m_timelineState.mode != TimelineState::DragMode::None) {
		uint32_t targetF = xToFrame(Util::KeyParam::Instance()->GetMouseX());
		if (m_timelineState.mode == TimelineState::DragMode::RangeStart) {
			m_timelineState.rangeStart = std::min(targetF, m_timelineState.rangeEnd);
			currentFrame = static_cast<float>(m_timelineState.rangeStart);
		}
		else if (m_timelineState.mode == TimelineState::DragMode::RangeEnd) {
			m_timelineState.rangeEnd = std::max(targetF, m_timelineState.rangeStart);
			currentFrame = static_cast<float>(m_timelineState.rangeEnd);
		}
		else if (m_timelineState.mode == TimelineState::DragMode::Seek) {
			currentFrame = static_cast<float>(targetF);
		}
		return true;
	}

	return false;
}

void MorphEditorUI::DrawTimeline(float currentFrame, uint32_t totalFrames) const {
	const float denom = static_cast<float>(std::max<uint32_t>(1, totalFrames));
	auto frameToX = [&](float f) -> int {
		float t = std::clamp(f / denom, 0.0f, 1.0f);
		return kTimelineX + static_cast<int>(t * kTimelineW);
		};

	// 背景ボックス
	DxLib::DrawBox(kTimelineX, kTimelineY, kTimelineX + kTimelineW, kTimelineY + kTimelineH, DxLib::GetColor(18, 22, 28), TRUE);

	// 選択範囲（切り出し区間）のハイライト
	int startX = frameToX(static_cast<float>(m_timelineState.rangeStart));
	int endX = frameToX(static_cast<float>(m_timelineState.rangeEnd));
	DxLib::SetDrawBlendMode(DX_BLENDMODE_ALPHA, 110);
	DxLib::DrawBox(startX, kTimelineY, endX, kTimelineY + kTimelineH, DxLib::GetColor(0, 180, 255), TRUE);
	DxLib::SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	for (uint32_t f = 30; f < totalFrames; f += 30) {
		int gx = frameToX(static_cast<float>(f));
		DxLib::DrawLine(gx, kTimelineY + 2, gx, kTimelineY + kTimelineH - 2, DxLib::GetColor(75, 85, 100));
	}

	// 外枠
	DxLib::DrawBox(kTimelineX, kTimelineY, kTimelineX + kTimelineW, kTimelineY + kTimelineH, DxLib::GetColor(160, 170, 185), FALSE);

	// 切り出し開始マーカー（緑・上側ハンドル）
	DxLib::DrawLine(startX, kTimelineY - 5, startX, kTimelineY + kTimelineH, DxLib::GetColor(80, 255, 120));
	DxLib::DrawBox(startX - 4, kTimelineY - 7, startX + 5, kTimelineY, DxLib::GetColor(80, 255, 120), TRUE);

	// 切り出し終了マーカー（赤・下側ハンドル）
	DxLib::DrawLine(endX, kTimelineY, endX, kTimelineY + kTimelineH + 5, DxLib::GetColor(255, 90, 90));
	DxLib::DrawBox(endX - 4, kTimelineY + kTimelineH, endX + 5, kTimelineY + kTimelineH + 7, DxLib::GetColor(255, 90, 90), TRUE);

	// 現在再生位置カーソル（黄色）
	int curX = frameToX(currentFrame);
	DxLib::DrawLine(curX, kTimelineY - 2, curX, kTimelineY + kTimelineH + 2, DxLib::GetColor(255, 230, 0));
	DxLib::DrawLine(curX + 1, kTimelineY - 2, curX + 1, kTimelineY + kTimelineH + 2, DxLib::GetColor(255, 230, 0));

	// 範囲テキスト表示
	uint32_t duration = (m_timelineState.rangeEnd >= m_timelineState.rangeStart)
		? (m_timelineState.rangeEnd - m_timelineState.rangeStart) : 0;
	DxLib::DrawFormatStringToHandle(kTimelineX + 8, kTimelineY + 1, DxLib::GetColor(255, 255, 255), m_fontHandle,
		"Cut Range: %uF - %uF (Len: %uF / %.2fs)",
		m_timelineState.rangeStart, m_timelineState.rangeEnd, duration, static_cast<float>(duration) / 30.f);

	// Export ボタン描画
	bool hoveredBtn = IsMouseOverExportBtn();
	unsigned int btnBg = hoveredBtn ? DxLib::GetColor(0, 140, 220) : DxLib::GetColor(25, 90, 145);
	DxLib::DrawBox(kExportBtnX, kExportBtnY, kExportBtnX + kExportBtnW, kExportBtnY + kExportBtnH, btnBg, TRUE);
	DxLib::DrawBox(kExportBtnX, kExportBtnY, kExportBtnX + kExportBtnW, kExportBtnY + kExportBtnH, DxLib::GetColor(120, 210, 255), FALSE);
	DxLib::DrawStringToHandle(kExportBtnX + 12, kExportBtnY + 3, "Export Range", DxLib::GetColor(255, 255, 255), m_fontHandle);
}

bool MorphEditorUI::UpdateWaveformGraph(MorphList& animList, const MorphSlider& selectedSlider, float& currentFrame, float maxFrame) {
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

	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Diside) && IsMouseOverGraph()) {
		bool isDoubleClick = (m_graphState.framesSinceLastClick <= 20 &&
			std::abs(Util::KeyParam::Instance()->GetMouseX() - m_graphState.lastClickX) <= 5 &&
			std::abs(Util::KeyParam::Instance()->GetMouseY() - m_graphState.lastClickY) <= 5);
		m_graphState.framesSinceLastClick = 0;
		m_graphState.lastClickX = Util::KeyParam::Instance()->GetMouseX();
		m_graphState.lastClickY = Util::KeyParam::Instance()->GetMouseY();

		// 1. 既存のキー打点にヒットするか判定
		const MorphKey* hitKey = nullptr;
		int minDistSq = 8 * 8;
		for (const auto& key : track->keys) {
			float kf = static_cast<float>(key.GetFrameNo());
			if (kf < startF || kf > endF) continue;
			int dx = Util::KeyParam::Instance()->GetMouseX() - frameToX(kf);
			int dy = Util::KeyParam::Instance()->GetMouseY() - valToY(key.GetWeight());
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
			float ratioX = std::clamp(static_cast<float>(Util::KeyParam::Instance()->GetMouseX() - kGraphX) / static_cast<float>(kGraphW), 0.0f, 1.0f);
			float clickedF = std::clamp(std::round(startF + (endF - startF) * ratioX), 0.0f, maxFrame);
			uint32_t newFrameNo = static_cast<uint32_t>(clickedF);
			float newVal = yToVal(Util::KeyParam::Instance()->GetMouseY());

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

	if (!Util::KeyParam::Instance()->GetMenuKeyPress(Util::EnumMenu::Diside)) {
		m_graphState.mode = WaveformGraphState::DragMode::None;
	}

	if (m_graphState.mode == WaveformGraphState::DragMode::DragKey) {
		float newVal = yToVal(Util::KeyParam::Instance()->GetMouseY());
		auto it = std::find_if(track->keys.begin(), track->keys.end(), [&](const MorphKey& k) {
			return k.GetFrameNo() == m_graphState.draggingKeyFrame;
			});
		if (it != track->keys.end()) {
			it->weight = newVal;
		}
	}
	else if (m_graphState.mode == WaveformGraphState::DragMode::Seek) {
		float ratio = std::clamp(static_cast<float>(Util::KeyParam::Instance()->GetMouseX() - kGraphX) / static_cast<float>(kGraphW), 0.0f, 1.0f);
		float sF = m_graphState.dragStartFrame - kGraphHalfRangeF;
		float eF = m_graphState.dragStartFrame + kGraphHalfRangeF;
		currentFrame = std::clamp(std::round(sF + (eF - sF) * ratio), 0.0f, maxFrame);
	}

	return m_graphState.mode != WaveformGraphState::DragMode::None;
}

void MorphEditorUI::DrawWaveformGraph(const MorphList& animList, const MorphSlider& selectedSlider, float currentFrame) const {
	const float minVal = selectedSlider.GetMinVal();
	const float maxVal = selectedSlider.GetMaxVal();
	const float startF = currentFrame - kGraphHalfRangeF;
	const float endF = currentFrame + kGraphHalfRangeF;
	DxLib::DrawBox(kGraphX, kGraphY, kGraphX + kGraphW, kGraphY + kGraphH, DxLib::GetColor(10, 12, 16), TRUE);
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
		unsigned int gridColor = (gf % 30 == 0) ? DxLib::GetColor(75, 80, 95) : DxLib::GetColor(40, 44, 52);
		DxLib::DrawLine(gx, kGraphY, gx, kGraphY + kGraphH, gridColor);
	}
	if (minVal < -0.5f) {
		int yNegHalf = valToY(-0.5f);
		DxLib::DrawLine(kGraphX, yNegHalf, kGraphX + kGraphW, yNegHalf, DxLib::GetColor(45, 50, 60));
	}
	if (maxVal > 0.5f) {
		int yPosHalf = valToY(0.5f);
		DxLib::DrawLine(kGraphX, yPosHalf, kGraphX + kGraphW, yPosHalf, DxLib::GetColor(45, 50, 60));
	}
	int zeroY = valToY(0.0f);
	DxLib::DrawLine(kGraphX, zeroY, kGraphX + kGraphW, zeroY, DxLib::GetColor(140, 145, 160));

	// 中央（現在フレーム）縦カーソル線
	int centerX = kGraphX + kGraphW / 2;
	DxLib::DrawLine(centerX, kGraphY, centerX, kGraphY + kGraphH, DxLib::GetColor(255, 0, 0));

	// 補間波形とキー打点の描画
	const AnimTrack<MorphKey>* targetTrack = animList.Get(selectedSlider.GetTrackName());
	if (targetTrack && !targetTrack->keys.empty()) {
		int prevPx = kGraphX;
		int prevPy = valToY(targetTrack->Evaluate(std::max(0.0f, startF)).GetWeight());
		for (int dx = 1; dx <= kGraphW; ++dx) {
			float sampleF = startF + (endF - startF) * (static_cast<float>(dx) / static_cast<float>(kGraphW));
			float val = (sampleF < 0.0f) ? 0.0f : targetTrack->Evaluate(sampleF).GetWeight();
			int px = kGraphX + dx;
			int py = valToY(val);
			DxLib::DrawLine(prevPx, prevPy, px, py, DxLib::GetColor(0, 255, 255));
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
			bool isHoveredKey = (std::abs(Util::KeyParam::Instance()->GetMouseX() - kx) <= 7 && std::abs(Util::KeyParam::Instance()->GetMouseY() - ky) <= 7);

			if (isDraggingThis || isHoveredKey) {
				DxLib::DrawBox(kx - 5, ky - 5, kx + 6, ky + 6, DxLib::GetColor(255, 0, 255), TRUE);
				DxLib::DrawBox(kx - 5, ky - 5, kx + 6, ky + 6, DxLib::GetColor(255, 255, 255), FALSE);
			}
			else if (isNowKey) {
				DxLib::DrawBox(kx - 4, ky - 4, kx + 5, ky + 5, DxLib::GetColor(255, 0, 0), TRUE);
				DxLib::DrawLine(kx - 3, ky - 3, kx + 4, ky + 4, DxLib::GetColor(255, 255, 255));
				DxLib::DrawLine(kx + 3, ky - 3, kx - 4, ky + 4, DxLib::GetColor(255, 255, 255));
			}
			else {
				DxLib::DrawBox(kx - 3, ky - 3, kx + 4, ky + 4, DxLib::GetColor(255, 255, 0), TRUE);
			}
		}
	}

	DxLib::DrawBox(kGraphX, kGraphY, kGraphX + kGraphW, kGraphY + kGraphH, DxLib::GetColor(0, 255, 0), FALSE);
	DxLib::DrawFormatStringToHandle(kGraphX, kGraphY - 18, DxLib::GetColor(0, 255, 0), m_fontHandle,
		"[%s] %dF ~ %dF (DblClick: Add / DragKey: Edit / Del: Remove)", selectedSlider.GetLabel().c_str(),
		static_cast<int>(std::max(0.0f, startF)), static_cast<int>(endF));
}

void MorphEditorUI::DrawStatusAndHelp(float currentFrame, int totalFrames) const {
	DxLib::DrawFormatStringToHandle(0, 0, DxLib::GetColor(255, 255, 255), m_fontHandle, "%5.2f fps", DxLib::GetFPS());
	DxLib::DrawFormatStringToHandle(0, 18, DxLib::GetColor(255, 255, 255), m_fontHandle, "%d/%d frame(%5.2f s)",
		static_cast<int>(currentFrame), totalFrames, currentFrame / 30.f);

	if (m_saveNoticeTimer > 0) {
		DxLib::DrawStringToHandle(0, 36, m_saveNoticeText.c_str(), DxLib::GetColor(100, 255, 140), m_fontHandle);
	}

	if (m_showHelp) {
		constexpr std::array<const char*, 11> kHelpLines = {
			"[H] 操作説明 表示/非表示",
			"[Space] 再生 / 一時停止",
			"[A / D] 1F戻る / 進む (長押し連続)",
			"[R] 先頭(0F)へリセット",
			"[中ドラッグ] カメラ回転",
			"[左ドラッグ] スライダー値変更",
			"[右クリック] グラフ表示切替 (背景で解除)",
			"[3D編集点] 左ドラッグ:スクリーン平行移動 / 右クリック:打点グラフ",
			"[グラフ] クリック:シーク / 点ドラッグ:編集 / DblClick:追加",
			"[シークバー] ドラッグ:移動 / 緑・赤つまみ or [ / ]:切り出し範囲指定",
			"[Del] キー削除  [Ctrl+Z] 元に戻す  [Ctrl+S] 保存  [Ctrl+E] 範囲出力",
		};

		constexpr int kHelpX = 6;
		constexpr int kHelpY = 58;
		constexpr int kLineH = 12 + 2;
		constexpr int kBoxW = 490;
		const int boxH = static_cast<int>(kHelpLines.size()) * kLineH + 8;

		DxLib::SetDrawBlendMode(DX_BLENDMODE_ALPHA, 160);
		DxLib::DrawBox(kHelpX, kHelpY, kHelpX + kBoxW, kHelpY + boxH, DxLib::GetColor(15, 18, 24), TRUE);
		DxLib::SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		DxLib::DrawBox(kHelpX, kHelpY, kHelpX + kBoxW, kHelpY + boxH, DxLib::GetColor(90, 100, 115), FALSE);

		for (size_t loop = 0; loop < kHelpLines.size(); ++loop) {
			DxLib::DrawStringToHandle(kHelpX + 6, kHelpY + 4 + static_cast<int>(loop) * kLineH,
				kHelpLines[loop], DxLib::GetColor(225, 230, 240), m_fontHandle);
		}
	}
	else {
		DxLib::DrawStringToHandle(6, 58, "[H] 操作説明を表示", DxLib::GetColor(180, 185, 195), m_fontHandle);
	}
}

MorphEditorUI::UpdateResult MorphEditorUI::Update(CharaMotion& charaMotion, const Chara& chara, float& currentFrame) {
	UpdateResult result{};

	const uint32_t frameNo = static_cast<uint32_t>(currentFrame);
	const uint32_t totalFrames = charaMotion.GetAnimTotalTime();
	const float maxFrame = static_cast<float>(totalFrames);

	// 1. 全体タイムライン＆切り出し範囲更新
	if (UpdateTimeline(charaMotion, currentFrame, totalFrames)) {
		result.stopPlayback = true;
	}

	// 2. 3Dモーション編集点（"Tmp"）更新
	if (UpdateMotionPoint(charaMotion, chara, currentFrame, maxFrame, result.rightClickedOnUi)) {
		result.stopPlayback = true;
	}

	// 3. スライダー更新
	for (auto& slider : m_sliders) {
		if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Cancel) && slider.IsHovered()) {
			result.rightClickedOnUi = true;
			m_motionPointState.selectedTrackName.clear();
		}
		if (slider.Update(charaMotion.m_animList, frameNo, m_selectedTrackName, m_undoHistory)) {
			result.stopPlayback = true;
		}
	}

	// 4. 選択中トラックの波形グラフ更新
	if (!m_selectedTrackName.empty()) {
		if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Cancel) && IsMouseOverGraph()) {
			result.rightClickedOnUi = true;
		}
		for (const auto& slider : m_sliders) {
			if (slider.GetTrackName() == m_selectedTrackName) {
				if (UpdateWaveformGraph(charaMotion.m_animList, slider, currentFrame, maxFrame)) {
					result.stopPlayback = true;
				}
				break;
			}
		}
	}
	else {
		m_graphState.mode = WaveformGraphState::DragMode::None;
	}

	// グラフ上の右クリック消費判定（モーショングラフ選択中）
	if (!m_motionPointState.selectedTrackName.empty() &&
		Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Cancel) &&
		IsMouseOverGraph()) {
		result.rightClickedOnUi = true;
	}
	// UI・点・グラフ以外の場所を右クリックしたら選択解除
	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Cancel) && !result.rightClickedOnUi) {
		m_selectedTrackName.clear();
		m_motionPointState.selectedTrackName.clear();
	}

	// 5. キーボードショートカット（Del / Ctrl+Z）
	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Delete)) {
		if (!m_selectedTrackName.empty()) {
			auto* track = charaMotion.m_animList.GetOrCreate(m_selectedTrackName);
			auto it = std::find_if(track->keys.begin(), track->keys.end(), [frameNo](const MorphKey& k) {
				return k.GetFrameNo() == frameNo;
				});
			if (it != track->keys.end()) {
				m_undoHistory.PushSnapshot(charaMotion.m_animList);
				track->keys.erase(it);
			}
		}
		else if (!m_motionPointState.selectedTrackName.empty()) {
			auto* track = charaMotion.m_motionList.GetOrCreate(m_motionPointState.selectedTrackName);
			if (track) {
				auto it = std::find_if(track->keys.begin(), track->keys.end(), [frameNo](const MotionKey& k) {
					return k.GetFrameNo() == frameNo;
					});
				if (it != track->keys.end()) {
					m_motionUndoHistory.PushSnapshot(charaMotion.m_motionList);
					track->keys.erase(it);
				}
			}
		}
	}

	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::LBracket)) {
		m_timelineState.rangeStart = std::min(frameNo, totalFrames);
		if (m_timelineState.rangeEnd < m_timelineState.rangeStart) {
			m_timelineState.rangeEnd = m_timelineState.rangeStart;
		}
	}

	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::RBracket)) {
		m_timelineState.rangeEnd = std::min(frameNo, totalFrames);
		if (m_timelineState.rangeStart > m_timelineState.rangeEnd) {
			m_timelineState.rangeStart = m_timelineState.rangeEnd;
		}
	}

	if (Util::KeyParam::Instance()->GetMenuKeyPress(Util::EnumMenu::LCtrl) && Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::Z)) {
		if (!m_motionPointState.selectedTrackName.empty()) {
			if (m_motionUndoHistory.Undo(charaMotion.m_motionList)) {
				result.stopPlayback = true;
			}
		}
		else if (m_undoHistory.Undo(charaMotion.m_animList)) {
			result.stopPlayback = true;
		}
	}

	if (Util::KeyParam::Instance()->GetMenuKeyPress(Util::EnumMenu::LCtrl) && Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::DOWN)) {
		charaMotion.Save(BaseAnimPath);
		m_saveNoticeText = "Saved!";
		m_saveNoticeTimer = 120;
	}

	if (Util::KeyParam::Instance()->GetMenuKeyPress(Util::EnumMenu::LCtrl) && Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::E)) {
		result.stopPlayback = true;
		std::string folderPath;
		if (SelectFolderDialog(folderPath, m_lastExportDir)) {
			m_lastExportDir = folderPath;
			charaMotion.SaveRange(folderPath, m_timelineState.rangeStart, m_timelineState.rangeEnd);
			m_saveNoticeText = std::format("Exported ({}F - {}F) -> {}",
				m_timelineState.rangeStart, m_timelineState.rangeEnd, folderPath);
			m_saveNoticeTimer = 180;
		}
	}

	if (Util::KeyParam::Instance()->GetMenuKeyTrigger(Util::EnumMenu::H)) {
		m_showHelp = !m_showHelp;
	}

	if (m_saveNoticeTimer > 0) {
		--m_saveNoticeTimer;
	}

	return result;
}

void MorphEditorUI::Draw(const CharaMotion& charaMotion, const Chara& chara, float currentFrame) const {
	DrawMotionPointAndGraph(charaMotion, chara, currentFrame);
	for (const auto& slider : m_sliders) {
		bool isSelected = (!m_selectedTrackName.empty() && slider.GetTrackName() == m_selectedTrackName);
		slider.Draw(m_fontHandle, charaMotion.m_animList, currentFrame, isSelected);
		if (isSelected) {
			DrawWaveformGraph(charaMotion.m_animList, slider, currentFrame);
		}
	}
	DrawTimeline(currentFrame, charaMotion.GetAnimTotalTime());
	DrawStatusAndHelp(currentFrame, charaMotion.GetAnimTotalTime());
}
