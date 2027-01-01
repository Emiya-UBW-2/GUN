#include "GameBackGround.hpp"

#include "../Obj/BreakableObject.h"

void BackGround::Load() {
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
	{
		// 床マテリアル番号（例：水底の地形マテリアル）にサブテクスチャとして加算合成で貼り付け
		// ※床マテリアルのインデックスはモデルの構成に合わせて変更してください
		int TexIndex = MV1GetTextureNum(m_Map.get());
		MV1AddTextureGraphHandle(m_Map.get(), "Caustic", waveTex.GetWaveCausticsTex().get(), FALSE);
		MV1SetMaterialDifMapTexture(m_Map.get(), 3, TexIndex);
		MV1SetMaterialDrawBlendMode(m_Map.get(), 3, DX_MATERIAL_BLENDTYPE_ADDITIVE);
	}
	flare.Load();
	{
		auto* chair = ObjectPool::Instance()->AcquireOrCreate<BreakableObject>(ObjectType::BreakableObject, "data/Model/Chair/model.mv1");
		chair->Set(Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-79.2)) * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(11.4f, 0.78f, -6.17f)));
		chair->SetBackGround(this);
		Util::BreakableObjectStack::Instance()->Add(chair);
	}
	{
		auto* chair = ObjectPool::Instance()->AcquireOrCreate<BreakableObject>(ObjectType::BreakableObject, "data/Model/Chair/model.mv1");
		chair->Set(Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(0)) * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(-0.23f, 0.78f, -8.13f)));
		chair->SetBackGround(this);
		Util::BreakableObjectStack::Instance()->Add(chair);
	}
	{
		auto* chair = ObjectPool::Instance()->AcquireOrCreate<BreakableObject>(ObjectType::BreakableObject, "data/Model/Chair/model.mv1");
		chair->Set(Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(17.3)) * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(-16.35f, 0.78f, -6.66f)));
		chair->SetBackGround(this);
		Util::BreakableObjectStack::Instance()->Add(chair);
	}
	{
		auto* chair = ObjectPool::Instance()->AcquireOrCreate<BreakableObject>(ObjectType::BreakableObject, "data/Model/Chair/model.mv1");
		chair->Set(Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-8.7)) * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(-28.59f, 0.78f, -5.23f)));
		chair->SetBackGround(this);
		Util::BreakableObjectStack::Instance()->Add(chair);
	}
	{
		auto* chair = ObjectPool::Instance()->AcquireOrCreate<BreakableObject>(ObjectType::BreakableObject, "data/Model/Chair/model.mv1");
		chair->Set(Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(73.1f)) * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(-12.91f, -0.31f, 30.48f)));
		chair->SetBackGround(this);
		Util::BreakableObjectStack::Instance()->Add(chair);
	}

	{
		auto* chair = ObjectPool::Instance()->AcquireOrCreate<BreakableObject>(ObjectType::BreakableObject, "data/Model/Bench/model.mv1");
		chair->Set(Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(0.f)) * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(5.50f, 0.79f, 17.78f)));
		chair->SetBackGround(this);
		Util::BreakableObjectStack::Instance()->Add(chair);
	}
	{
		auto* chair = ObjectPool::Instance()->AcquireOrCreate<BreakableObject>(ObjectType::BreakableObject, "data/Model/Bench/model.mv1");
		chair->Set(Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(0.f)) * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(-21.89f, 0.79f, 17.78f)));
		chair->SetBackGround(this);
		Util::BreakableObjectStack::Instance()->Add(chair);
	}
	{
		auto* chair = ObjectPool::Instance()->AcquireOrCreate<BreakableObject>(ObjectType::BreakableObject, "data/Model/Bench/model.mv1");
		chair->Set(Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad(-85.27f)) * Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(-101.1f, -0.05f, -3.45f)));
		chair->SetBackGround(this);
		Util::BreakableObjectStack::Instance()->Add(chair);
	}

	decal.Load("data/HitGround.png");
}