#include "Game.hpp"
#include "../Util/MV1.hpp"

void Game::UpdateSub() {
	auto* PostPassParts = Util::PostPassEffect::Instance();
	Util::KeyParam::Instance()->SetFixedMouse(DxLib::GetWindowActiveFlag());

	m_backGround->Update(m_Camera3D.GetCameraForDraw().GetCamPos());
	ObjectPool::Instance()->Update();
	//物理移動をまとめて反映
	chara.pos = m_pChara->model.GetMatrix().pos();
	chara.radius = Util::PLAYER_HIT_WIDTH;
	chara.height = Util::PLAYER_HIT_HEIGHT;
	chara.mass = 1000.0f; // キャラを十分に重くして移動を妨げないようにする

	// ヘルパー：BreakableObject から ChairOBB を構築
	auto makeChairOBB = [](BreakableObject* obj) -> Util::ChairOBB {
		Util::ChairOBB obb;
		obb.mat = obj->m_Mat;
		obb.minPos = obj->col.GetMeshMinPosition(0); // ローカル最小座標
		obb.maxPos = obj->col.GetMeshMaxPosition(0); // ローカル最大座標
		obb.mass = 0.1f; // 椅子は軽くする（ベンチ等重いものだけ 2.0f 等に変えてもOK）
		return obb;
		};

	// ヘルパー：OBBの適用と同時に変化量を速度・角速度（慣性）へ加算
	auto applyChairOBBWithImpulse = [](BreakableObject* obj, const Util::ChairOBB& oldObb, const Util::ChairOBB& newObb) {
		Util::VECTOR3D deltaPos = newObb.GetWorldCenter() - oldObb.GetWorldCenter();
		float oldY = 0.0f, newY = 0.0f;
		oldObb.mat.rotation().GetRadian(nullptr, &oldY, nullptr);
		newObb.mat.rotation().GetRadian(nullptr, &newY, nullptr);
		float deltaRotY = Util::AngleRange180(newY - oldY);

		obj->SetMatrix(newObb.mat);
		obj->AddPushImpulse(deltaPos, deltaRotY);
		};

	auto& breakableList = Util::BreakableObjectStack::Instance()->GetList();
	const int ITERATIONS = 3;
	for (int iter = 0; iter < ITERATIONS; ++iter) {
		// 1. キャラ vs 椅子
		for (size_t loop = 0; loop < breakableList.size(); ++loop) {
			auto& obj = breakableList[loop];
			if (!obj || obj->GetIsBreaking()) { continue; }
			Util::ChairOBB oldObb = makeChairOBB(obj);
			Util::ChairOBB tmp = oldObb;
			if (Util::ResolveCharChairSweptCollision(chara, tmp)) {
				applyChairOBBWithImpulse(obj, oldObb, tmp);
			}
		}
		// 2. 椅子 vs 椅子（総当たり）
		for (size_t loop = 0; loop < breakableList.size(); ++loop) {
			auto& obj = breakableList[loop];
			if (!obj || obj->GetIsBreaking()) { continue; }
			Util::ChairOBB oldA = makeChairOBB(obj);
			Util::ChairOBB tmp = oldA;
			bool movedA = false;
			for (size_t loop2 = loop + 1; loop2 < breakableList.size(); ++loop2) {
				auto& obj2 = breakableList[loop2];
				if (!obj2 || obj2->GetIsBreaking()) { continue; }
				Util::ChairOBB oldB = makeChairOBB(obj2);
				Util::ChairOBB tmp2 = oldB;
				if (Util::ResolveOBBCollision(tmp, tmp2)) {
					movedA = true;
					applyChairOBBWithImpulse(obj2, oldB, tmp2);
				}
			}
			if (movedA) {
				applyChairOBBWithImpulse(obj, oldA, tmp);
			}
		}
		// 3. 椅子 vs マップ壁
		for (size_t loop = 0; loop < breakableList.size(); ++loop) {
			auto& obj = breakableList[loop];
			if (!obj || obj->GetIsBreaking()) { continue; }
			Util::ChairOBB tmp = makeChairOBB(obj);
			if (Util::col_wall_obb(tmp, Util::CollisionStack::Instance()->GetList())) {
				obj->SetMatrix(tmp.mat);
				// 壁に当たってこれ以上動けない椅子からはキャラ側を押し戻す
				//tmp.mass = 0.0f;
				//Util::ResolveCharChairSweptCollision(chara, tmp);
			}
		}
	}


	// 押し戻しでキャラ座標が変わった場合、モデル行列を更新
	if ((chara.pos - m_pChara->model.GetMatrix().pos()).sqrMagnitude() > 1e-8f) {
		m_pChara->model.SetMatrix(m_pChara->model.GetMatrix().rotation() * Util::Matrix4x4::Mtrans(chara.pos));
		m_pChara->FlipEyeMatrix();
	}
	chara.prevPos = chara.pos;
	//カメラ更新
	constexpr float maxCamZoom = 1.8f;		// カメラ側は最大 1.8倍 相当までFoVを絞る（周辺視野が潰れすぎないバランス）
	const float camZoom = Util::Lerp(1.0f, std::min(m_pChara->GetScopeZoom(), maxCamZoom), m_pChara->GetADSPer());
	{
		Util::Matrix4x4 CamMat = m_pChara->GetCamMat();
		m_Camera3D.SetCamPos(CamMat.pos(), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());
		//m_Camera3D.SetCamPos(CamMat.pos() - Util::VECTOR3D::right() * (2.f * Scale3DRate), (CamMat.pos() + CamMat.zvec2()), CamMat.yvec());

		// カメラFoV反映
		const float baseFovDeg = 120.f;
		const float effectiveFovDeg = baseFovDeg / camZoom;
		m_Camera3D.SetCamInfo(
			Util::deg2rad((90.f - m_pChara->GetGunReverseFov()) * effectiveFovDeg / 90.f),
			Scale3DRate * 0.03f,
			Scale3DRate * 50.f
		);

		// DoFも倍率に連動して遠景のピントを遠くへ逃がす
		PostPassParts->SetDoFNearFar(
			Util::Lerp(Scale3DRate * 0.15f, Scale3DRate * 0.45f, m_pChara->GetADSPer()),
			Util::Lerp(Scale3DRate * 25.0f, Scale3DRate * 250.0f, m_pChara->GetADSPer()),
			Util::Lerp(Scale3DRate * 0.05f, Scale3DRate * 0.30f, m_pChara->GetADSPer()),
			Util::Lerp(Scale3DRate * 30.0f, Scale3DRate * 300.0f, m_pChara->GetADSPer())
		);

		auto CamShake = m_pChara->PopCamShake();
		if (CamShake.first > 0.f) {
			m_Camera3D.SetCamShake(CamShake.first, CamShake.second);
		}
	}
	{
		if (true) {
			if (!m_Effect.IsPlayLoopEffect((Util::EffectControl::EffectID)Effect::ef_dust)) {
				this->m_EffectPos = m_Camera3D.GetCameraForDraw().GetCamPos();
				m_Effect.SetLoop((Util::EffectControl::EffectID)Effect::ef_dust, this->m_EffectPos);
			}
			else {
				Util::Easing(&this->m_EffectPos, m_Camera3D.GetCameraForDraw().GetCamPos(), 0.95f);
				m_Effect.Update_LoopEffect((Util::EffectControl::EffectID)Effect::ef_dust, this->m_EffectPos, Util::VECTOR3D::forward(), 0.5f);
				m_Effect.SetEffectColor((Util::EffectControl::EffectID)Effect::ef_dust, 255, 255, 255, 255);
			}
		}
		else {
			if (m_Effect.IsPlayLoopEffect((Util::EffectControl::EffectID)Effect::ef_dust)) {
				m_Effect.StopEffect((Util::EffectControl::EffectID)Effect::ef_dust);
			}
		}
	}
	// 影をセット
	//PostPassParts->SetShadowFarChange();
	//
	{
		m_pChara->SetScopeTargetZoom(1.f);
		const float shaderZoom = m_pChara->GetScopeZoom() / camZoom; // 残りの倍率をレンズシェーダーが担当
		const float radius = 190.f;
		auto shadowOfs = m_pChara->CalcScopeShadowOffset(radius);
		auto& scope = PostPassParts->SetScopeParam();
		scope.m_IsActive = false;
		scope.m_Radius = radius;
		scope.m_Zoom = shaderZoom;
		scope.m_Xpos = static_cast<float>(kWindowWidth) * 0.5f;
		scope.m_Ypos = static_cast<float>(kWindowHeight) * 0.5f;
		scope.m_ShadowOffsetX = shadowOfs.offsetX;
		scope.m_ShadowOffsetY = shadowOfs.offsetY;
		scope.m_ShadowRadiusScale = shadowOfs.radiusScale;
		scope.m_Sharpness = shadowOfs.sharpness;
	}
	m_Effect.Update();				//

	clsDx();
	printfDx("fps %5.2f\n", GetFPS());
	printfDx("ammo %d / %d\n", m_pChara->GetAmmoCount(), m_pChara->GetAmmoLimit());
}