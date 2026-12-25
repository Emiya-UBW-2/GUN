#define NOMINMAX
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <format>
#include "DxLib.h"

#include "Util/Util.hpp"
#include "Editor/Editor.hpp"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Manager manager;
	Util::KeyParam::Create();

	std::unique_ptr<SceneBase> scene = std::make_unique<Editor>();

	scene->Load();
	scene->StartUpdate();

	Draw::MV1 m_Map;

	Draw::MV1::Load("data/Model/Map/model.pmx", &m_Map);

	m_Map.SetMaterialDrawAlphaTestAll(true, DX_CMP_GREATER, 128);

	manager.Start();
	while (DxLib::ProcessMessage() == 0) {
		manager.UpdateStart();
		for (int count = 0; count < manager.UpdateTickCount; ++count) {
			Util::KeyParam::Instance()->Update();
			scene->Update();
		}
		manager.SetScreen();
		scene->GetCamera3DInfo().FlipCamInfo();
		{
			m_Map.DrawModel();
			scene->Draw();
		}
		manager.Flip();
	}
	scene->Dispose();
	Util::KeyParam::Release();
	return 0;
}
