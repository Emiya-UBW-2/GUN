#pragma warning(disable:4464)
#pragma once
#include "Enum.hpp"
#include "Util.hpp"

namespace Util {
	class MV1 : public Util::DXHandle {
	public:
		class AnimControler {
			class MV1AnimeHandle : public Util::DXHandle {
				const MV1*	m_pBaseModel{};
			public:
				MV1AnimeHandle(void) noexcept {}
				MV1AnimeHandle(const MV1AnimeHandle& o) noexcept {
					this->m_pBaseModel = o.m_pBaseModel;
				}
				MV1AnimeHandle(MV1AnimeHandle&& o) noexcept {
					this->m_pBaseModel = o.m_pBaseModel;
					Util::DXHandle::SetHandleDirect(o.get());
				}
				MV1AnimeHandle& operator=(const MV1AnimeHandle& o) noexcept {
					this->m_pBaseModel = o.m_pBaseModel;
					return *this;
				}
				MV1AnimeHandle& operator=(MV1AnimeHandle&& o) noexcept {
					this->m_pBaseModel = o.m_pBaseModel;
					Util::DXHandle::SetHandleDirect(o.get());
					return *this;
				}
				virtual ~MV1AnimeHandle(void) noexcept {}
			protected:
				void			Dispose_Sub(void) noexcept override {
					MV1DetachAnim(this->m_pBaseModel->get(), Util::DXHandle::get());
					this->m_pBaseModel = nullptr;
				}
			public:
				void			Attach(MV1* model, size_t AnimIndex, const MV1* model_haveanim = nullptr) noexcept {
					this->m_pBaseModel = model;
					if (model_haveanim && (this->m_pBaseModel->get() != model_haveanim->get())) {
						Util::DXHandle::SetHandleDirect(MV1AttachAnim(this->m_pBaseModel->get(), static_cast<int>(AnimIndex), model_haveanim->get()));
					}
					else {
						Util::DXHandle::SetHandleDirect(MV1AttachAnim(this->m_pBaseModel->get(), static_cast<int>(AnimIndex)));
					}
				}
				float			GetTotalTime(void) const noexcept { return MV1GetAttachAnimTotalTime(this->m_pBaseModel->get(), Util::DXHandle::get()); }
				void			SetTime(float Time) noexcept { MV1SetAttachAnimTime(this->m_pBaseModel->get(), Util::DXHandle::get(), Time); }
				void			SetBlendRate(float Per) noexcept { MV1SetAttachAnimBlendRate(this->m_pBaseModel->get(), Util::DXHandle::get(), Per); }
			};
		private:
			MV1AnimeHandle	m_handle;
			float			m_per{ 0.f };
			float			m_time{ 0.f };
			float			m_AllTime{ 0.f };

			float			m_per_prev{ -1.f };
			float			m_time_prev{ -1.f };
			char		padding[4]{};
		public:
			AnimControler(void) noexcept {}
			AnimControler(const AnimControler&) = delete;
			AnimControler(AnimControler&& o) noexcept {
				this->m_handle = o.m_handle;
				this->m_per = o.m_per;
				this->m_time = o.m_time;
				this->m_AllTime = o.m_AllTime;

				this->m_per_prev = o.m_per_prev;
				this->m_time_prev = o.m_time_prev;
			}
			AnimControler& operator=(const AnimControler&) = delete;
			AnimControler& operator=(AnimControler&& o) noexcept {
				this->m_handle = o.m_handle;
				this->m_per = o.m_per;
				this->m_time = o.m_time;
				this->m_AllTime = o.m_AllTime;

				this->m_per_prev = o.m_per_prev;
				this->m_time_prev = o.m_time_prev;
				return *this;
			}
			virtual ~AnimControler(void) noexcept {}
		public:
			const float&	GetPer(void) const noexcept { return this->m_per; }
			const float&	GetTime(void) const noexcept { return this->m_time; }
			float			GetTotalTime(void) const noexcept { return this->m_AllTime; }
			float			GetTimePer(void) const noexcept { return (GetTotalTime() > 0) ? GetTime() / GetTotalTime() : 1.f; }
		public:
			void			Reset(void) noexcept {
				this->m_per = 0.f;
				this->m_time = 0.f;
			}
			void			SetPer(float value) noexcept { this->m_per = value; }
			void			SetTime(float value) noexcept { this->m_time = value; }
		public:
			void			Set(MV1* model, size_t AnimIndex, const MV1* model_haveanim = nullptr) noexcept {
				this->m_handle.Attach(model, AnimIndex, model_haveanim);
				Reset();
				FlipAnim();
				this->m_AllTime = this->m_handle.GetTotalTime();
			}
			void			Update(bool loop, float speed) noexcept {
				this->m_time += speed * 30.f * DeltaTime;
				if (loop) {
					if (speed >= 0.f) {
						if (this->m_time >= GetTotalTime()) {
							this->m_time = 0.f;
						}
					}
					else {
						if (this->m_time <= 0.f) {
							this->m_time = GetTotalTime();
						}
					}
				}
				else {
					this->m_time = std::clamp(this->m_time, 0.f, GetTotalTime());
				}
			}
			void			FlipAnim(void) noexcept {
				if (this->m_time_prev != GetTime()) {
					this->m_time_prev = GetTime();
					this->m_handle.SetTime(GetTime());
				}
				if (this->m_per_prev != GetPer()) {
					this->m_per_prev = GetPer();
					this->m_handle.SetBlendRate(GetPer());
				}
			}
		};
	private:
		std::vector<AnimControler>	m_AnimControler;
		size_t						m_AnimControlerSize{};
	public:
		MV1(void) noexcept {}
		MV1(const MV1&) = delete;
		MV1(MV1&&) = delete;
		MV1& operator=(const MV1&) = delete;
		MV1& operator=(MV1&&) = delete;
		virtual ~MV1(void) noexcept {}
	protected:
		void			Dispose_Sub(void) noexcept override {
			MV1DeleteModel(Util::DXHandle::get());
			this->m_AnimControler.clear();
			this->m_AnimControlerSize = 0;
		}
	public:
		// 読み込み
		static void		Load(std::basic_string_view<TCHAR> FileName, MV1* targetMV1, int mode = DX_LOADMODEL_PHYSICS_LOADCALC) noexcept {
			if (mode != DX_LOADMODEL_PHYSICS_LOADCALC) {
				MV1SetLoadModelUsePhysicsMode(mode);
			}
			targetMV1->SetHandleDirect(DxLib::MV1LoadModelWithStrLen(FileName.data(), FileName.length()));
			if (mode != DX_LOADMODEL_PHYSICS_LOADCALC) {
				MV1SetLoadModelUsePhysicsMode(DX_LOADMODEL_PHYSICS_LOADCALC);
			}
			targetMV1->m_AnimControler.clear();
			targetMV1->m_AnimControlerSize = 0;
			return;
		}
		static void		SetAnime(MV1* targetMV1, const MV1& animPaletteMV1) noexcept {
			// モデルハンドルが読めていない場合は待つ
			{
				while (ProcessMessage() == 0) {
					if ((CheckHandleASyncLoad(targetMV1->get()) == TRUE) && (CheckHandleASyncLoad(animPaletteMV1.get()) == TRUE)) {
						continue;
					}
					break;
				}
			}
			// エラー
			if (MV1GetAnimNum(animPaletteMV1.get()) < 0) {
				//printfDx("error");
				//WaitKey();
				return;
			}
			targetMV1->m_AnimControlerSize = static_cast<size_t>(MV1GetAnimNum(animPaletteMV1.get()));
			targetMV1->m_AnimControler.resize(targetMV1->m_AnimControlerSize);
			if (targetMV1->GetAnimNum() > 0) {
				for (size_t loop = 0; loop < targetMV1->GetAnimNum(); ++loop) {
					targetMV1->SetAnim(loop).Set(targetMV1, loop, &animPaletteMV1);
				}
			}
			return;
		}
		void			Duplicate(const MV1& o) noexcept {
			Util::DXHandle::SetHandleDirect(DxLib::MV1DuplicateModel(o.get()));
		}
	public: // getter
		// 共通
		float			GetOpacityRate(void) const noexcept { return MV1GetOpacityRate(Util::DXHandle::get()); }
		Util::Matrix4x4	GetMatrix(void) const noexcept { return MV1GetMatrix(Util::DXHandle::get()); }
		// currentFrame
		Util::Matrix4x4	GetFrameLocalMatrix(int frame) const noexcept { return MV1GetFrameLocalMatrix(Util::DXHandle::get(), frame); }
		Util::Matrix4x4	GetFrameLocalWorldMatrix(int frame) const noexcept { return MV1GetFrameLocalWorldMatrix(Util::DXHandle::get(), frame); }
		Util::VECTOR3D	GetFramePosition(int frame) const noexcept { return MV1GetFramePosition(Util::DXHandle::get(), frame); }
		int				GetBoneNum(void) const noexcept { return MV1GetFrameNum(Util::DXHandle::get()); }
		int				GetFrameParent(int frame) const noexcept { return MV1GetFrameParent(Util::DXHandle::get(), frame); }
		int				GetFrameChild(int frame, int p2) const noexcept { return MV1GetFrameChild(Util::DXHandle::get(), frame, p2); }
		int				GetFrameChildNum(int frame) const noexcept { return MV1GetFrameChildNum(Util::DXHandle::get(), frame); }
		std::string		GetFrameName(int frame) const noexcept { return MV1GetFrameName(Util::DXHandle::get(), frame); }

		int FindFrameByName(const std::string& name) const noexcept {
			for (int loop = 0,Max = GetBoneNum(); loop < Max; ++loop) {
				if (GetFrameName(loop) == name) {
					return loop;
				}
			}
			return -1;
		}

		Util::Matrix4x4	GetParentFrameWorldMatrix(int frame) const noexcept { return GetFrameLocalWorldMatrix(GetFrameParent(frame)); }
		Util::Matrix4x4	GetChildFrameWorldMatrix(int frame, int ID) const noexcept { return GetFrameLocalWorldMatrix(GetFrameChild(frame, ID)); }
		// Material
		int				GetMaterialNum(void) const noexcept { return MV1GetMaterialNum(Util::DXHandle::get()); }
		std::string		GetMaterialName(int material) const noexcept { return MV1GetMaterialName(Util::DXHandle::get(), material); }
		// Mesh
		int				GetMeshNum(void) const noexcept { return MV1GetMeshNum(Util::DXHandle::get()); }
		Util::VECTOR3D	GetMeshMaxPosition(int mesh) const noexcept { return MV1GetMeshMaxPosition(Util::DXHandle::get(), mesh); }
		Util::VECTOR3D	GetMeshMinPosition(int mesh) const noexcept { return MV1GetMeshMinPosition(Util::DXHandle::get(), mesh); }
		bool			GetMeshSemiTransState(int mesh) const noexcept { return (MV1GetMeshSemiTransState(Util::DXHandle::get(), mesh) == TRUE); }
		// Shape
		int				SearchShape(const char* str) const noexcept { return MV1SearchShape(Util::DXHandle::get(), str); }
	public: // setter
		// 描画
		bool			DrawModel(void) const noexcept { return MV1DrawModel(Util::DXHandle::get()) == TRUE; }
		bool			DrawFrame(int frame) const noexcept { return MV1DrawFrame(Util::DXHandle::get(), frame) == TRUE; }
		bool			DrawMesh(int mesh) const noexcept { return MV1DrawMesh(Util::DXHandle::get(), mesh) == TRUE; }
		void			Draw(bool IsBoned) noexcept {
			for (int loop = 0, max = MV1GetTriangleListNum(this->get()); loop < max; ++loop) {
				switch (MV1GetTriangleListVertexType(this->get(), loop)) {
				case DX_MV1_VERTEX_TYPE_1FRAME:
				case DX_MV1_VERTEX_TYPE_NMAP_1FRAME:
					if (IsBoned) { continue; }
					// 剛体メッシュの場合の処理
					MV1DrawTriangleList(this->get(), loop);
					break;
				case DX_MV1_VERTEX_TYPE_4FRAME:
				case DX_MV1_VERTEX_TYPE_NMAP_4FRAME:
					if (!IsBoned) { continue; }
					// スキニングメッシュの場合の処理
					MV1DrawTriangleList(this->get(), loop);
					break;
				default:
					break;
				}
			}
		}
		// 共通
		bool			SetOpacityRate(float alpha) const noexcept { return MV1SetOpacityRate(Util::DXHandle::get(), alpha) == TRUE; }
		bool			SetMatrix(const Util::Matrix4x4& mat) const noexcept { return MV1SetMatrix(Util::DXHandle::get(), mat.get()) == TRUE; }
		// currentFrame
		bool			SetFrameLocalMatrix(int frame, Util::Matrix4x4 mat) const noexcept { return MV1SetFrameUserLocalMatrix(Util::DXHandle::get(), frame, mat.get()) == TRUE; }
		void			ResetFrameUserLocalMatrix(int frame) const noexcept { MV1ResetFrameUserLocalMatrix(Util::DXHandle::get(), frame); }
		// Material
		void			SetMaterialDrawAlphaTestAll(bool Enable, int mode, int param) const noexcept { MV1SetMaterialDrawAlphaTestAll(Util::DXHandle::get(), Enable ? TRUE : FALSE, mode, param); }
		void			SetMaterialDrawAlphaTest(int matrix, bool Enable, int mode, int param) const noexcept { MV1SetMaterialDrawAlphaTest(Util::DXHandle::get(), matrix, Enable ? TRUE : FALSE, mode, param); }
		void			SetMaterialTypeAll(int mode) const noexcept { MV1SetMaterialTypeAll(Util::DXHandle::get(), mode); }
		void			SetMaterialDifColor(int material, COLOR_F color) const noexcept { MV1SetMaterialDifColor(Util::DXHandle::get(), material, color); }
		void			SetMaterialSpcColor(int material, COLOR_F color) const noexcept { MV1SetMaterialSpcColor(Util::DXHandle::get(), material, color); }
		void			SetMaterialAmbColor(int material, COLOR_F color) const noexcept { MV1SetMaterialAmbColor(Util::DXHandle::get(), material, color); }
		void			SetMaterialSpcPower(int material, float power) const noexcept { MV1SetMaterialSpcPower(Util::DXHandle::get(), material, power); }
		void			SetMaterialDrawAddColorAll(int r, int g, int b) const noexcept { MV1SetMaterialDrawAddColorAll(Util::DXHandle::get(), r, g, b); }
		void			SetMaterialOpacityRate(int material, float alpha) const noexcept { MV1SetMeshOpacityRate(Util::DXHandle::get(), material, alpha); }
		// Shape
		bool			SetShapeRate(int Shapeindex, float Per) const noexcept { return MV1SetShapeRate(Util::DXHandle::get(), Shapeindex, Per) == TRUE; }
		// アニメーション
		AnimControler&	SetAnim(size_t animeID) noexcept { return this->m_AnimControler[animeID]; }
		const AnimControler&	GetAnim(size_t animeID) const noexcept { return this->m_AnimControler[animeID]; }
		size_t			GetAnimNum(void) const noexcept { return this->m_AnimControlerSize; }
		void			FlipAnim(size_t animeID) noexcept { SetAnim(animeID).FlipAnim(); }
		void			FlipAnimAll(void) noexcept {
			for (auto& a : this->m_AnimControler) {
				a.FlipAnim();
			}
		}
		// 物理演算
		bool			PhysicsResetState(void) const noexcept { return MV1PhysicsResetState(Util::DXHandle::get()) == TRUE; }
		bool			PhysicsCalculation(float TimeMS) const noexcept { return MV1PhysicsCalculation(Util::DXHandle::get(), TimeMS) == TRUE; }
		// 当たり判定
		bool			SetupCollInfo(int x = 32, int y = 8, int z = 32, int frame = InvalidID, int mesh = InvalidID) const noexcept { return MV1SetupCollInfo(Util::DXHandle::get(), frame, x, y, z, mesh) == 0; }
		bool			TerminateCollInfo(int frame = InvalidID, int mesh = InvalidID) const noexcept { return MV1TerminateCollInfo(Util::DXHandle::get(), frame, mesh) == 0; }
		bool			RefreshCollInfo(int frame = InvalidID, int mesh = InvalidID) const noexcept { return MV1RefreshCollInfo(Util::DXHandle::get(), frame, mesh) == 0; }
		MV1_COLL_RESULT_POLY		CollCheck_Line(const Util::VECTOR3D& start, const Util::VECTOR3D& end, int frame = InvalidID, int mesh = InvalidID) const noexcept { return MV1CollCheck_Line(Util::DXHandle::get(), frame, start.get(), end.get(), mesh); }
		MV1_COLL_RESULT_POLY_DIM	CollCheck_Sphere(const Util::VECTOR3D& start, float range, int frame = InvalidID, int mesh = InvalidID) const noexcept { return MV1CollCheck_Sphere(Util::DXHandle::get(), frame, start.get(), range, mesh); }
		MV1_COLL_RESULT_POLY_DIM	CollCheck_Capsule(const Util::VECTOR3D& start, const Util::VECTOR3D& end, float range, int frame = InvalidID, int mesh = InvalidID) const noexcept { return MV1CollCheck_Capsule(Util::DXHandle::get(), frame, start.get(), end.get(), range, mesh); }
		// その他
		void			SetDifColorScale(COLOR_F color) const noexcept { MV1SetDifColorScale(Util::DXHandle::get(), color); }
		void			SetAmbColorScale(COLOR_F color) const noexcept { MV1SetAmbColorScale(Util::DXHandle::get(), color); }
		void			SetSpcColorScale(COLOR_F color) const noexcept { MV1SetSpcColorScale(Util::DXHandle::get(), color); }
		void			SaveModelToMV1File(std::basic_string_view<TCHAR> FileName, int  SaveType = MV1_SAVETYPE_NORMAL, int AnimMHandle = InvalidID, int AnimNameCheck = TRUE, int Normal8BitFlag = 1, int Position16BitFlag = 1, int Weight8BitFlag = 0, int Anim16BitFlag = 1) const noexcept { MV1SaveModelToMV1FileWithStrLen(Util::DXHandle::get(), FileName.data(), FileName.length(), SaveType, AnimMHandle, AnimNameCheck, Normal8BitFlag, Position16BitFlag, Weight8BitFlag, Anim16BitFlag); }
		void			SetPrioritizePhysicsOverAnimFlag(bool flag) const noexcept { MV1SetPrioritizePhysicsOverAnimFlag(Util::DXHandle::get(), flag ? TRUE : FALSE); }
	};


	struct BoneInfo {
		int boneId{ InvalidID };
		Util::Matrix4x4 localMat{}; // 初期ローカル行列
		Util::Matrix4x4 worldMat{}; // 初期ワールド行列
	};

	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	// IK
	/*------------------------------------------------------------------------------------------------------------------------------------------*/
	static void			CalcIK(
		Util::MV1* pObj,
		const Util::VECTOR3D& AimLocalVec,
		const BoneInfo& Arm,
		const BoneInfo& Arm2,
		const BoneInfo& Wrist,
		const Util::Matrix4x4& DirMat) noexcept {

		pObj->ResetFrameUserLocalMatrix(Arm.boneId);
		pObj->ResetFrameUserLocalMatrix(Arm2.boneId);
		pObj->ResetFrameUserLocalMatrix(Wrist.boneId);
		//*
		pObj->SetFrameLocalMatrix(Arm.boneId, Arm.localMat);
		pObj->SetFrameLocalMatrix(Arm2.boneId, Arm2.localMat);
		pObj->SetFrameLocalMatrix(Wrist.boneId, Wrist.localMat);
		//*/
		const Util::VECTOR3D posArm = pObj->GetFramePosition(Arm.boneId);
		const Util::VECTOR3D posArm2 = pObj->GetFramePosition(Arm2.boneId);
		const Util::VECTOR3D posWrist = pObj->GetFramePosition(Wrist.boneId);
		const Util::VECTOR3D posTarget = DirMat.pos();

		const float lenUpper = (posArm2 - posArm).magnitude();
		const float lenLower = (posWrist - posArm2).magnitude();
		const Util::VECTOR3D vecTarget = posTarget - posArm;

		Util::Matrix3x3 toLocalRot;
		Util::VECTOR3D currentDir;
		Util::VECTOR3D targetDir;
		// 基準
		toLocalRot = Util::Matrix3x3::Get33DX(pObj->GetParentFrameWorldMatrix(Arm.boneId)).inverse();
		Util::VECTOR3D localTarget = Util::Matrix3x3::Vtrans(vecTarget.normalized(), toLocalRot);

		// 上腕
		Util::VECTOR3D bendDir = AimLocalVec - localTarget * Util::VECTOR3D::Dot(AimLocalVec, localTarget);		// ターゲットに対して垂直なひじの曲げ方向を作る
		if (bendDir.sqrMagnitude() > 1e-6f) {
			bendDir = bendDir.normalized();
		}
		else {
			bendDir = Util::VECTOR3D::back(); // 平行時のフォールバック
		}

		float cos_t = std::clamp(Util::GetCosFormula(lenLower, lenUpper, vecTarget.magnitude()), -1.0f, 1.0f);
		float sin_t = std::sqrtf(1.0f - cos_t * cos_t);
		currentDir = Util::Matrix3x3::Vtrans(posArm2 - posArm, toLocalRot);
		targetDir = localTarget * cos_t + bendDir * sin_t;
		pObj->SetFrameLocalMatrix(Arm.boneId, Util::Matrix3x3::RotVec2(currentDir, targetDir).Get44DX() * Arm.localMat);
		// 下腕
		toLocalRot = Util::Matrix3x3::Get33DX(pObj->GetParentFrameWorldMatrix(Arm2.boneId)).inverse();
		currentDir = Util::Matrix3x3::Vtrans(pObj->GetFramePosition(Wrist.boneId) - pObj->GetFramePosition(Arm2.boneId), toLocalRot);
		targetDir = Util::Matrix3x3::Vtrans(posTarget - pObj->GetFramePosition(Arm2.boneId), toLocalRot);
		pObj->SetFrameLocalMatrix(Arm2.boneId, Util::Matrix3x3::RotVec2(currentDir, targetDir).Get44DX() * Arm2.localMat);
		// 手
		toLocalRot = Util::Matrix3x3::Get33DX(pObj->GetParentFrameWorldMatrix(Wrist.boneId)).inverse();
		pObj->SetFrameLocalMatrix(Wrist.boneId, (Util::Matrix3x3::Get33DX(DirMat) * toLocalRot).Get44DX() * Wrist.localMat.translate());
	}

	static void			IK_Arm(Util::MV1* pObj,
		const BoneInfo& Arm,
		const BoneInfo& Arm2,
		const BoneInfo& Wrist,
		const Util::Matrix4x4& DirMat, float XPer) noexcept {

		Util::Matrix3x3 toLocalRot = Util::Matrix3x3::Get33DX(pObj->GetParentFrameWorldMatrix(Arm.boneId)).inverse();
		Util::VECTOR3D targetVec = Util::Matrix3x3::Vtrans((DirMat.pos() - pObj->GetFramePosition(Arm.boneId)).normalized(), toLocalRot);
		Util::VECTOR3D AimLocalVec = Util::VECTOR3D::vget(XPer, -1.f, targetVec.y / -abs(targetVec.z)).normalized();//曲げる方向を指すローカル値

		CalcIK(
			pObj, AimLocalVec,
			Arm,
			Arm2,
			Wrist,
			DirMat);
	}

	// 三角とカプセルとの判定
	static bool GetHitCapsuleToTriangle(const Util::VECTOR3D& startpos, const Util::VECTOR3D& endpos, float size, const Util::VECTOR3D& tri_p1, const Util::VECTOR3D& tri_p2, const Util::VECTOR3D& tri_p3) noexcept {
		return HitCheck_Capsule_Triangle(startpos.get(), endpos.get(), size, tri_p1.get(), tri_p2.get(), tri_p3.get()) == TRUE;
	}

	// プレイヤー関係の定義
	constexpr auto PLAYER_HIT_TRYNUM = (16);					// 壁押し出し処理の最大試行回数;
	constexpr auto PLAYER_ENUM_MIN_SIZE		 = (0.1f * Scale3DRate);		// 周囲のポリゴン検出に使用する球の初期サイズ
	constexpr auto PLAYER_ENUM_DEFAULT_SIZE	 = (1.6f * Scale3DRate);		// 周囲のポリゴン検出に使用する球の初期サイズ
	constexpr auto PLAYER_HIT_WIDTH			 = (0.6f * Scale3DRate);		// 当たり判定カプセルの半径
	constexpr auto PLAYER_HIT_HEIGHT			 = (1.6f * Scale3DRate);		// 当たり判定カプセルの高さ
	constexpr auto PLAYER_HIT_SLIDE_LENGTH		 = (0.005f * Scale3DRate);	// 一度の壁押し出し処理でスライドさせる距離
	//壁判定ユニバーサル
	static bool col_wall(const Util::VECTOR3D& OldPos, Util::VECTOR3D* NowPos, const std::vector<std::pair<const MV1*,int>>& col_obj_t) noexcept {
		if (col_obj_t.size() == 0) { return false; }
		auto MoveVector = *NowPos - OldPos;
		//MoveVector.y = (0);
		// プレイヤーの周囲にあるステージポリゴンを取得する( 検出する範囲は移動距離も考慮する )
		std::vector<MV1_COLL_RESULT_POLY> kabe_;// 壁ポリゴンと判断されたポリゴンの構造体のアドレスを保存しておく
		for (const auto& objs : col_obj_t) {
			if (objs.second != 0) { continue; }
			if ((&objs - &col_obj_t.front()) != 0) {
				if (GetMinLenSegmentToPoint(OldPos, OldPos + Util::VECTOR3D::up(), objs.first->GetMatrix().pos()) >=
					(20.f * Scale3DRate + PLAYER_ENUM_DEFAULT_SIZE + MoveVector.magnitude())) {
					continue;
				}
			}
			auto HitDim = objs.first->CollCheck_Sphere(OldPos, PLAYER_ENUM_DEFAULT_SIZE + MoveVector.magnitude());
			// 検出されたポリゴンが壁ポリゴン( ＸＺ平面に垂直なポリゴン )か床ポリゴン( ＸＺ平面に垂直ではないポリゴン )かを判断する
			for (int i = 0; i < HitDim.HitNum; ++i) {
				auto& h_d = HitDim.Dim[i];
				//壁ポリゴンと判断された場合でも、プレイヤーのＹ座標＋PLAYER_ENUM_MIN_SIZEより高いポリゴンのみ当たり判定を行う
				if (
					(abs(atan2f(h_d.Normal.y, std::hypotf(h_d.Normal.x, h_d.Normal.z))) <= deg2rad(60))
					&& (h_d.Position[0].y > OldPos.y + PLAYER_ENUM_MIN_SIZE || h_d.Position[1].y > OldPos.y + PLAYER_ENUM_MIN_SIZE || h_d.Position[2].y > OldPos.y + PLAYER_ENUM_MIN_SIZE)
					&& (h_d.Position[0].y < OldPos.y + PLAYER_ENUM_DEFAULT_SIZE || h_d.Position[1].y < OldPos.y + PLAYER_ENUM_DEFAULT_SIZE || h_d.Position[2].y < OldPos.y + PLAYER_ENUM_DEFAULT_SIZE)
					) {
					kabe_.emplace_back(h_d);// ポリゴンの構造体のアドレスを壁ポリゴンポインタ配列に保存する
				}
			}
			MV1CollResultPolyDimTerminate(HitDim);	// 検出したプレイヤーの周囲のポリゴン情報を開放する
		}
		bool HitFlag = false;
		// 壁ポリゴンとの当たり判定処理
		if (kabe_.size() > 0) {
			HitFlag = false;
			for (auto& h_d : kabe_) {
				if (GetHitCapsuleToTriangle(*NowPos + Util::VECTOR3D::up() * (PLAYER_HIT_WIDTH + 0.1f), *NowPos + Util::VECTOR3D::up() * (PLAYER_HIT_HEIGHT), PLAYER_HIT_WIDTH, h_d.Position[0], h_d.Position[1], h_d.Position[2])) {				// ポリゴンとプレイヤーが当たっていなかったら次のカウントへ
					HitFlag = true;// ここにきたらポリゴンとプレイヤーが当たっているということなので、ポリゴンに当たったフラグを立てる
					if (MoveVector.magnitude() >= 0.001f) {	// x軸かz軸方向に 0.001f 以上移動した場合は移動したと判定
						// 壁に当たったら壁に遮られない移動成分分だけ移動する
						*NowPos = Util::VECTOR3D::Cross(h_d.Normal, Util::VECTOR3D::Cross(MoveVector, h_d.Normal)) + OldPos;
						//NowPos->y(OldPos.y);
						bool j = false;
						for (auto& h_d2 : kabe_) {
							if (GetHitCapsuleToTriangle(*NowPos + Util::VECTOR3D::up() * (PLAYER_HIT_WIDTH + 0.1f), *NowPos + Util::VECTOR3D::up() * (PLAYER_HIT_HEIGHT), PLAYER_HIT_WIDTH, h_d2.Position[0], h_d2.Position[1], h_d2.Position[2])) {
								j = true;
								break;// 当たっていたらループから抜ける
							}
						}
						if (!j) {
							HitFlag = false;
							break;//どのポリゴンとも当たらなかったということなので壁に当たったフラグを倒した上でループから抜ける
						}
					}
					else {
						break;
					}
				}
			}
			if (HitFlag) {		// 壁に当たっていたら壁から押し出す処理を行う
				for (int k = 0; k < PLAYER_HIT_TRYNUM; ++k) {			// 壁からの押し出し処理を試みる最大数だけ繰り返し
					bool HitF = false;
					for (auto& h_d : kabe_) {
						if (GetHitCapsuleToTriangle(*NowPos + Util::VECTOR3D::up() * (PLAYER_HIT_WIDTH + 0.1f), *NowPos + Util::VECTOR3D::up() * (PLAYER_HIT_HEIGHT), PLAYER_HIT_WIDTH, h_d.Position[0], h_d.Position[1], h_d.Position[2])) {// プレイヤーと当たっているかを判定
							*NowPos += Util::VECTOR3D(h_d.Normal) * PLAYER_HIT_SLIDE_LENGTH;					// 当たっていたら規定距離分プレイヤーを壁の法線方向に移動させる
							//NowPos->y(OldPos.y);
							bool j = false;
							for (auto& h_d2 : kabe_) {
								if (GetHitCapsuleToTriangle(*NowPos + Util::VECTOR3D::up() * (PLAYER_HIT_WIDTH + 0.1f), *NowPos + Util::VECTOR3D::up() * (PLAYER_HIT_HEIGHT), PLAYER_HIT_WIDTH, h_d2.Position[0], h_d2.Position[1], h_d2.Position[2])) {// 当たっていたらループを抜ける
									j = true;
									break;
								}
							}
							if (!j) {// 全てのポリゴンと当たっていなかったらここでループ終了
								break;
							}
							HitF = true;
						}
					}
					if (!HitF) {//全部のポリゴンで押し出しを試みる前に全ての壁ポリゴンと接触しなくなったということなのでループから抜ける
						break;
					}
				}
			}
			kabe_.clear();
		}
		return HitFlag;
	}
};

namespace Util {
	// 三角形(p0, p1, p2)上の点qに対する最近接点を求めるヘルパー
	static VECTOR3D ClosestPointOnTriangle(const VECTOR3D& q, const VECTOR3D& p0, const VECTOR3D& p1, const VECTOR3D& p2) noexcept {
		VECTOR3D ab = p1 - p0;
		VECTOR3D ac = p2 - p0;
		VECTOR3D ap = q - p0;

		float d1 = VECTOR3D::Dot(ab, ap);
		float d2 = VECTOR3D::Dot(ac, ap);
		if (d1 <= 0.0f && d2 <= 0.0f) return p0;

		VECTOR3D bp = q - p1;
		float d3 = VECTOR3D::Dot(ab, bp);
		float d4 = VECTOR3D::Dot(ac, bp);
		if (d3 >= 0.0f && d4 <= d3) return p1;

		float vc = d1 * d4 - d3 * d2;
		if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
			float v = d1 / (d1 - d3);
			return p0 + ab * v;
		}

		VECTOR3D cp = q - p2;
		float d5 = VECTOR3D::Dot(ab, cp);
		float d6 = VECTOR3D::Dot(ac, cp);
		if (d6 >= 0.0f && d5 <= d6) return p2;

		float vb = d5 * d2 - d1 * d6;
		if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
			float w = d2 / (d2 - d6);
			return p0 + ac * w;
		}

		float va = d3 * d6 - d5 * d4;
		if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
			float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
			return p1 + (p2 - p1) * w;
		}

		float denom = 1.0f / (va + vb + vc);
		float v = vb * denom;
		float w = vc * denom;
		return p0 + ab * v + ac * w;
	}

	// 壁判定（OBB版）：マップの壁ポリゴンからOBBを押し戻す
	static bool col_wall_obb(ChairOBB& chair, const std::vector<std::pair<const MV1*, int>>& col_obj_t) noexcept {
		if (col_obj_t.empty() || chair.mass <= 0.0f) { return false; }

		VECTOR3D centerWorld = chair.GetWorldCenter();
		VECTOR3D halfSize = chair.GetHalfSize();
		float boundRadius = halfSize.magnitude();

		// OBBの周囲にある壁ポリゴンを収集
		std::vector<MV1_COLL_RESULT_POLY> kabe_;
		for (const auto& objs : col_obj_t) {
			if (objs.second != 0) { continue; }
			auto HitDim = objs.first->CollCheck_Sphere(centerWorld, boundRadius + 0.5f * Scale3DRate);
			for (int i = 0; i < HitDim.HitNum; ++i) {
				auto& h_d = HitDim.Dim[i];
				// 壁ポリゴン（法線の仰角が60度以下）かつ、OBBの高さ範囲と重なるものを抽出
				float minTriY = std::min({ h_d.Position[0].y, h_d.Position[1].y, h_d.Position[2].y });
				float maxTriY = std::max({ h_d.Position[0].y, h_d.Position[1].y, h_d.Position[2].y });
				float obbMinY = centerWorld.y - halfSize.y + PLAYER_ENUM_MIN_SIZE;
				float obbMaxY = centerWorld.y + halfSize.y;

				if ((std::abs(std::atan2f(h_d.Normal.y, std::hypotf(h_d.Normal.x, h_d.Normal.z))) <= deg2rad(60)) &&
					(maxTriY > obbMinY) && (minTriY < obbMaxY)) {
					kabe_.emplace_back(h_d);
				}
			}
			MV1CollResultPolyDimTerminate(HitDim);
		}

		if (kabe_.empty()) { return false; }

		bool hitAny = false;
		// 壁からの押し出し反復処理
		for (int tryIdx = 0; tryIdx < PLAYER_HIT_TRYNUM; ++tryIdx) {
			bool hitInPass = false;
			Matrix4x4 matWorld = chair.mat;
			Matrix4x4 matInv = matWorld.inverse();
			centerWorld = chair.GetWorldCenter();

			for (const auto& h_d : kabe_) {
				VECTOR3D wallNormal = VECTOR3D(h_d.Normal);
				wallNormal.y = 0.0f;
				if (wallNormal.sqrMagnitude() < 1e-6f) { continue; }
				wallNormal = wallNormal.normalized();

				// 壁の法線と逆向き（壁に最も突き刺さっている方向）のOBBローカル支持点を求める
				VECTOR3D invNormalLocal = Matrix4x4::Vtrans(wallNormal * -1.0f, matWorld.rotation().inverse());
				VECTOR3D supportLocal = VECTOR3D::vget(
					(invNormalLocal.x >= 0.0f) ? chair.maxPos.x : chair.minPos.x,
					(chair.minPos.y + chair.maxPos.y) * 0.5f,
					(invNormalLocal.z >= 0.0f) ? chair.maxPos.z : chair.minPos.z
				);
				VECTOR3D supportWorld = Matrix4x4::Vtrans(supportLocal, matWorld);

				// 支持点から壁三角形上の最近接点を取得
				VECTOR3D closestPt = ClosestPointOnTriangle(supportWorld, h_d.Position[0], h_d.Position[1], h_d.Position[2]);

				// 最近接点をOBBローカル空間へ変換し、OBB内部に侵入しているか判定
				VECTOR3D closestLocal = Matrix4x4::Vtrans(closestPt, matInv);
				if (closestLocal.x >= chair.minPos.x && closestLocal.x <= chair.maxPos.x &&
					closestLocal.z >= chair.minPos.z && closestLocal.z <= chair.maxPos.z) {

					// 壁法線方向へのめり込み量を計算して押し戻す
					VECTOR3D toClosest = closestPt - supportWorld;
					float penetration = VECTOR3D::Dot(toClosest, wallNormal);
					if (penetration > 0.0f) {
						VECTOR3D pushVec = wallNormal * (penetration + 0.001f);
						chair.SetWorldCenter(centerWorld + pushVec);

						// 壁に角が当たった際のわずかな回転（壁沿いに向きが揃う挙動）
						VECTOR3D r = closestPt - centerWorld;
						r.y = 0.0f;
						float inertia = std::max((halfSize.x * halfSize.x + halfSize.z * halfSize.z) * 2.0f, 1e-3f);
						float torqueY = VECTOR3D::Cross(r, pushVec).y;
						float rotRadY = std::clamp(torqueY / inertia, -deg2rad(5.0f), deg2rad(5.0f));
						chair.RotateWorldY(rotRadY);

						hitAny = true;
						hitInPass = true;
						break; // 姿勢が変わったので次のパスで再評価
					}
				}
			}

			if (!hitInPass) {
				break;
			}
		}

		return hitAny;
	}
}
