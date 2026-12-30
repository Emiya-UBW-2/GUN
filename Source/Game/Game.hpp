#pragma once

#include "../Util/SceneBase.hpp"

#include "../Obj/Obj.h"
#include "../Obj/Chara.h"

#include "../Util/PostPass.hpp"

#include <random>
#include <fstream>
#include <format>
class Grass {
	struct GrassInstance {
		Util::VECTOR3D rootPos;
		float rnd;
		float scale;
		float u0, u1;
	};

	std::vector<GrassInstance>   m_GrassList;
	std::vector<DxLib::VERTEX3D> m_GrassVertices;
	std::vector<unsigned int>    m_GrassIndices;
	Util::GraphHandle            m_GrassTex;
	float                        m_GrassTime = 0.f;
private:
	// 地形モデル(Map)の上面ポリゴンに草ポイントを散布し、.mqoファイルとして保存する
	void GenerateAndSaveGrassMqo(const std::string& outputMqoPath, const Util::MV1& Map, float grassPerSquareMeter = 4.0f, float maxSlopeCos = 0.7f) const {
		if (!Map.IsActive()) return;

		MV1SetupReferenceMesh(Map.get(), -1, TRUE);
		auto refMesh = MV1GetReferenceMesh(Map.get(), -1, TRUE);

		struct GroundTri {
			Util::VECTOR3D p0, p1, p2;
			float area;
		};
		std::vector<GroundTri> groundTris;
		groundTris.reserve(refMesh.PolygonNum);

		// 1. 地形メッシュから上向き（地面）の三角形と面積を抽出
		for (int i = 0; i < refMesh.PolygonNum; ++i) {
			const auto& poly = refMesh.Polygons[i];
			Util::VECTOR3D p0 = refMesh.Vertexs[poly.VIndex[0]].Position;
			Util::VECTOR3D p1 = refMesh.Vertexs[poly.VIndex[1]].Position;
			Util::VECTOR3D p2 = refMesh.Vertexs[poly.VIndex[2]].Position;

			Util::VECTOR3D e1 = p1 - p0;
			Util::VECTOR3D e2 = p2 - p0;
			Util::VECTOR3D crossVec = Util::VECTOR3D::Cross(e1, e2);
			float twiceArea = crossVec.magnitude();
			if (twiceArea <= 1e-5f) continue;

			Util::VECTOR3D normal = crossVec / twiceArea;
			// 法線Yが閾値以上（坂道や壁・天井を除外）
			if (normal.y < maxSlopeCos) continue;

			groundTris.push_back({ p0, p1, p2, twiceArea * 0.5f });
		}
		MV1TerminateReferenceMesh(Map.get(), -1, TRUE);

		if (groundTris.empty()) return;

		// 2. 面積に応じて各三角形上に草の根元座標をランダム散布
		std::mt19937 rng(12345); // 再現性を持たせる場合は固定シード、毎回変える場合は std::random_device{}()
		std::uniform_real_distribution<float> dist01(0.0f, 1.0f);

		// Scale3DRate (1mあたりの長さ) を考慮して面積を平方メートル換算
		const float invSqScale = 1.0f / (Scale3DRate * Scale3DRate);
		std::vector<Util::VECTOR3D> grassPositions;

		for (const auto& tri : groundTris) {
			float areaM2 = tri.area * invSqScale;
			float expectedCount = areaM2 * grassPerSquareMeter;
			int count = static_cast<int>(expectedCount);
			// 小数部分は確率で1本追加（小さなポリゴンにも偏りなく生えるようにする）
			if (dist01(rng) < (expectedCount - static_cast<float>(count))) {
				++count;
			}

			for (int c = 0; c < count; ++c) {
				float r1 = dist01(rng);
				float r2 = dist01(rng);
				float sqrtR1 = std::sqrt(r1);
				float w0 = 1.0f - sqrtR1;
				float w1 = sqrtR1 * (1.0f - r2);
				float w2 = sqrtR1 * r2;

				Util::VECTOR3D pos = tri.p0 * w0 + tri.p1 * w1 + tri.p2 * w2;
				grassPositions.push_back(pos);
			}
		}

		// 3. Metasequoia (.mqo) 形式で書き出し（1草あたり微小三角形1枚）
		std::filesystem::path outPath(outputMqoPath);
		if (outPath.has_parent_path()) {
			std::filesystem::create_directories(outPath.parent_path());
		}

		std::ofstream ofs(outputMqoPath);
		if (!ofs.is_open()) return;

		ofs << "Metasequoia Document\n";
		ofs << "Format Text Ver 1.0\n\n";
		ofs << "Material 1 {\n";
		ofs << "\t\"grass_emitter\" col(0.200 0.800 0.200 1.000) dif(0.800) amb(0.600) emi(0.000) spc(0.000) power(5.00)\n";
		ofs << "}\n";
		ofs << "Object \"GrassPoints\" {\n";
		ofs << "\tvisible 15\n";
		ofs << "\tlocking 0\n";
		ofs << "\tshading 1\n";
		ofs << "\tfacet 59.5\n";
		ofs << "\tcolor 0.200 0.800 0.200\n";
		ofs << "\tcolor_type 0\n";

		const size_t vertCount = grassPositions.size() * 3;
		ofs << "\tvertex " << vertCount << " {\n";
		// 重心計算で元の pos に戻るよう正三角形の3頂点を配置（DxLib<->MQOのX反転に合わせる場合は -p.x）
		const float r = 0.05f * Scale3DRate;
		for (const auto& p : grassPositions) {
			float x = p.x; // DxLib読込時にX軸反転される仕様に合わせる（不要なら p.x に変更）
			float y = p.y;
			float z = -p.z;
			ofs << std::format("\t\t{:.4f} {:.4f} {:.4f}\n", x, y, z + r);
			ofs << std::format("\t\t{:.4f} {:.4f} {:.4f}\n", x - r * 0.866f, y, z - r * 0.5f);
			ofs << std::format("\t\t{:.4f} {:.4f} {:.4f}\n", x + r * 0.866f, y, z - r * 0.5f);
		}
		ofs << "\t}\n";

		const size_t faceCount = grassPositions.size();
		ofs << "\tface " << faceCount << " {\n";
		for (size_t i = 0; i < faceCount; ++i) {
			size_t b = i * 3;
			ofs << std::format("\t\t3 V({} {} {}) M(0)\n", b, b + 1, b + 2);
		}
		ofs << "\t}\n";
		ofs << "}\n";
		ofs << "Eof\n";
	}
public:
	Grass() {}
	virtual ~Grass() {}
public:
	void Load() {
		{
			Util::MV1 Map;
			Util::MV1::Load("data/Grass/grassbase.mqo", &Map);
			GenerateAndSaveGrassMqo("data/Grass/grass_ground.mqo", Map, 4.0f);
		}
		m_GrassTex.Load("data/Grass/branch.dds");
		{
			Util::MV1 emitterMesh;
			Util::MV1::Load("data/Grass/grass_ground.mqo", &emitterMesh);
			MV1SetupReferenceMesh(emitterMesh.get(), -1, TRUE);
			auto refMesh = MV1GetReferenceMesh(emitterMesh.get(), -1, TRUE);

			m_GrassList.clear();
			m_GrassList.reserve(refMesh.PolygonNum);
			m_GrassVertices.resize(static_cast<size_t>(refMesh.PolygonNum) * 4);
			m_GrassIndices.clear();
			m_GrassIndices.reserve(static_cast<size_t>(refMesh.PolygonNum) * 6);

			for (int i = 0; i < refMesh.PolygonNum; ++i) {
				const auto& poly = refMesh.Polygons[i];
				VECTOR p0 = refMesh.Vertexs[poly.VIndex[0]].Position;
				VECTOR p1 = refMesh.Vertexs[poly.VIndex[1]].Position;
				VECTOR p2 = refMesh.Vertexs[poly.VIndex[2]].Position;

				GrassInstance inst{};
				inst.rootPos = Util::VECTOR3D(VAdd(VAdd(p0, p1), p2)) / 3.0f;
				inst.rnd = static_cast<float>((i * 73 + 19) % 100) / 100.0f;
				inst.scale = 0.75f + (static_cast<float>((i * 37 + 11) % 100) / 100.0f) * 0.5f;
				bool flipU = (i % 2 == 0);
				inst.u0 = flipU ? 1.0f : 0.0f;
				inst.u1 = flipU ? 0.0f : 1.0f;
				m_GrassList.push_back(inst);

				const float cu[4] = { inst.u0, inst.u1, inst.u0, inst.u1 };
				const float cv[4] = { 1.0f,    1.0f,    0.0f,    0.0f };
				for (int v = 0; v < 4; ++v) {
					auto& vert = m_GrassVertices[static_cast<size_t>(i) * 4 + static_cast<size_t>(v)];
					vert.norm = Util::VECTOR3D::up().get();
					vert.dif = (v < 2) ? GetColorU8(190, 200, 190, 255) : GetColorU8(255, 255, 255, 255);
					vert.spc = GetColorU8(0, 0, 0, 0);
					vert.u = cu[v];
					vert.v = cv[v];
				}

				DWORD baseIdx = static_cast<DWORD>(i * 4);
				m_GrassIndices.push_back(baseIdx + 0);
				m_GrassIndices.push_back(baseIdx + 1);
				m_GrassIndices.push_back(baseIdx + 2);
				m_GrassIndices.push_back(baseIdx + 2);
				m_GrassIndices.push_back(baseIdx + 1);
				m_GrassIndices.push_back(baseIdx + 3);
			}
			MV1TerminateReferenceMesh(emitterMesh.get(), -1, TRUE);
		}
	}
	void Update(const Util::VECTOR3D& camPos) {
		if (!m_GrassList.empty()) {
			m_GrassTime += 1.f / 60.f;
			const Util::VECTOR3D upVec = Util::VECTOR3D::up();
			const Util::VECTOR2D windDir = Util::VECTOR2D::vget(0.707f, 0.707f);
			const float windPower = 0.25f;
			const float baseSize = 0.8f * Scale3DRate;

			for (size_t i = 0; i < m_GrassList.size(); ++i) {
				const auto& g = m_GrassList[i];
				const float width = baseSize * g.scale;
				const float height = baseSize * 1.25f * g.scale;

				Util::VECTOR3D toCam = camPos - g.rootPos;
				toCam.y = 0.0f;
				toCam = (toCam.sqrMagnitude() < 1e-6f) ? Util::VECTOR3D::forward() : toCam.normalized();
				Util::VECTOR3D rightVec = Util::VECTOR3D::Cross(upVec, toCam).normalized();

				float phase = m_GrassTime * 2.5f + (g.rootPos.x * windDir.x + g.rootPos.z * windDir.y) * 0.5f + g.rnd * 6.283185f;
				float rawWave = std::sinf(phase) * 0.7f + std::sinf(phase * 2.1f) * 0.3f;
				float sideFactor = windDir.x * rightVec.x + windDir.y * rightVec.z;
				float swayAmount = rawWave * windPower * (sideFactor * 0.7f + 0.3f);

				Util::VECTOR3D swayOffset = rightVec * (swayAmount * height);
				float bendDrop = std::fabsf(swayAmount) * height * 0.25f;

				Util::VECTOR3D halfW = rightVec * (width * 0.5f);
				Util::VECTOR3D topCenter = g.rootPos + upVec * (height - bendDrop) + swayOffset;

				m_GrassVertices[i * 4 + 0].pos = (g.rootPos - halfW).get();
				m_GrassVertices[i * 4 + 1].pos = (g.rootPos + halfW).get();
				m_GrassVertices[i * 4 + 2].pos = (topCenter - halfW).get();
				m_GrassVertices[i * 4 + 3].pos = (topCenter + halfW).get();
			}
		}
	}
	void Draw() {
		DxLib::SetDrawAlphaTest(DX_CMP_GREATER, 128);
		DxLib::DrawPolygon32bitIndexed3D(
			m_GrassVertices.data(),
			static_cast<int>(m_GrassVertices.size()),
			m_GrassIndices.data(),
			static_cast<int>(m_GrassIndices.size() / 3),
			m_GrassTex.get(),
			TRUE
		);
		DxLib::SetDrawAlphaTest(-1, 0);
	}
	void Dispose() {
	}
};

class WaveTex {
public:
	int xsize = 1024;
	int ysize = 1024;

	Util::Shader2DController m_Shader;
	Util::Shader2DController m_Shader2;

	std::array<Util::ScreenHandle, 3> m_PrevBufferHandle{};
	Util::ScreenHandle m_WaveNormalHandle;
	Util::ScreenHandle m_WaveWallHandle;
	Util::ScreenHandle m_WaveObjHandle;

	Util::MV1 m_Map;
public:
	const auto& GetWaveMormalTex() const { return m_WaveNormalHandle; }
public:
	void Init() {
		m_Shader.Init("data/Wave/WavePS.pso");
		m_Shader2.Init("data/Wave/NormalMapPS.pso");
		for (auto& g : m_PrevBufferHandle) {
			g.Make(xsize, ysize, true);
		}
		{
			Util::GraphHandle PresetHandle;
			PresetHandle.Load("data/Wave/Preset.bmp");
			m_PrevBufferHandle[0].SetDraw_Screen();
			{
				SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
				PresetHandle.DrawGraph(0, 0, false);
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			}
			m_PrevBufferHandle[1].SetDraw_Screen();
			{
				SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
				PresetHandle.DrawGraph(0, 0, false);
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			}
			m_PrevBufferHandle[2].SetDraw_Screen();
			{
				SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
				PresetHandle.DrawGraph(0, 0, false);
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			}
			PresetHandle.Dispose();
		}
		m_WaveNormalHandle.Make(xsize, ysize, false);
		m_WaveWallHandle.Make(xsize, ysize, true);
		m_WaveObjHandle.Make(xsize, ysize, true);

		Util::MV1::Load("data/Model/Map/model.mv1", &m_Map);

		m_WaveWallHandle.SetDraw_Screen();
		SetupCamera_Ortho(800.f);
		SetCameraNearFar(1.f, 50.f - 0.6f);
		SetCameraPositionAndTargetAndUpVec(Util::VECTOR3D::vget(0.0f, 50.f, -280.0f).get(), Util::VECTOR3D::vget(0.0f, 0.0f, -280.0f).get(), Util::VECTOR3D::vget(0.0f, 0.0f, 1.0f).get());
		{
			SetUseLighting(FALSE);
			m_Map.DrawModel();
			SetUseLighting(TRUE);
		}
	}
	void AddWave(Util::VECTOR3D Point, float radius, float power01) const {
		Point.y = 0.f;
		int Power = static_cast<int>(255.f * std::clamp(power01, 0.f, 1.f));
		m_WaveObjHandle.SetDraw_Screen(false);
		SetupCamera_Ortho(800.f);
		SetCameraNearFar(1.f, 50.f - 0.6f);
		SetCameraPositionAndTargetAndUpVec(
			Util::VECTOR3D::vget(0.0f, 50.f, -280.0f).get(),
			Util::VECTOR3D::vget(0.0f, 0.0f, -280.0f).get(),
			Util::VECTOR3D::vget(0.0f, 0.0f, 1.0f).get());
		{
			SetUseLighting(FALSE);
			DrawSphere3D(Point.get(), radius, 8,
				GetColor(Power, 0, 0), GetColor(Power, 0, 0), TRUE);
			SetUseLighting(TRUE);
		}
	}
	void Update() {
		{
			//前までの画面を保持
			for (int i = 0; i < 2; i++) {
				m_PrevBufferHandle[i].SetDraw_Screen();
				{
					m_PrevBufferHandle[static_cast<size_t>(i) + 1].DrawGraph(0, 0, true);
				}
			}
			m_PrevBufferHandle[1].SetDraw_Screen(false);
			{
				//オブジェクト書き込み
				SetDrawBright(255, 0, 0);
				m_WaveObjHandle.DrawGraph(0, 0, TRUE);

				DrawBox(3, 3, xsize - 3, ysize - 3, GetColor(255, 0, 0), FALSE);
				//地形を書き込み
				SetDrawBright(0, 0, 0);
				m_WaveWallHandle.DrawGraph(0, 0, TRUE);
				SetDrawBright(255, 255, 255);
			}
			m_PrevBufferHandle[2].SetDraw_Screen();
			{
				m_Shader.SetDispSize(xsize, ysize);
				m_PrevBufferHandle[0].SetUseTextureToShader(0);
				m_PrevBufferHandle[1].SetUseTextureToShader(1);
				m_Shader.Draw();
				SetUseTextureToShader(0, -1);
				SetUseTextureToShader(1, -1);
			}
			m_WaveObjHandle.SetDraw_Screen();
		}
		m_PrevBufferHandle[2].GraphFilter(DX_GRAPH_FILTER_GAUSS, 8, 16);
		//法線マップへの変換
		m_WaveNormalHandle.SetDraw_Screen();
		{
			m_Shader2.SetDispSize(xsize, ysize);
			m_PrevBufferHandle[2].SetUseTextureToShader(0);
			m_Shader2.Draw();
			SetUseTextureToShader(0, -1);
		}
		//現段階の波形の保存
		/*
		if (CheckHitKey(KEY_INPUT_SPACE) != 0) {
			m_PrevBufferHandle[2].SetDraw_Screen(false);
			SaveDrawScreenToBMP(0, 0, xsize, ysize, "data/Wave/Preset.bmp");
		}
		//*/
	}
	void Dispose() {
		m_Shader.Dispose();
		m_Shader2.Dispose();
		for (auto& g : m_PrevBufferHandle) {
			g.Dispose();
		}
		m_WaveNormalHandle.Dispose();
		m_WaveWallHandle.Dispose();
		m_WaveObjHandle.Dispose();
	}
};

struct FlareElement {
	Util::GraphHandle* graphHandle;   // 画像ハンドル
	float posRatio;    // 配置位置（1.0 = 太陽の位置, 0.0 = 画面中央, -0.5 = 中央を挟んで反対側）
	float scale;       // 拡大率
	int r, g, b;       // 色調
	int baseAlpha;     // 基本の不透明度 (0〜255)
};

class Game :public SceneBase {
	Chara chara;
	Grass grass;
	WaveTex waveTex;
	Util::MV1 m_SkyBox;
	Util::MV1 m_Map;
	Util::MV1 m_FootCol;
	Util::MV1 m_detailCol;

	int WaterCounter{};
	// カメラ・マウス・フレーム再生状態
	bool m_IsCameraRotating = false;
	float m_XRad = 0.f, m_YRad = 0.f;

	Util::GraphHandle sunCoreGraph{};      // 太陽本体＋放射状の光芒テクスチャ
	Util::GraphHandle ringGraph{};
	Util::GraphHandle hexGraph{};
	std::vector<FlareElement> flareElements;
	float currentFlareAlpha = 0.0f; // フェードイン・アウト用の現在値
private:
	void DrawSunAndLensFlare(Util::VECTOR3D sunDir, const Util::MV1& stageModelHandle) {
		sunDir = sunDir.normalized();
		Util::VECTOR3D camPos = GetCameraPosition();
		Util::VECTOR3D camTarget = GetCameraTarget();
		Util::VECTOR3D camDir = (camTarget - camPos).normalized();

		// カメラが太陽方向を向いているか判定（内積）
		float dot = Util::VECTOR3D::Dot(camDir, sunDir);
		if (dot <= 0.0f) return; // カメラの背後にある場合は描画しない

		// 太陽の3D座標（カメラから十分遠い位置に配置）
		float sunDist = 10000.0f;
		Util::VECTOR3D sunWorldPos = camPos + sunDir * sunDist;

		// --- 1. 太陽本体（3Dビルボード）の描画 ---
		float glareFactor = powf(dot, 6.0f); // 正面を向くほど急激に強くなる

		SetUseZBuffer3D(TRUE);
		SetWriteZBuffer3D(FALSE); // 空の奥に描画するためZ書き込みオフ
		SetDrawBlendMode(DX_BLENDMODE_ADD, (int)((180 + 75 * glareFactor) * 0.5f));

		DrawBillboard3D(
			sunWorldPos.get(),
			0.5f, 0.5f,
			2500.0f + 1500.0f * glareFactor, // 正面を向くと巨大化
			0.f,
			sunCoreGraph.get(),
			TRUE
		);

		// --- 2. 遮蔽判定（太陽が建物の陰に隠れているか） ---
		bool isVisible = true;
		// 画面外に出すぎていないかチェック
		Util::VECTOR3D sunScreenPos = ConvWorldPosToScreenPos(sunWorldPos.get());
		if (sunScreenPos.z <= 0.0f || sunScreenPos.z >= 1.0f) {
			isVisible = false;
		}
		else if (stageModelHandle.IsActive()) {
			// カメラから太陽方向へレイを飛ばし、障害物に当たったら隠れているとみなす
			if (stageModelHandle.CollCheck_Line(camPos, sunWorldPos).HitFlag == TRUE) {
				isVisible = false;
			}
		}

		// 見え隠れに応じてアルファ値を滑らかに補間（パッと消えるのを防ぐ）
		float targetAlpha = isVisible ? powf(dot, 3.0f) : 0.0f;
		currentFlareAlpha += (targetAlpha - currentFlareAlpha) * 0.15f;

		if (currentFlareAlpha <= 0.01f) {
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			SetWriteZBuffer3D(TRUE);
			return;
		}

		// --- 3. レンズフレア（2D描画） ---
		Util::VECTOR3D screenCenter = Util::VECTOR3D::vget(kWindowWidth * 0.5f, kWindowHeight * 0.5f, 0.0f);
		// 画面中央から太陽へのベクトル
		Util::VECTOR3D centerToSun = sunScreenPos -screenCenter;

		for (const auto& elem : flareElements) {
			// 比率に応じて直線上に配置
			Util::VECTOR3D flarePos = screenCenter + centerToSun * elem.posRatio;

			int alpha = (int)(elem.baseAlpha * currentFlareAlpha);
			SetDrawBright(elem.r, elem.g, elem.b);
			SetDrawBlendMode(DX_BLENDMODE_ADD, alpha);

			DrawRotaGraphF(
				flarePos.x,
				flarePos.y,
				elem.scale * (0.8f + 0.4f * glareFactor) * 0.25f, // 太陽を直視すると少し大きくなる
				0.0f,
				elem.graphHandle->get(),
				TRUE
			);
		}

		// 描画設定を元に戻す
		SetDrawBright(255, 255, 255);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		SetWriteZBuffer3D(TRUE);
	}
public:
	Game() {}
	virtual ~Game() {}
public:
	void Load() override {
		chara.LoadChara();
		//マップロード
		Util::MV1::Load("data/Model/Map/model.mv1", &m_Map);
		m_Map.SetMaterialDrawAlphaTest(1, true, DX_CMP_GREATER, 128);
		Util::MV1::Load("data/Model/Map/footcol.mv1", &m_FootCol);
		m_FootCol.SetupCollInfo();
		Util::CollisionStack::Instance()->Add(&m_FootCol, 0);

		Util::MV1::Load("data/Model/Map/detailcol.mv1", &m_detailCol);
		m_detailCol.SetupCollInfo();
		Util::CollisionStack::Instance()->Add(&m_detailCol, 1);

		Util::MV1::Load("data/Model/SkyBox/model.mv1", &m_SkyBox);

		grass.Load();

		waveTex.Init();
		{
			int TexIndex = MV1GetTextureNum(m_Map.get());
			MV1AddTextureGraphHandle(m_Map.get(), "Normal", waveTex.GetWaveMormalTex().get(), FALSE);
			MV1SetMaterialNormalMapTexture(m_Map.get(), 2, TexIndex);
		}

		sunCoreGraph.Load("data/sun_glare.png");
		ringGraph.Load("data/flare_ring.png");
		hexGraph.Load("data/flare_hex.png");

		// 太陽から画面中央を通って反対側へ並ぶように設定
		flareElements = {
			{ &ringGraph,  0.6f, 0.8f, 255, 220, 180, 120 },
			{ &hexGraph,   0.3f, 0.4f, 180, 255, 200, 100 },
			{ &hexGraph,  -0.2f, 0.6f, 150, 200, 255, 130 },
			{ &ringGraph, -0.5f, 1.2f, 255, 180, 150, 90  },
			{ &hexGraph,  -0.9f, 0.5f, 200, 220, 255, 150 }
		};
	}
	void StartUpdate() override {
		chara.Init();
		Util::KeyParam::Instance()->SetFixedMouse(true);
		Util::KeyParam::Instance()->SetFixedMouse(false);

		Util::VECTOR3D LightVec = Util::VECTOR3D::vget(-0.3f, -0.5f, 0.3f).normalized();

		auto* PostPassParts = Util::PostPassEffect::Instance();
		PostPassParts->SetShadowScale(1.f);
		PostPassParts->SetAmbientLight(LightVec);

		//DoF
		PostPassParts->SetDoFNearFar(
			(Scale3DRate * 0.35f), Scale3DRate * 5.0f,
			(Scale3DRate * 0.15f), Scale3DRate * 30.0f);

		PostPassParts->SetGodRayPer(0.5f);


		SetLightEnable(true);
		SetLightDirection(LightVec.get());

		SetLightAmbColor(GetColorF(1.f, 1.f, 1.f, 1.0f));
		SetLightDifColor(GetColorF(1.0f, 1.0f, 1.0f, 1.0f));
	}
	void UpdateSub() override {
		waveTex.Update();
		// キャラクター更新
		chara.Update();

		++WaterCounter;
		if (chara.model.GetMatrix().pos().y < 0.58f) {
			if ((WaterCounter % 30) == 0) {
				waveTex.AddWave(chara.model.GetMatrix().pos(), 2.f, 1.f);
			}
		}

		//脚の位置の水面効果
		if (chara.GetLFootOnGroundSwitchOn()) {
			waveTex.AddWave(chara.GetBoneWorldMat(CharaBone::LeftLeg3).pos() + chara.GetBoneWorldMat(CharaBone::LeftLeg3).zvec2() * (0.3f * Scale3DRate), 2.f, 1.f);
			waveTex.AddWave(chara.GetBoneWorldMat(CharaBone::LeftLeg3).pos(), 1.f, 1.f);
		}
		if (chara.GetRFootOnGroundSwitchOn()) {
			waveTex.AddWave(chara.GetBoneWorldMat(CharaBone::RightLeg3).pos() + chara.GetBoneWorldMat(CharaBone::RightLeg3).zvec2() * (0.3f * Scale3DRate), 2.f, 1.f);
			waveTex.AddWave(chara.GetBoneWorldMat(CharaBone::RightLeg3).pos(), 1.f, 1.f);
		}

		if (GetRand(100) > 50) {
			waveTex.AddWave(Util::VECTOR3D::vget(Util::GetRandf(400.f), 0.f, -(300.f + Util::GetRandf(100.f))), 10.f, 0.25f);
		}
		//カメラ更新
		{
			Util::Matrix4x4 CamMat = chara.GetCamMat();
			m_Camera3D.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			//m_Camera3D.SetCamPos(CamMat.pos() + Util::VECTOR3D::right() * (2.f * Scale3DRate), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			m_Camera3D.SetCamInfo(Util::deg2rad((90.f - chara.GetGunReverseFov()) * 90.f / 90.f), Scale3DRate * 0.03f, Scale3DRate * 50.f);
			auto CamShake = chara.PopCamShake();
			if (CamShake.first > 0.f) {
				m_Camera3D.SetCamShake(CamShake.first, CamShake.second);
			}
		}
		// 影をセット
		auto* PostPassParts = Util::PostPassEffect::Instance();
		//PostPassParts->SetShadowFarChange();
		//
		grass.Update(m_Camera3D.GetCameraForDraw().GetCamPos());
		//
		{
			PostPassParts->SetScopeParam().m_IsActive = false;
			PostPassParts->SetScopeParam().m_Radius = false;
			PostPassParts->SetScopeParam().m_Zoom = 4.f;
			PostPassParts->SetScopeParam().m_Xpos = 0.f;
			PostPassParts->SetScopeParam().m_Ypos = static_cast<float>(kWindowHeight) - 0.f;
		}
		clsDx();
		printfDx("fps %5.2f\n", GetFPS());
		printfDx("ammo %d / %d\n", chara.m_AmmoCount, chara.GetAmmoLimit());
	}
	void DrawBG() override {
		SetFogEnable(FALSE);
		SetVerticalFogEnable(FALSE);
		SetUseLighting(false);
		m_SkyBox.DrawModel();
		SetUseLighting(true);
	}
	void Draw() override {
		chara.Draw();
		m_Map.DrawModel();
		grass.Draw();

		SetFogEnable(TRUE);
		SetFogMode(DX_FOGMODE_LINEAR);
		SetFogColor(127, 157, 177);
		SetFogStartEnd(20.0f * Scale3DRate, 100.0f * Scale3DRate);

		SetVerticalFogEnable(TRUE);
		SetVerticalFogMode(DX_FOGMODE_LINEAR);
		SetVerticalFogColor(77, 57, 27);
		SetVerticalFogStartEnd(0.5f, -2.f);

		auto* PostPassParts = Util::PostPassEffect::Instance();
		DrawSunAndLensFlare((PostPassParts->GetAmbientLightVec() * -1.f).get(), m_detailCol);
	}
	void DrawShadow() override {
		chara.Draw();
	}
	void DrawShadowRigid() override {
		m_Map.DrawModel();
		grass.Draw();
	}
	void Dispose() override {
		waveTex.Dispose();
	}
};
