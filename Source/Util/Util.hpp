#pragma once
#define NOMINMAX
#pragma warning(disable:4464)
#pragma warning(disable:4505)
#pragma warning(disable:4514)
#pragma warning(disable:4668)
#pragma warning(disable:4710)
#pragma warning(disable:4711)
#pragma warning(disable:5039)
#pragma warning(disable:5045)
#pragma warning( push, 3 )
#include "DxLib.h"
#include<array>
#include<string>
#include<filesystem>
#include <fstream>
#pragma warning( pop )

#include "Enum.hpp"
#include "Algorithm.hpp"
//#include "../File/FileStream.hpp"

static float GetRandf(float arg) noexcept { return -arg + static_cast<float>(GetRand(static_cast<int>(arg * 2.f * 10000.f))) / 10000.f; }

namespace Util {
	// --------------------------------------------------------------------------------------------------
	// シングルトン
	// --------------------------------------------------------------------------------------------------
	template <class T>
	class SingletonBase {
	private:
		static const T*	s_Singleton;
	public:
		static void Create(void) noexcept {
			s_Singleton = new T();
		}
		static T* Instance(void) noexcept {
#if _DEBUG
			if (s_Singleton == nullptr) {
				MessageBox(NULL, "Failed Instance Create", "", MB_OK);
				exit(-1);
			}
#endif
			// if (s_Singleton == nullptr) { this->s_Singleton = new T(); }
			return (T*)s_Singleton;
		}
		static void Release(void) noexcept {
			delete s_Singleton;
		}
	protected:
		SingletonBase(void) noexcept {}
		virtual ~SingletonBase(void) noexcept {}
	private:
		SingletonBase(const SingletonBase&) = delete;
		SingletonBase& operator=(const SingletonBase&) = delete;
		SingletonBase(SingletonBase&&) = delete;
		SingletonBase& operator=(SingletonBase&&) = delete;
	};
	// 子のサンプル
	/*
	class A : public SingletonBase<A> {
	private:
		friend class SingletonBase<A>;
	}
	//*/

	// --------------------------------------------------------------------------------------------------
	// RGBA
	// --------------------------------------------------------------------------------------------------
	class ColorRGBA {
		uint32_t		color{};
		char		padding[4]{};
	public:
		ColorRGBA(int R, int G, int B, int A) noexcept {
			Set(R, G, B, A);
		}

		ColorRGBA(void) noexcept {}
		ColorRGBA(const ColorRGBA& o) noexcept {
			this->color = o.color;
		}
		ColorRGBA(ColorRGBA&& o) noexcept {
			this->color = o.color;
			o.color = 0;
		}
		ColorRGBA& operator=(const ColorRGBA& o) noexcept {
			this->color = o.color;
			return *this;
		}
		ColorRGBA& operator=(ColorRGBA&& o) noexcept {
			this->color = o.color;
			o.color = 0;
			return *this;
		}
		virtual ~ColorRGBA(void) noexcept {}
	public:
		int GetA(void) const noexcept { return static_cast<int>((color & 0xff000000) >> (8 * 3)); }
		int GetR(void) const noexcept { return static_cast<int>((color & 0x00ff0000) >> (8 * 2)); }
		int GetG(void) const noexcept { return static_cast<int>((color & 0x0000ff00) >> (8 * 1)); }
		int GetB(void) const noexcept { return static_cast<int>((color & 0x000000ff) >> (8 * 0)); }

		uint32_t Get(void) const noexcept { return color; }

		unsigned int GetColor(void) const noexcept { return	DxLib::GetColor(GetR(), GetG(), GetB()); }
	public:
		void SetA(int value) noexcept { color = (color & 0x00ffffff) | (static_cast<uint32_t>(std::clamp(value, 0, 255)) << (8 * 3)); }
		void SetR(int value) noexcept { color = (color & 0xff00ffff) | (static_cast<uint32_t>(std::clamp(value, 0, 255)) << (8 * 2)); }
		void SetG(int value) noexcept { color = (color & 0xffff00ff) | (static_cast<uint32_t>(std::clamp(value, 0, 255)) << (8 * 1)); }
		void SetB(int value) noexcept { color = (color & 0xffffff00) | (static_cast<uint32_t>(std::clamp(value, 0, 255)) << (8 * 0)); }

		void Set(int R, int G, int B, int A) noexcept {
			SetR(R);
			SetG(G);
			SetB(B);
			SetA(A);
		}
	public:
		ColorRGBA GetMult(const ColorRGBA& Target) const noexcept {
			ColorRGBA	Color{};
			Color.SetR(static_cast<int>(255.f * (static_cast<float>(this->GetR()) / 255.f * static_cast<float>(Target.GetR()) / 255.f)));
			Color.SetG(static_cast<int>(255.f * (static_cast<float>(this->GetG()) / 255.f * static_cast<float>(Target.GetG()) / 255.f)));
			Color.SetB(static_cast<int>(255.f * (static_cast<float>(this->GetB()) / 255.f * static_cast<float>(Target.GetB()) / 255.f)));
			Color.SetA(static_cast<int>(255.f * (static_cast<float>(this->GetA()) / 255.f * static_cast<float>(Target.GetA()) / 255.f)));
			return Color;
		}
	public:
		// 比較
		inline bool operator==(const ColorRGBA& obj) const noexcept { return (this->color == obj.color); }
		inline bool operator!=(const ColorRGBA& obj) const noexcept { return !(*this == obj); }
		// 加算
		inline ColorRGBA operator+(const ColorRGBA& obj) const noexcept {
			ColorRGBA Answer;
			Answer.SetR(this->GetR() + obj.GetR());
			Answer.SetG(this->GetG() + obj.GetG());
			Answer.SetB(this->GetB() + obj.GetB());
			Answer.SetA(this->GetA() + obj.GetA());
			return Answer;
		}
		inline void operator+=(const ColorRGBA& obj) noexcept {
			(*this) = (*this) + obj;
		}
		// 減算
		inline ColorRGBA operator-(const ColorRGBA& obj) const noexcept {
			ColorRGBA Answer;
			Answer.SetR(this->GetR() - obj.GetR());
			Answer.SetG(this->GetG() - obj.GetG());
			Answer.SetB(this->GetB() - obj.GetB());
			Answer.SetA(this->GetA() - obj.GetA());
			return Answer;
		}
		inline void operator-=(const ColorRGBA& obj) noexcept {
			(*this) = (*this) - obj;
		}
		// 乗算
		inline ColorRGBA operator*(float p1) const noexcept {
			ColorRGBA Answer;
			Answer.SetR(static_cast<int>(static_cast<float>(this->GetR()) * p1));
			Answer.SetG(static_cast<int>(static_cast<float>(this->GetG()) * p1));
			Answer.SetB(static_cast<int>(static_cast<float>(this->GetB()) * p1));
			Answer.SetA(static_cast<int>(static_cast<float>(this->GetA()) * p1));
			return Answer;
		}
		inline void operator*=(float p1) noexcept {
			(*this) = (*this) * p1;
		}
		// 除算
		inline ColorRGBA operator/(float p1) const noexcept { return *this * (1.f / p1); }
		inline void operator/=(float p1) noexcept { *this *= (1.f / p1); }
	public:
		void SetByJson(const std::vector<int>& value) noexcept {
			this->SetA(255);
			size_t loop = 0;
			for (const int& dp : value) {
				if (loop == 0) {
					this->SetR(dp);
				}
				else if (loop == 1) {
					this->SetG(dp);
				}
				else if (loop == 2) {
					this->SetB(dp);
				}
				else if (loop == 3) {
					this->SetA(dp);
				}
				++loop;
			}
		}
	};

	inline ColorRGBA Lerp(const ColorRGBA& A, const ColorRGBA& B, float Per) noexcept {
		ColorRGBA Answer;
		Answer.SetR(static_cast<int>(Lerp(static_cast<float>(A.GetR()), static_cast<float>(B.GetR()), Per)));
		Answer.SetG(static_cast<int>(Lerp(static_cast<float>(A.GetG()), static_cast<float>(B.GetG()), Per)));
		Answer.SetB(static_cast<int>(Lerp(static_cast<float>(A.GetB()), static_cast<float>(B.GetB()), Per)));
		Answer.SetA(static_cast<int>(Lerp(static_cast<float>(A.GetA()), static_cast<float>(B.GetA()), Per)));
		return Answer;
	}

	// --------------------------------------------------------------------------------------------------
	// 汎用ハンドル
	// --------------------------------------------------------------------------------------------------
	class DXHandle {
	private:
		int		m_handle{ InvalidID };
		char		padding[4]{};
	protected:
		constexpr DXHandle(int h) noexcept : m_handle(h) {}
	public:
		constexpr DXHandle(void) noexcept : m_handle(InvalidID) {}
		DXHandle(const DXHandle&) = delete;
		DXHandle(DXHandle&& o) noexcept {
			SetHandleDirect(o.get());
			o.SetHandleDirect(InvalidID);
		}
		DXHandle& operator=(const DXHandle&) = delete;
		DXHandle& operator=(DXHandle&& o) noexcept {
			SetHandleDirect(o.get());
			o.SetHandleDirect(InvalidID);
			return *this;
		}

		virtual ~DXHandle(void) noexcept {
			Dispose();
		}
	public:
		int get(void) const noexcept { return this->m_handle; }
		bool IsActive(void) const noexcept { return this->m_handle != InvalidID; }
		operator bool(void) const noexcept { return IsActive(); }
	public:
		void Dispose(void) noexcept {
			if (IsActive()) {
				Dispose_Sub();
				SetHandleDirect(InvalidID);
			}
		}
	protected:
		void SetHandleDirect(int handle) noexcept { this->m_handle = handle; }
		virtual void Dispose_Sub(void) noexcept {}
	};

	//
	static auto		UTF8toSjis(const std::string& srcUTF8) {
		//Unicodeへ変換後の文字列長を得る
		int lenghtUnicode = static_cast<int>(MultiByteToWideChar(CP_UTF8, 0, srcUTF8.c_str(), static_cast<int>(srcUTF8.size()) + 1, nullptr, 0));

		//必要な分だけUnicode文字列のバッファを確保
		wchar_t* bufUnicode = new wchar_t[static_cast<size_t>(lenghtUnicode)];

		//UTF8からUnicodeへ変換
		MultiByteToWideChar(CP_UTF8, 0, srcUTF8.c_str(), static_cast<int>(srcUTF8.size()) + 1, bufUnicode, lenghtUnicode);

		//ShiftJISへ変換後の文字列長を得る
		int lengthSJis = WideCharToMultiByte(CP_THREAD_ACP, 0, bufUnicode, -1, nullptr, 0, nullptr, nullptr);

		//必要な分だけShiftJIS文字列のバッファを確保
		char* bufShiftJis = new char[static_cast<size_t>(lengthSJis)];

		//UnicodeからShiftJISへ変換
		WideCharToMultiByte(CP_THREAD_ACP, 0, bufUnicode, lenghtUnicode + 1, bufShiftJis, lengthSJis, nullptr, nullptr);

		std::string strSJis(bufShiftJis);

		delete[] bufUnicode;
		delete[] bufShiftJis;

		return strSJis;
	}
	//
	static auto		SjistoUTF8(const std::string& srcSjis) {
		std::wstring wide;
		{
			int lengthSJis = MultiByteToWideChar(CP_ACP, 0U, srcSjis.c_str(), -1, nullptr, 0U);
			std::vector<wchar_t> dest(static_cast<size_t>(lengthSJis), L'\0');
			MultiByteToWideChar(CP_ACP, 0, srcSjis.c_str(), -1, dest.data(), static_cast<int>(dest.size()));
			dest.resize(std::char_traits<wchar_t>::length(dest.data()));
			dest.shrink_to_fit();
			wide = std::wstring(dest.begin(), dest.end());
		}
		std::string ret;
		{
			int lenghtUnicode = static_cast<int>(WideCharToMultiByte(CP_UTF8, 0U, wide.c_str(), -1, nullptr, 0, nullptr, nullptr));
			std::vector<char> dest(static_cast<size_t>(lenghtUnicode), '\0');
			WideCharToMultiByte(CP_UTF8, 0U, wide.c_str(), -1, dest.data(), static_cast<int>(dest.size()), nullptr, nullptr);
			dest.resize(std::char_traits<char>::length(dest.data()));
			dest.shrink_to_fit();
			ret = std::string(dest.begin(), dest.end());
		}
		return ret;
	}

	//

	//	o1 Angleが0の場合の左上座標
	//	o2 Angleが0の場合の右下座標
	//	minp 左上角からの固定長さ
	//	maxp 右下角からの固定長さ
	//	Center　　: 画像を回転描画する画像上の中心座標(左上を(0.0f,0.0f)、右下を(1.0f,1.0f)とした割合)
	//	Angle　　　: 描画角度（ラジアン指定）
	//	GrHandle　 : 描画するグラフィックの識別番号（グラフィックハンドル）
	//	TransFlag　: 画像の透明度を有効にするかどうか( TRUE：有効にする　FALSE：無効にする )
	//	TilingFlag : 角以外の部分をタイリングするか拡縮させるか( TRUE：タイリング　FALSE：拡縮 )
	static void Draw9SliceGraph(
		VECTOR2D o1, VECTOR2D o2,
		VECTOR2D minp, VECTOR2D maxp,
		VECTOR2D Center, float Angle,
		int GrHandle, bool TransFlag, bool TilingFlag) noexcept {
		//最低限のサイズを指定
		if (o2.x < o1.x + minp.x + maxp.x) { o2.x = o1.x + minp.x + maxp.x; }
		if (o2.y < o1.y + minp.y + maxp.y) { o2.y = o1.y + minp.y + maxp.y; }
		//用意する頂点情報
		std::vector<VERTEX2D> Vertex;
		std::vector<unsigned short> Index;

		float xs = (o2.x - o1.x);
		float ys = (o2.y - o1.y);

		VECTOR2D center;
		center.x = o1.x + xs * Center.x;
		center.y = o1.y + ys * Center.y;

		auto SetPoint = [&](float xper, float yper, int xc, int yc) {
			Vertex.resize(Vertex.size() + 1);
			VECTOR2D ofs;
			ofs.x = o1.x + xs * xper;
			ofs.y = o1.y + ys * yper;
			VECTOR2D pos = center + (ofs - center).Rotate(Angle);
			Vertex.back().pos = DxLib::VGet(pos.x, pos.y, 0.f);

			Vertex.back().rhw = 1.0f;
			Vertex.back().dif = DxLib::GetColorU8(255, 255, 255, 255);
			Vertex.back().u = static_cast<float>(xc) / 3.f;
			Vertex.back().v = static_cast<float>(yc) / 3.f;
			return (unsigned short)(Vertex.size() - 1);
			};
		auto SetBox = [&](float xmin, float ymin, float xmax, float ymax, int xc, int yc) {
			Index.emplace_back(SetPoint(xmin, ymin, xc, yc));// 左上の頂点の情報をセット
			unsigned short RU = SetPoint(xmax, ymin, xc + 1, yc);
			unsigned short LD = SetPoint(xmin, ymax, xc, yc + 1);
			Index.emplace_back(RU);// 右上の頂点の情報をセット
			Index.emplace_back(LD);// 左下の頂点の情報をセット
			Index.emplace_back(SetPoint(xmax, ymax, xc + 1, yc + 1));// 右下の頂点の情報をセット
			Index.emplace_back(LD);// 左下の頂点の情報をセット
			Index.emplace_back(RU);// 右上の頂点の情報をセット
			};

		float xminpt = minp.x / xs;
		float xmaxpt = maxp.x / xs;
		float xmaxt = 1.f - xmaxpt;
		float xmidt = xmaxt - xminpt;

		float yminpt = minp.y / ys;
		float ymaxpt = maxp.y / ys;
		float ymaxt = 1.f - ymaxpt;
		float ymidt = ymaxt - yminpt;

		int xtile = 1;
		int ytile = 1;
		//タイリング
		if (TilingFlag) {
			xtile = static_cast<int>(xmidt / ((xminpt + xmaxpt) / 2.f)) + 1;
			if (xtile <= 0) { xtile = 1; }
			ytile = static_cast<int>(ymidt / ((yminpt + ymaxpt) / 2.f)) + 1;
			if (ytile <= 0) { ytile = 1; }
		}

		Vertex.reserve((size_t)(3 * 2 * ((xtile + 2) * (ytile + 2))));
		float xmin = 0.f;
		float xmax = xminpt;
		int xc = 0;
		for (int x = 0; x < xtile + 2; ++x) {
			float ymin = 0.f;
			float ymax = yminpt;
			int yc = 0;
			for (int y = 0; y < ytile + 2; ++y) {
				SetBox(xmin, ymin, xmax, ymax, xc, yc);
				//次
				ymin = ymax;
				ymax = TilingFlag ? (ymin + ymidt / static_cast<float>(ytile)) : ymaxt;
				if (y == 0) {
					yc = 1;
				}
				if (y == ytile) {
					ymax = 1.f;
					yc = 2;
				}
			}
			//次
			xmin = xmax;
			xmax = TilingFlag ? (xmin + xmidt / static_cast<float>(xtile)) : xmaxt;
			if (x == 0) {
				xc = 1;
			}
			if (x == xtile) {
				xmax = 1.f;
				xc = 2;
			}
		}
		DxLib::DrawPolygonIndexed2D(Vertex.data(), static_cast<int>(Vertex.size()), Index.data(), static_cast<int>(Index.size()) / 3, GrHandle, TransFlag ? TRUE : FALSE);
	}

	// ディレクトリ内のファイル走査
	static void GetFileNamesInDirectory(const char* pPath, std::vector<WIN32_FIND_DATA>* pData) noexcept {
		pData->clear();
		WIN32_FIND_DATA win32fdt;
		HANDLE hFind = FindFirstFile(pPath, &win32fdt);
		if (hFind != INVALID_HANDLE_VALUE) {
			do {
				if (win32fdt.cFileName[0] != '.') {
					pData->emplace_back(win32fdt);
				}

			} while (FindNextFile(hFind, &win32fdt));
		} // else{ return false; }
		FindClose(hFind);
	}


	static const int		BaseDPI = 96;
	static int GetDPI(void) noexcept {
		int DPI = BaseDPI;
		DxLib::GetMonitorDpi(NULL, &DPI);
		if (DPI == 0) {
			DPI = BaseDPI;
		}
		return DPI;
	}
}

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;

class Manager {
public:
	int ScreenWidth{};
	int ScreenHeight{};
	int BufferScreen{};
	LONGLONG	TickTime{ 0 };
	int UpdateTickCount{ 1 };

public:
	Manager() {
		DxLib::SetOutApplicationLogValidFlag(FALSE);
		//DxLib::SetUseCharCodeFormat(DX_CHARCODEFORMAT_UTF8);
		DxLib::ChangeWindowMode(TRUE);
		DxLib::SetGraphMode(kWindowWidth, kWindowHeight, 32);
		DxLib::SetUseDirectInputFlag(TRUE);
		DxLib::SetDirectInputMouseMode(TRUE);
		DxLib::SetWindowSizeChangeEnableFlag(FALSE, FALSE);
		DxLib::SetWaitVSyncFlag(false);

		DxLib::SetMainWindowText("test");

		DxLib::DxLib_Init();
		DxLib::SetSysCommandOffFlag(TRUE);
		DxLib::SetAlwaysRunFlag(TRUE);

		SetUseZBufferFlag(TRUE);									// Zバッファーを使う
		SetUseZBuffer3D(TRUE);										// 3DのZバッファーを使う
		SetWriteZBuffer3D(TRUE);									// 3DのZバッファーに書き込む

		ScreenWidth = GetSystemMetrics(SM_CXSCREEN);
		ScreenHeight = GetSystemMetrics(SM_CYSCREEN);

		DxLib::SetWindowPosition((ScreenWidth - kWindowWidth) / 2, (ScreenHeight - kWindowHeight) / 2);
		DxLib::SetWindowSize(kWindowWidth, kWindowHeight);

		BufferScreen = MakeScreen(kWindowWidth, kWindowHeight, FALSE);
	}
	~Manager() {
		DxLib::DxLib_End();
	}
public:
	void Start() {
		TickTime = DxLib::GetNowHiPerformanceCount();
	}
	void UpdateStart() {
		LONGLONG WaitTime = DxLib::GetNowHiPerformanceCount() - TickTime;
		LONGLONG EndFrame = 1000LL * 1000LL / static_cast<LONGLONG>(60);
		if (WaitTime > EndFrame) {
			UpdateTickCount = static_cast<int>(WaitTime / EndFrame);
			//UpdateTickCount = std::min(UpdateTickCount, 30);//3回(20FPS)未満は処理落ちさせる
			TickTime += UpdateTickCount * EndFrame;
		}
		else {
			UpdateTickCount = 0;
		}
	}

	void SetScreen() {
		DxLib::SetDrawScreen(BufferScreen);
		DxLib::ClearDrawScreen();
	}
	void Flip() {
		DxLib::SetDrawScreen(DX_SCREEN_BACK);
		DxLib::ClearDrawScreen();
		{
			DxLib::DrawExtendGraph(
				0, 0,
				kWindowWidth * Util::BaseDPI / Util::GetDPI(), kWindowHeight * Util::BaseDPI / Util::GetDPI(),
				BufferScreen, FALSE);
		}
		DxLib::ScreenFlip();
	}
};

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
