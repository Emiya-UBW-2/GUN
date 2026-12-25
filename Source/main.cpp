#define NOMINMAX
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <format>
#include "DxLib.h"
#include "Util/Key.hpp"
#include "Util/MV1.hpp"
#include "Chara.h"

#include "Editor/Editor.hpp"

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Manager manager;
	Util::KeyParam::Create();

	std::unique_ptr<SceneBase> scene = std::make_unique<Editor>();

	scene->Load();
	scene->StartUpdate();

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
			scene->Draw();
		}
		manager.Flip();
	}
	scene->Dispose();
	Util::KeyParam::Release();
	return 0;
}
