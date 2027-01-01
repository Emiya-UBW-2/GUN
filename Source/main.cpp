#define NOMINMAX
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <format>
#include "DxLib.h"

#include "Util/Util.hpp"
#include "Editor/Editor.hpp"
#include "Game/Game.hpp"

#include "Util/PostPass.hpp"
#include "Util/ImageDraw.hpp"
#include "Util/EffekseerEffectHandle.hpp"

#include "Obj/ObjectPool.hpp"

#define EDITOR (false)

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Manager manager;
	Util::KeyParam::Create();
	Util::GraphPool::Create();
	Util::PostPassEffect::Create();
	Util::CollisionStack::Create();
	Util::BreakableObjectStack::Create();
	ObjectPool::Create();

	Util::EffectResource::Create();						// エフェクト

	auto* PostPassParts = Util::PostPassEffect::Instance();
#if EDITOR
	std::unique_ptr<SceneBase> scene = std::make_unique<Editor>();
#else
	std::unique_ptr<SceneBase> scene = std::make_unique<Game>();
#endif
	scene->Load();
	scene->StartUpdate();

	PostPassParts->Reset();

	manager.Start();
	while (DxLib::ProcessMessage() == 0) {
		//更新
		manager.UpdateStart();
		for (int count = 0; count < manager.UpdateTickCount; ++count) {
			Util::KeyParam::Instance()->Update();
			Util::BreakableObjectStack::Instance()->Update();
			scene->Update();
			UpdateEffekseer3D();
			PostPassParts->UpdateDecal();
		}
		//描画
#if EDITOR
		manager.SetScreen();
		{
			scene->GetCamera3D().GetCameraForDraw().FlipCamInfo();
			scene->DrawBG();
			scene->Draw();
		}
#else
		{
			// 影をセット
			PostPassParts->UpdateShadowActive();
			if (kShadowLevel > 0) {
				if (PostPassParts->PopShadowFarChange()) {
					Util::VECTOR3D Pos = scene->GetCamera3D().GetCameraForDraw().GetCamPos();
					PostPassParts->Update_Shadow(
						[&]() {
							scene->DrawShadowRigid();
							scene->DrawShadow();
						},
						Pos, true);
				}
				PostPassParts->Update_Shadow(
					[&]() {
						scene->DrawShadowRigid();
						scene->DrawShadow();
					},
					scene->GetCamera3D().GetCameraForDraw().GetCamPos(), false);
				PostPassParts->SetDrawShadow(
					[&]() {
						scene->DrawShadowRigid();
					},
					[&]() {
						scene->DrawShadow();
					},
					scene->GetCamera3D().GetCameraForDraw());
			}
			//Depth描画
			{
				PostPassParts->SetDepthDraw([]() {
					//Depth
					}, scene->GetCamera3D().GetCameraForDraw());
			}
			// 全ての画面を初期化
			PostPassParts->StartDraw(scene->GetCamera3D().GetCameraForDraw());
			// 空
			PostPassParts->DrawGBuffer(1000.0f, 50000.0f,
				[&]() {
					scene->DrawBG();
				},
				scene->GetCamera3D().GetCameraForDraw());
			// 3距離
			{
				float Far = 1000000.f;
				float Near = scene->GetCamera3D().GetCameraForDraw().GetCamFar();
				for (int loop = 0; loop < 3; ++loop) {
					PostPassParts->DrawGBuffer(Near, Far, [&]() {
						Effekseer_Sync3DSetting();
						scene->Draw();
						DrawEffekseer3D();
						}, scene->GetCamera3D().GetCameraForDraw());
					Far = Near;
					if (loop == 0) {
						Near = scene->GetCamera3D().GetCameraForDraw().GetCamNear();
					}
					else if (loop == 1) {
						Near = 0.001f*Scale3DRate;
					}
				}
			}
			// ポストプロセス
			PostPassParts->EndDraw(scene->GetCamera3D().GetCameraForDraw());
		}
		manager.SetScreen();
		{
			PostPassParts->GetBufferScreen().DrawExtendGraph(0, 0, kWindowWidth, kWindowHeight, false);
			//UI描画
		}
#endif
		manager.Flip();
	}
	scene->Dispose();

	ObjectPool::Release();
	Util::BreakableObjectStack::Release();
	Util::CollisionStack::Release();
	Util::KeyParam::Release();
	Util::GraphPool::Release();
	Util::PostPassEffect::Release();

	Util::EffectResource::Release();
	return 0;
}
