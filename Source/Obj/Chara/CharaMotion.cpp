#include "CharaMotion.h"

#include "Chara.h"

#include "ReferenceChara.h"

void CharaMotion::LoadDat(const std::string& Path, const Chara* pChara) {
	m_animList.Load((Path + "/anim.dat").c_str());
	m_gunMotionList.Load((Path + "/gunmotion.dat").c_str());
	m_motionList.Load((Path + "/motion.dat").c_str());
	m_booleanList.Load((Path + "/boolean.dat").c_str());

	{
		//VMDからの再ベイクが必要な場合に使用する処理（現在はdatファイルから直接ロード）
		//m_gunMotionList.LoadByVMD("data/Model/Mod870/model000.vmd");
		//m_motionList.LoadByVMD("data/Rig/model_rig000.vmd");
		//リファレンスオブジェクトからベイクが必要な場合に使用する処理
		/*
		ReferenceChara referenceChara;
		referenceChara.Setup();
		//BakeFingerAnim(this, *pChara, &referenceChara);
		BakeUpperBodyMotion(this, *pChara, &referenceChara);
		BakeArmIk(this, *pChara, &referenceChara);
		//*/
	}
	// ロードしたモーション名とキャラクター側のボーンインデックスを紐付け
	for (auto& track : m_motionList.m_tracks) {
		track.targetId = pChara->FindBoneIndexByName(track.name);
	}
	for (auto& track : m_gunMotionList.m_tracks) {
		track.targetId = pChara->GetGun()->FindBoneIndexByName(track.name);
	}
}