#include "Chara.h"

#include "../BreakableObject.h"

void Chara::ChangeCharaMotion(CharaAnim charaAnim) {
	eventManager->ChangeMotion(charaAnim, this);
}
void Chara::InitEditor() noexcept {
	m_pGun = ObjectPool::Instance()->AcquireOrCreate<Gun>(ObjectType::Gun, "data/Model/Mod870/model.mv1");
	m_pGun->SetBackGround(m_backGround);
	m_pGun->SetEffectControl(m_EffectControl);

	model.SetMatrix(Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0, 0, 0)));
	m_walkAnimFrame = 0.f;

	m_AnyMotion.Load("data/anim/any.dat");
	m_AnyBoolean.Load("data/anim/anyboolean.dat");
	m_BottomVec = Util::VECTOR3D::forward();
}
void Chara::Init() noexcept {
	m_pGun = ObjectPool::Instance()->AcquireOrCreate<Gun>(ObjectType::Gun, "data/Model/Mod870/model.mv1");
	m_pGun->SetBackGround(m_backGround);
	m_pGun->SetEffectControl(m_EffectControl);

	model.SetMatrix(Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0, 0, -40)));
	m_walkAnimFrame = 0.f;

	m_AnyMotion.Load("data/anim/any.dat");
	m_AnyBoolean.Load("data/anim/anyboolean.dat");

	eventManager = std::make_unique<EventManager>(this);
	ChangeCharaMotion(CharaAnim::Wait);
	m_BottomVec = Util::VECTOR3D::forward();
}

void Chara::Update() noexcept {
	if (eventManager && eventManager->GetNowEvent()) {
		if (eventManager->GetNowEvent()->GetAnimType() == CharaAnim::GunRun || eventManager->GetNowEvent()->GetAnimType() == CharaAnim::WaitRun) {
			eventManager->SetMotionSpeed(m_WalkPer * m_RunSpeed * 0.75f);
		}
		eventManager->Update(this);
		// 全ボーンのローカル行列および指アニメーションのブレンド率をモデルへ反映
		Calc(eventManager->GetNowEvent()->GetCharaMotion(), eventManager->GetCurrentFrame(), true);
	}
}

void Chara::Calc(const CharaMotion& charaMotion, float frame, bool IsControl) noexcept {
	float Limit = std::clamp(static_cast<float>(charaMotion.GetAnimTotalTime()), 1.f, 5.f);
	float BlendPer = std::clamp(frame / Limit, 0.f, 1.f);//10フレームで混ざるように
	if (charaMotion.GetAnimTotalTime() == 0.f) {
		BlendPer = 1.f;
	}
	//モデルに反映
	Util::Easing(&m_ADSPer, GetIsADS() ? 1.f : 0.f, 0.9f);
	Util::Easing(&m_ScopeCurrentZoom, m_ScopeTargetZoom, 0.82f);
	//リコイルを追加
	{
		//跳ね上がり
		if (m_AddRecoilPowerBuffer != 0) {
			m_AddRecoilPower += m_AddRecoilPowerBuffer;
			m_AddHorizontalRecoil += Util::GetRandf(0.1f);
			m_AddRecoilPowerBuffer = 0.f;
		}
		Util::Easing(&m_AddRecoilPowerReal, m_AddRecoilPower, 0.9f);
		m_AddRecoilPower = std::max(m_AddRecoilPower - (1.f / 0.2f) * DeltaTime, 0.f);

		Util::Easing(&m_AddHorizontalRecoilReal, m_AddHorizontalRecoil, 0.9f);
		if (m_AddHorizontalRecoil > 0.f) {
			m_AddHorizontalRecoil = std::max(m_AddHorizontalRecoil - (1.f / 0.1f) * DeltaTime, 0.f);
		}
		else if (m_AddHorizontalRecoil < 0.f) {
			m_AddHorizontalRecoil = std::min(m_AddHorizontalRecoil + (1.f / 0.1f) * DeltaTime, 0.f);
		}

		//FOVの減少値
		Util::Easing(&m_SendGunReverseFovReal, m_SendGunReverseFov, 0.9f);
		m_SendGunReverseFov = std::max(m_SendGunReverseFov - (1.f / 0.2f) * DeltaTime, 0.f);
	}
	// キャラクター更新
	{
		if (IsControl) {
			m_YRad += Util::deg2rad(static_cast<float>(Util::KeyParam::Instance()->GetMouseMoveX()) * 0.1f);
			m_XRad -= Util::deg2rad(static_cast<float>(Util::KeyParam::Instance()->GetMouseMoveY()) * 0.1f);
			m_XRad = std::clamp(m_XRad, Util::deg2rad(-89.f), Util::deg2rad(89.f));
			if (GetIsRun()) {
				Util::Easing(&m_XRad, 0.f, 0.9f);
			}

			Util::Easing(&m_XRadReal, m_XRad, 0.5f);
			Util::Easing(&m_YRadReal, m_YRad, 0.5f);
			Util::Easing(&m_XRadGun, m_XRad, GetIsADS() ? 0.7f : 0.9f);
			Util::Easing(&m_YRadGun, m_YRad, GetIsADS() ? 0.7f : 0.9f);
			
			//移動処理
			if (Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::W) && !Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::S)) {
				m_FrontInput += (1.f / 0.25f) * DeltaTime;
			}
			if (Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::S) && !Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::W)) {
				m_FrontInput += -(1.f / 0.25f) * DeltaTime;
			}
			if (Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::W) == Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::S)) {
				m_FrontInput += (m_FrontInput > 0.f) ? (-(1.f / 0.25f) * DeltaTime) : ((1.f / 0.25f) * DeltaTime);
				if (std::abs(m_FrontInput) <= (1.f / 0.25f) * DeltaTime) {
					m_FrontInput = 0.f;
				}
			}
			if (Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::A) && !Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::D)) {
				m_SideInput += -(1.f / 0.25f) * DeltaTime;
			}
			if (Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::D) && !Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::A)) {
				m_SideInput += (1.f / 0.25f) * DeltaTime;
			}
			if (Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::A) == Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::D)) {
				m_SideInput += (m_SideInput > 0.f) ? (-(1.f / 0.25f) * DeltaTime) : ((1.f / 0.25f) * DeltaTime);
				if (std::abs(m_SideInput) <= (1.f / 0.25f) * DeltaTime) {
					m_SideInput = 0.f;
				}
			}
			m_SideInput = std::clamp(m_SideInput, -1.f, 1.f);
			m_FrontInput = std::clamp(m_FrontInput, -1.f, 1.f);

			if (Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::W) && Util::KeyParam::Instance()->GetBattleKeyPress(Util::EnumBattle::Run)) {
				m_RunPer += (1.f / 0.25f) * DeltaTime;
			}
			else {
				m_RunPer -= (1.f / 0.25f) * DeltaTime;
			}
			m_RunPer = std::clamp(m_RunPer, 0.f, 1.f);

			if (Util::KeyParam::Instance()->GetBattleKeyTrigger(Util::EnumBattle::Squat)) {
				m_IsSquat ^= 1;
			}
			if (GetIsRun()) {
				m_IsSquat = false;
			}
			if (m_IsSquat) {
				m_SquatPer += (1.f / 0.25f) * DeltaTime;
			}
			else {
				m_SquatPer -= (1.f / 0.25f) * DeltaTime;
			}
			m_SquatPer = std::clamp(m_SquatPer, 0.f, 1.f);
		}

		m_UpperLocalRot = Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), m_XRadReal);

		auto LocalVec = Util::VECTOR3D::vget(m_SideInput, 0.f, m_FrontInput) * -1.f;
		if (LocalVec.magnitude() > 1.f) {
			LocalVec = LocalVec.normalized();
		}
		Util::Easing(&m_LocalVec, LocalVec, 0.9f);
		//歩き時の下半身制御
		{
			Util::VECTOR3D BottomVec = m_LocalVec * -1.f;
			BottomVec.x *= 0.5f;
			if (BottomVec.z < 0.f) {
				BottomVec.x *= -1.f;
			}
			BottomVec.z = std::abs(BottomVec.z);
			if (BottomVec.magnitude() == 0.f) {
				BottomVec = Util::VECTOR3D::forward();
			}
			if (Util::VECTOR3D::Angle(Util::VECTOR3D::forward(), BottomVec) > Util::deg2rad(60)) {
				BottomVec = Util::VECTOR3D::forward();
			}

			//ワールド開店からの乖離を計算
			Util::VECTOR3D AimVec = (Util::Matrix4x4::RotVec2(Util::VECTOR3D::forward(), m_BottomVecStamp) * model.GetMatrix().rotation().inverse()).zvec();
			if (Util::VECTOR3D::Angle(BottomVec, AimVec) > Util::deg2rad(60) || m_WalkPer > 0.5f) {
				m_BottomVec = BottomVec;
				m_BottomVecStamp = model.GetMatrix().rotation().zvec();
			}
			else {
				m_BottomVec = AimVec;
			}
			Util::Easing(&m_BottomVecReal, m_BottomVec, 0.75f);

			if (Util::VECTOR3D::Angle(m_BottomVecReal, m_BottomVec) > Util::deg2rad(5)) {
				m_RotatePer += (1.f / 0.1f) * DeltaTime;
			}
			else {
				m_RotatePer -= (1.f / 0.5f) * DeltaTime;
			}
			m_RotatePer = std::clamp(m_RotatePer, 0.f, 1.f);
		}

		Util::Matrix3x3 Rot = Util::Matrix3x3::RotAxis(Util::VECTOR3D::up(), m_YRadReal);
		auto NowPos = model.GetMatrix().pos();
		auto MoveVec = Util::Matrix3x3::Vtrans(m_LocalVec * Util::Lerp(m_BaseSpeed, m_RunSpeed, m_RunPer), Rot);//入力ローカルベクトルをワールド変換して反映
		{
			this->m_MoveVector.x = MoveVec.x;
			this->m_MoveVector.z = MoveVec.z;
			//地面判定
			{
				bool IsHitGround = false;
				for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
					if (cols.second != 0) { continue; }
					auto NextPos = NowPos + m_MoveVector;
					auto Ret = cols.first->CollCheck_Line(NextPos + Util::VECTOR3D::up() * (1.5f * Scale3DRate), NextPos + Util::VECTOR3D::up() * (-0.5f * Scale3DRate));
					if (Ret.HitFlag == TRUE) {
						IsHitGround = true;
						NextPos = Ret.HitPosition;
						this->m_MoveVector = NextPos - NowPos;
						this->m_MoveVector.y = std::clamp(this->m_MoveVector.y,-GravAccel * FrameRate / 10.f, GravAccel * FrameRate / 10.f);//段差を上がった時にはねる点の修正
					}
				}
				if (!IsHitGround && IsControl) {
					//落下
					this->m_MoveVector.y -= GravAccel;
				}
			}
			//壁判定
			{
				auto NextPos = NowPos + m_MoveVector;
				if (Util::col_wall(NowPos,&NextPos, Util::CollisionStack::Instance()->GetList())) {
					this->m_MoveVector = NextPos - NowPos;
				}
			}
		}
		//スタックをチェック
		{
			m_WalkPer = m_LocalVec.magnitude();
			float StackPer = 0.f;
			if (MoveVec.magnitude() > 0.f) {
				StackPer =  this->m_MoveVector.magnitude() / MoveVec.magnitude();
			}
			Util::Easing(&m_StackPer, StackPer, 0.9f);
			m_WalkPer *= m_StackPer;
		}

		Util::Easing(&m_MoveVectorReal, m_MoveVector, 0.75f);
		m_MoveVectorReal.y = m_MoveVector.y;//上下はそのまま
		model.SetMatrix(Rot.Get44DX() * Util::Matrix4x4::Mtrans(NowPos + m_MoveVectorReal));
		//立ち
		model.SetAnim(1).Update(true, m_WalkPer * m_BaseSpeed * 3.f);
		model.SetAnim(2).Update(true, m_WalkPer * m_BaseSpeed * 3.f);
		model.SetAnim(3).Update(true, m_WalkPer * m_BaseSpeed * 3.f);
		model.SetAnim(4).Update(true, m_WalkPer * m_BaseSpeed * 3.f);
		model.SetAnim(5).Update(true, (1.f - m_WalkPer)* m_BaseSpeed * 1.5f);//その場旋回
		model.SetAnim(6).Update(true, m_WalkPer * m_RunSpeed * 0.75f);//走り
		//しゃがみ
		model.SetAnim(8).Update(true, m_WalkPer * m_BaseSpeed * 3.f);
		model.SetAnim(9).Update(true, m_WalkPer * m_BaseSpeed * 3.f);
		model.SetAnim(10).Update(true, m_WalkPer * m_BaseSpeed * 3.f);
		model.SetAnim(11).Update(true, m_WalkPer * m_BaseSpeed * 3.f);
		model.SetAnim(12).Update(true, (1.f - m_WalkPer) * m_BaseSpeed * 1.5f);//その場旋回
		//立ち
		model.SetAnim(0).SetPer((1.f - m_WalkPer) * (1.f - m_RunPer) * (1.f - m_SquatPer) * (1.f - m_RotatePer));		//待機
		model.SetAnim(1).SetPer(m_WalkPer * std::abs(std::min(m_LocalVec.z, 0.f)) * (1.f - m_RunPer) * (1.f - m_SquatPer) * (1.f - m_RotatePer));
		model.SetAnim(2).SetPer(m_WalkPer * std::abs(std::max(m_LocalVec.z, 0.f)) * (1.f - m_RunPer) * (1.f - m_SquatPer) * (1.f - m_RotatePer));
		model.SetAnim(3).SetPer(m_WalkPer * std::abs(std::max(m_LocalVec.x, 0.f)) * (1.f - m_RunPer) * (1.f - m_SquatPer) * (1.f - m_RotatePer));
		model.SetAnim(4).SetPer(m_WalkPer * std::abs(std::min(m_LocalVec.x, 0.f)) * (1.f - m_RunPer) * (1.f - m_SquatPer) * (1.f - m_RotatePer));
		model.SetAnim(5).SetPer((1.f - m_WalkPer) * (1.f - m_RunPer) * (1.f - m_SquatPer) * m_RotatePer);//その場旋回
		model.SetAnim(6).SetPer(m_WalkPer * m_RunPer);//走り
		//しゃがみ
		model.SetAnim(7).SetPer((1.f - m_WalkPer) * (1.f - m_RunPer) * m_SquatPer * (1.f - m_RotatePer));		//待機
		model.SetAnim(8).SetPer(m_WalkPer * std::abs(std::min(m_LocalVec.z, 0.f)) * (1.f - m_RunPer) * m_SquatPer * (1.f - m_RotatePer));
		model.SetAnim(9).SetPer(m_WalkPer * std::abs(std::max(m_LocalVec.z, 0.f)) * (1.f - m_RunPer) * m_SquatPer * (1.f - m_RotatePer));
		model.SetAnim(10).SetPer(m_WalkPer * std::abs(std::max(m_LocalVec.x, 0.f)) * (1.f - m_RunPer) * m_SquatPer * (1.f - m_RotatePer));
		model.SetAnim(11).SetPer(m_WalkPer * std::abs(std::min(m_LocalVec.x, 0.f)) * (1.f - m_RunPer) * m_SquatPer * (1.f - m_RotatePer));
		model.SetAnim(12).SetPer((1.f - m_WalkPer) * (1.f - m_RunPer) * m_SquatPer * m_RotatePer);//その場旋回


		//ボーンアニメ
		if (m_CharaBoneEasingMat.size() < m_BoneInfo.size()) {
			m_CharaBoneEasingMat.resize(m_BoneInfo.size());
		}
		for (size_t loop = 0; loop < m_BoneInfo.size(); ++loop) {
			auto& bone = m_BoneInfo[loop];
			if (bone.boneId == -1) { continue; }
			auto boneSelect = static_cast<CharaBone>(loop);
			//全部リセット
			ResetBoneLocalMatrix(boneSelect);
			//アニメの更新がある場合ローカル座標を更新する
			for (const auto& track : charaMotion.m_motionList.GetList()) {
				if (track.GetTargetId() != loop) continue;
				Util::Easing(&m_CharaBoneEasingMat.at(loop), track.Evaluate(frame).GetLocalMatrix(), 0.75f);
				SetBoneLocalMatrix(boneSelect, m_CharaBoneEasingMat.at(loop) * GetBoneLocalMat(boneSelect));
			}
		}

		SetBoneLocalMatrix(CharaBone::UpperBody,
			GetBoneLocalMat(CharaBone::UpperBody).rotation() *
			m_UpperLocalRot *
			GetBoneLocalMat(CharaBone::UpperBody).translate()
		);

		SetBoneLocalMatrix(CharaBone::BottomBody,
			GetBoneLocalMat(CharaBone::BottomBody).rotation()*
			Util::Matrix4x4::RotVec2(Util::VECTOR3D::forward(), m_BottomVecReal.normalized())*
			GetBoneLocalMat(CharaBone::BottomBody).translate()
		);

		//指アニメ
		for (const auto& track : charaMotion.m_animList.GetList()) {
			if (track.GetTargetId() == -1) continue;
			model.SetAnim(track.GetTargetId()).SetPer(Util::Lerp(model.SetAnim(track.GetTargetId()).GetPer(), track.Evaluate(frame).GetWeight(), BlendPer));
		}
		model.SetAnim(Chara::kBaseAnimIndex).SetPer(1.f);
		model.FlipAnimAll();
	}
	auto BaseMat = GetBoneWorldMat(CharaBone::UpperBody);
	Util::Matrix4x4 baseGunLocalMat = charaMotion.m_motionList.GetNow("GunBaseMat", frame).GetLocalMatrix();
	//撃てる時の回転をこれに寄せる
	auto AimLocal = m_UpperLocalRot * GetBoneLocalMat(CharaBone::UpperBody).rotation().inverse();
	if (GetCanShot()) {
		baseGunLocalMat = AimLocal * baseGunLocalMat.translate();
	}

	m_walkAnimFrame += 30.f * DeltaTime * (m_WalkPer * m_BaseSpeed * 3.f);
	if (m_walkAnimFrame > m_AnyMotion.Get("WalkHandOffset")->GetTotalTime()) {
		m_walkAnimFrame -= m_AnyMotion.Get("WalkHandOffset")->GetTotalTime();
	}
	m_runAnimFrame += 30.f * DeltaTime * (m_WalkPer * m_RunSpeed * 0.75f);
	if (m_runAnimFrame > m_AnyMotion.Get("RunHandOffset")->GetTotalTime()) {
		m_runAnimFrame -= m_AnyMotion.Get("RunHandOffset")->GetTotalTime();
	}
	
	baseGunLocalMat = baseGunLocalMat *
		Util::Lerp(
			Util::Matrix4x4::identity(),
			Util::Lerp(
				m_AnyMotion.GetNow("WalkHandOffset", m_walkAnimFrame).GetLocalMatrix(),
				m_AnyMotion.GetNow("RunHandOffset", m_runAnimFrame).GetLocalMatrix(),
				m_RunPer
			),
			m_WalkPer
		);
	Util::Easing(&m_GunEasingMat, baseGunLocalMat, 0.75f);

	{
		bool L = true;
		bool R = true;
		if (m_WalkPer > 0.5f) {
			L = m_AnyBoolean.GetNow("WalkLFootOnGround", m_walkAnimFrame).GetisActive();
			R = m_AnyBoolean.GetNow("WalkRFootOnGround", m_walkAnimFrame).GetisActive();
		}
		if (m_RunPer > 0.5f) {
			L = m_AnyBoolean.GetNow("RunLFootOnGround", m_runAnimFrame).GetisActive();
			R = m_AnyBoolean.GetNow("RunRFootOnGround", m_runAnimFrame).GetisActive();
		}
		m_LFootOnGroundSwitchOn = L && (m_LFootOnGround != L);
		m_RFootOnGroundSwitchOn = R && (m_RFootOnGround != R);
		m_LFootOnGround = L;
		m_RFootOnGround = R;
	}
	{
		auto* boolean = charaMotion.m_booleanList.Get("Eject");
		bool Eject = boolean && boolean->Evaluate(frame).GetisActive();
		m_CartEjectSwitchOn = Eject && (m_CartEject != Eject);
		m_CartEject = Eject;
	}
	{
		auto* boolean = charaMotion.m_booleanList.Get("PunchLeft");
		bool Eject = boolean && boolean->Evaluate(frame).GetisActive();
		m_PunchLeftSwitchOn = Eject && (m_PunchLeft != Eject);
		m_PunchLeft = Eject;
	}
	{
		auto* boolean = charaMotion.m_booleanList.Get("PunchRight");
		bool Eject = boolean && boolean->Evaluate(frame).GetisActive();
		m_PunchRightSwitchOn = Eject && (m_PunchRight != Eject);
		m_PunchRight = Eject;
	}
	if (GetLFootOnGroundSwitchOn()) {
		SetCamShake(0.25f, 0.05f * Scale3DRate);
		//脚の位置の水面効果
		if (m_backGround) {
			m_backGround->waveTex.AddWave(GetBoneWorldMat(CharaBone::LeftLeg3).pos() + GetBoneWorldMat(CharaBone::LeftLeg3).zvec2() * (0.3f * Scale3DRate), 2.f, 1.f);
			m_backGround->waveTex.AddWave(GetBoneWorldMat(CharaBone::LeftLeg3).pos(), 1.f, 1.f);
		}
	}
	if (GetRFootOnGroundSwitchOn()) {
		SetCamShake(0.25f, 0.05f * Scale3DRate);
		//脚の位置の水面効果
		if (m_backGround) {
			m_backGround->waveTex.AddWave(GetBoneWorldMat(CharaBone::RightLeg3).pos() + GetBoneWorldMat(CharaBone::RightLeg3).zvec2() * (0.3f * Scale3DRate), 2.f, 1.f);
			m_backGround->waveTex.AddWave(GetBoneWorldMat(CharaBone::RightLeg3).pos(), 1.f, 1.f);
		}
	}
	if (m_backGround) {
		const float footRadius = 1.00f * Scale3DRate; // 踏みつけ半径（約65cm）
		const float trampleDuration = 15.0f;           // 5秒間倒れる

		if (m_LFootOnGround) {
			m_backGround->AddGrassBend(GetBoneWorldMat(CharaBone::LeftLeg3).pos(), footRadius, trampleDuration, 1.0f);
		}
		if (m_RFootOnGround) {
			m_backGround->AddGrassBend(GetBoneWorldMat(CharaBone::RightLeg3).pos(), footRadius, trampleDuration, 1.0f);
		}
	}
	if (m_CartEjectSwitchOn) {
		m_pGun->AddCart();
	}
	//銃の向きを指定
	auto SlingPer = charaMotion.m_animList.GetNow("Sling", frame).GetWeight();
	auto gunMat =
		(
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::right(), Util::deg2rad((m_XRadGun - m_XRadReal) * 5.f + m_VerticalRecoil * m_AddRecoilPowerReal)) *
			Util::Matrix4x4::RotAxis(Util::VECTOR3D::up(), Util::deg2rad((m_YRadGun - m_YRadReal) * 5.f + m_HorizontalRecoil * m_AddHorizontalRecoilReal)) *
			Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0.f, 0.f, m_AddRecoilPowerReal))
			) *
		(m_GunEasingMat * BaseMat);

	bool StackNow = false;
	if (SlingPer < 1.f) {
		//構えた時の座標を基に銃のスタックを行う
		auto MuzzleMat = m_pGun->GetBoneInfo(GunBone::Muzzle).worldMat * (m_AnyMotion.GetNow("GunBase", 0.f).GetLocalMatrix() * BaseMat);
		auto BaseVec = MuzzleMat.zvec2();
		auto BasePos = MuzzleMat.pos();
		bool IsHit = false;
		{
			for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
				if (cols.second != 1) { continue; }
				auto Ret = cols.first->CollCheck_Line(BasePos - BaseVec * (2.f * Scale3DRate), BasePos + BaseVec * (0.1f * Scale3DRate));
				if (Ret.HitFlag == TRUE) {
					BasePos = Ret.HitPosition;
					BasePos = BasePos - BaseVec * (0.1f * Scale3DRate);
					IsHit = true;
				}
			}
		}
		if (IsHit) {
			if ((BasePos - MuzzleMat.pos()).magnitude() < (0.4f * Scale3DRate)) {
				Util::Easing(&m_GunStackPer, (BasePos - MuzzleMat.pos()).magnitude(), 0.9f);
				m_GunStackTimer = 0.f;
			}
			else {
				//ローレディー
				m_GunStackTimer = 1.f;
				StackNow = true;
			}
		}
		else {
			Util::Easing(&m_GunStackPer, 0.f, 0.9f);
		}
	}
	if (!StackNow && m_GunStackPer > 0.01f * Scale3DRate) {
		gunMat = Util::Matrix4x4::Mtrans(Util::VECTOR3D::forward() * m_GunStackPer) * gunMat;
	}
	m_GunStackTimer = std::max(m_GunStackTimer - DeltaTime, 0.f);
	// 銃・弾薬の更新
	{
		//移動処理
		m_pGun->model.SetMatrix(Util::Lerp(
			gunMat,
			GetSlingMat(),
			SlingPer
		));
		//ボーンアニメ
		if (m_GunBoneEasingMat.size() < m_BoneInfo.size()) {
			m_GunBoneEasingMat.resize(m_BoneInfo.size());
		}
		for (size_t loop = 0; loop < m_pGun->m_BoneInfo.size(); ++loop) {
			auto& bone = m_pGun->m_BoneInfo[loop];
			if (bone.boneId == -1) { continue; }
			auto boneSelect = static_cast<GunBone>(loop);
			//全部リセット
			m_pGun->ResetBoneLocalMatrix(boneSelect);
			//アニメの更新がある場合ローカル座標を更新する
			for (const auto& track : charaMotion.m_gunMotionList.GetList()) {
				if (track.GetTargetId() != loop) continue;
				Util::Easing(&m_GunBoneEasingMat.at(loop), track.Evaluate(frame).GetLocalMatrix(), 0.75f);
				m_pGun->SetBoneLocalMatrix(boneSelect, m_GunBoneEasingMat.at(loop) * m_pGun->GetBoneLocalMat(boneSelect));
			}
		}
	}
	//腕IK反映
	{
		Util::Easing(&m_CharaRightHandEasingMat, charaMotion.m_motionList.GetNow("RIGHTARM", frame).GetLocalMatrix(), 0.75f);
		Util::IK_Arm(&model,
			GetBoneInfo(CharaBone::RightArm),
			GetBoneInfo(CharaBone::RightArm2),
			GetBoneInfo(CharaBone::RightWrist),
			Util::Lerp(
				m_CharaRightHandEasingMat * gunMat,
				m_pGun->CalcRightHandGripMat(),
				charaMotion.m_animList.GetNow("RightGun", frame).GetWeight()
			),
			-0.5f
		);
		Util::Easing(&m_CharaLeftHandEasingMat, charaMotion.m_motionList.GetNow("LEFTARM", frame).GetLocalMatrix(), 0.75f);
		Util::IK_Arm(&model,
			GetBoneInfo(CharaBone::LeftArm),
			GetBoneInfo(CharaBone::LeftArm2),
			GetBoneInfo(CharaBone::LeftWrist),
			Util::Lerp(
				m_CharaLeftHandEasingMat * gunMat,
				m_pGun->CalcLeftHandGripMat(),
				charaMotion.m_animList.GetNow("LeftGun", frame).GetWeight()
			),
			0.5f
		);
		if (m_PunchLeftSwitchOn) {
			SendGunReverseFov();
			SetCamShake(0.05f, Scale3DRate);
			auto Pos1 = GetBoneWorldMat(CharaBone::LeftWrist).pos();
			auto Pos2 = Pos1 + GetCamMat().zvec2() * Scale3DRate;
			for (auto& obj : Util::BreakableObjectStack::Instance()->GetList()) {
				if (!obj || obj->GetIsBreaking()) { continue; }
				auto Ret = obj->col.CollCheck_Line(Pos1, Pos2);
				if (Ret.HitFlag == TRUE) {
					obj->Hit((Pos2 - Pos1).normalized());
					Pos2 = Ret.HitPosition;
				}
			}
		}
		if (m_PunchRightSwitchOn) {
			SendGunReverseFov();
			SetCamShake(0.05f, Scale3DRate);
			auto Pos1 = GetBoneWorldMat(CharaBone::RightWrist).pos();
			auto Pos2 = Pos1 + GetCamMat().zvec2() * Scale3DRate;
			for (auto& obj : Util::BreakableObjectStack::Instance()->GetList()) {
				if (!obj || obj->GetIsBreaking()) { continue; }
				auto Ret = obj->col.CollCheck_Line(Pos1, Pos2);
				if (Ret.HitFlag == TRUE) {
					obj->Hit((Pos2 - Pos1).normalized());
					Pos2 = Ret.HitPosition;
				}
			}
		}
	}
	//脚IK反映
	{
		Util::Matrix4x4 DirMat = GetBoneWorldMat(CharaBone::LeftLeg3);
		if (!(m_WalkPer > 0.5f) || true) {
			Util::Matrix4x4 Rot{};
			if (m_LFootOnGround) {
				Util::VECTOR3D PosBase = DirMat.pos(); PosBase.y -= GetBoneInfo(CharaBone::LeftLeg3).worldMat.pos().y;//足首の位置から足の高さを引く
				for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
					if (cols.second != 0) { continue; }
					Util::VECTOR3D PosBuffer = PosBase;
					PosBuffer.y += Rot.pos().y;
					auto Ret = cols.first->CollCheck_Line(PosBuffer + Util::VECTOR3D::up() * (0.5f * Scale3DRate), PosBuffer + Util::VECTOR3D::up() * (-0.5f * Scale3DRate));
					if (Ret.HitFlag == TRUE) {
						Rot = Util::Matrix4x4::RotVec2(DirMat.yvec(), Ret.Normal) *
							Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0.f, (static_cast<Util::VECTOR3D>(Ret.HitPosition) - PosBase).y, 0.f));
					}
				}
			}
			Util::Easing(&LFootOfs, Rot, 0.6f);
			DirMat = DirMat.rotation() * LFootOfs * DirMat.translate();

			m_LFootMovingSwitch = true;
		}
		else {
			//todo 脚位置を完全にそろえるがアニメーションが破綻するので一旦ふさぐ
			if (m_LFootOnGround) {
				if (m_LFootMovingSwitch || GetLFootOnGroundSwitchOn()) {
					m_LFootMovingSwitch = false;
					Util::Matrix4x4 Rot{};
					Util::VECTOR3D PosBase = DirMat.pos(); PosBase.y -= GetBoneInfo(CharaBone::LeftLeg3).worldMat.pos().y;//足首の位置から足の高さを引く
					for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
						if (cols.second != 0) { continue; }
						Util::VECTOR3D PosBuffer = PosBase;
						PosBuffer.y += Rot.pos().y;
						auto Ret = cols.first->CollCheck_Line(PosBuffer + Util::VECTOR3D::up() * (0.5f * Scale3DRate), PosBuffer + Util::VECTOR3D::up() * (-0.5f * Scale3DRate));
						if (Ret.HitFlag == TRUE) {
							Rot = Util::Matrix4x4::RotVec2(DirMat.yvec(), Ret.Normal) *
								Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0.f, (static_cast<Util::VECTOR3D>(Ret.HitPosition) - PosBase).y, 0.f));
						}
					}
					LFootPoint = DirMat.rotation() * Rot * DirMat.translate();
				}
				DirMat = LFootPoint;
			}
			else {
				m_LFootMovingSwitch = true;
			}
		}
		Util::Easing(&LFootPointReal, DirMat, 0.75f);
		CalcIK(&model, GetBoneLocalMat(CharaBone::LeftLeg1).zvec2(),
			GetBoneInfo(CharaBone::LeftLeg1),
			GetBoneInfo(CharaBone::LeftLeg2),
			GetBoneInfo(CharaBone::LeftLeg3),
			LFootPointReal);
	}
	{
		Util::Matrix4x4 DirMat = GetBoneWorldMat(CharaBone::RightLeg3);
		if (!(m_WalkPer > 0.5f) || true) {
			Util::Matrix4x4 Rot{};
			if (m_RFootOnGround) {
				Util::VECTOR3D PosBase = DirMat.pos(); PosBase.y -= GetBoneInfo(CharaBone::RightLeg3).worldMat.pos().y;//足首の位置から足の高さを引く
				for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
					if (cols.second != 0) { continue; }
					Util::VECTOR3D PosBuffer = PosBase;
					PosBuffer.y += Rot.pos().y;
					auto Ret = cols.first->CollCheck_Line(PosBuffer + Util::VECTOR3D::up() * (0.5f * Scale3DRate), PosBuffer + Util::VECTOR3D::up() * (-0.5f * Scale3DRate));
					if (Ret.HitFlag == TRUE) {
						Rot = Util::Matrix4x4::RotVec2(DirMat.yvec(), Ret.Normal) *
							Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0.f, (static_cast<Util::VECTOR3D>(Ret.HitPosition) - PosBase).y, 0.f));
					}
				}
			}
			Util::Easing(&RFootOfs, Rot, 0.6f);
			DirMat = DirMat.rotation() * RFootOfs * DirMat.translate();

			m_RFootMovingSwitch = true;
		}
		else {
			//todo 脚位置を完全にそろえるがアニメーションが破綻するので一旦ふさぐ
			if (m_RFootOnGround) {
				if (m_RFootMovingSwitch || GetRFootOnGroundSwitchOn()) {
					m_RFootMovingSwitch = false;
					Util::Matrix4x4 Rot{};
					Util::VECTOR3D PosBase = DirMat.pos(); PosBase.y -= GetBoneInfo(CharaBone::RightLeg3).worldMat.pos().y;//足首の位置から足の高さを引く
					for (auto& cols : Util::CollisionStack::Instance()->GetList()) {
						if (cols.second != 0) { continue; }
						Util::VECTOR3D PosBuffer = PosBase;
						PosBuffer.y += Rot.pos().y;
						auto Ret = cols.first->CollCheck_Line(PosBuffer + Util::VECTOR3D::up() * (0.5f * Scale3DRate), PosBuffer + Util::VECTOR3D::up() * (-0.5f * Scale3DRate));
						if (Ret.HitFlag == TRUE) {
							Rot = Util::Matrix4x4::RotVec2(DirMat.yvec(), Ret.Normal) *
								Util::Matrix4x4::Mtrans(Util::VECTOR3D::vget(0.f, (static_cast<Util::VECTOR3D>(Ret.HitPosition) - PosBase).y, 0.f));
						}
					}
					RFootPoint = DirMat.rotation() * Rot * DirMat.translate();
				}
				DirMat = RFootPoint;
			}
			else {
				m_RFootMovingSwitch = true;
			}
		}
		Util::Easing(&RFootPointReal, DirMat, 0.75f);
		CalcIK(&model, GetBoneLocalMat(CharaBone::RightLeg1).zvec2(),
			GetBoneInfo(CharaBone::RightLeg1),
			GetBoneInfo(CharaBone::RightLeg2),
			GetBoneInfo(CharaBone::RightLeg3),
			RFootPointReal);
	}
	//FPSカメラ座標更新
	FlipEyeMatrix();

	//m_CamMatLocalReal = m_CamMatLocalReal.rotation();
	Util::Easing(&m_CamMatLocalReal, m_CamMatLocal, 0.75f);
	//m_CamMatLocalReal = m_CamMatLocalReal.rotation() * m_CamMatLocal.translate();

	BaseMat = Util::Lerp(BaseMat, m_UpperLocalRot.rotation() * model.GetMatrix().rotation() * BaseMat.translate(), std::clamp(m_RunPer * 20.f, 0.f, 1.f));
	m_CamMat = m_CamMatLocalReal * BaseMat;

	//弾の座標を渡す
	for (int loop = 0; loop < 4; ++loop) {
		std::string Name = "AmmoMat" + std::to_string(loop);
		Util::Easing(&m_ammoEasingMat.at(loop), charaMotion.m_motionList.GetNow(Name, frame).GetLocalMatrix(), 0.75f);
		if (charaMotion.m_booleanList.GetNow(Name, frame).GetisActive()) {
			if (!m_pAmmo.at(loop)) {
				m_pAmmo.at(loop) = ObjectPool::Instance()->AcquireOrCreate<AnimAmmo>(ObjectType::AnimAmmo, "data/Model/Ammo/model.mv1");
			}
			m_pAmmo.at(loop)->model.SetMatrix(m_ammoEasingMat.at(loop) * m_pGun->model.GetMatrix());
		}
		else {
			ObjectPool::Instance()->Sub(m_pAmmo.at(loop));
			m_pAmmo.at(loop) = nullptr;
		}
	}

	//水につかってるときの効果
	if (m_backGround) {
		++WaterCounter;
		if (model.GetMatrix().pos().y < 0.58f) {
			if ((WaterCounter % 30) == 0) {
				m_backGround->waveTex.AddWave(model.GetMatrix().pos(), 2.f, 1.f);
			}
		}
	}
	//影モデルにコピー
	shadow.SetMatrix(model.GetMatrix());
	for (int loop = 0; loop < model.GetBoneNum(); ++loop) {
		shadow.SetFrameLocalMatrix(loop, model.GetFrameLocalMatrix(loop));
	}
}
