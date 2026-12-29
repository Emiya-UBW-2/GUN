#pragma once

#include "../Util/SceneBase.hpp"

#include "../Obj/Obj.h"
#include "../Obj/Chara.h"

#include "../Util/PostPass.hpp"

#include <random>
#include <fstream>
#include <format>

class Game :public SceneBase {
	Chara chara;
	Util::MV1 m_SkyBox;
	Util::MV1 m_Map;


	// カメラ・マウス・フレーム再生状態
	int m_PrevMouseX = 0, m_PrevMouseY = 0;
	bool m_IsCameraRotating = false;
	float m_XRad = 0.f, m_YRad = 0.f;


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
	Game() {}
	virtual ~Game() {}
public:
	void Load() override {
		chara.LoadChara();
		//マップロード
		Util::MV1::Load("data/Model/Map/model.mv1", &m_Map);
		m_Map.SetMaterialDrawAlphaTest(1, true, DX_CMP_GREATER, 128);
		Util::MV1::Load("data/Model/SkyBox/model.mv1", &m_SkyBox);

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
			m_GrassVertices.resize(refMesh.PolygonNum * 4);
			m_GrassIndices.clear();
			m_GrassIndices.reserve(refMesh.PolygonNum * 6);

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
					auto& vert = m_GrassVertices[i * 4 + v];
					vert.norm = VGet(0.0f, 1.0f, 0.0f);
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
	void StartUpdate() override {
		chara.Init();
		Util::KeyParam::Instance()->SetFixedMouse(true);
		Util::KeyParam::Instance()->SetFixedMouse(false);

		Util::VECTOR3D LightVec = Util::VECTOR3D::vget(-0.3f, -0.5f, -0.3f).normalized();

		auto* PostPassParts = Util::PostPassEffect::Instance();
		PostPassParts->SetShadowScale(0.5f);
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
		// キャラクター更新
		chara.Update();
		//カメラ更新
		{
			Util::Matrix4x4 CamMat = chara.GetCamMat();
			m_Camera3D.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
			m_Camera3D.SetCamInfo(Util::deg2rad((120.f - chara.GetGunReverseFov()) * 90.f / 90.f), Scale3DRate * 0.03f, Scale3DRate * 50.f);
			auto CamShake = chara.PopCamShake();
			if (CamShake.first > 0.f) {
				m_Camera3D.SetCamShake(CamShake.first, CamShake.second);
			}
		}
		// 影をセット
		auto* PostPassParts = Util::PostPassEffect::Instance();
		//PostPassParts->SetShadowFarChange();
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

		if (!m_GrassList.empty()) {
			m_GrassTime += 1.f / 60.f;
			const Util::VECTOR3D camPos = m_Camera3D.GetCameraForDraw().GetCamPos();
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
	void DrawBG() override {
		SetUseLighting(false);
		m_SkyBox.DrawModel();
		SetUseLighting(true);
	}
	void Draw() override {
		chara.Draw();
		m_Map.DrawModel();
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
	void DrawShadow() override {
		chara.Draw();
		m_Map.DrawModel();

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
	void Dispose() override {
	}
};
