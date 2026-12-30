#pragma once

enum class CharaAnim {
	Aim,
	Away,
	Load1Empty,
	Load1Start,
	Load1ing,
	Load1End,
	Load2Empty,
	Load2Start,
	Load2ing,
	Load2End,
	Ready,
	Cock,
	Watch,
	ADS,
	Wait,
	WaitGlove,
	WaitRun,
	GunRun,
	Max,
};

static constexpr const char* EnumCharaAnimName[static_cast<size_t>(CharaAnim::Max)] = {
	"aim",
	"away",
	"load1empty",
	"load1start",
	"load1ing",
	"load1end",
	"load2empty",
	"load2start",
	"load2ing",
	"load2end",
	"ready",
	"cock",
	"watch",
	"ADS",
	"wait",
	"waitglove",
	"run",
	"gunrun",
};

// キャラクターおよびリグモデルのボーン識別子
enum class CharaBone {
	Center,
	SlingPos, SlingZVec, SlingYVec, // スリング（銃を吊るす位置・向き）用ダミーボーン
	RightArm, RightArm2, RightWrist,
	LeftArm, LeftArm2, LeftWrist,
	LeftP, RightP,				   // 外部親（弾薬などを保持する基準ボーン）
	RightEye,
	UpperBody, UpperBody2, Neck, Head, Eyes,
	BottomBody,
	LeftShoulderP, LeftHandTwist,
	RightShoulderP, RightHandTwist,
	LeftThumb0, LeftThumb1, LeftThumb2,
	LeftIndex0, LeftIndex1, LeftIndex2, LeftIndex3,
	LeftMiddle0, LeftMiddle1, LeftMiddle2, LeftMiddle3,
	LeftRing0, LeftRing1, LeftRing2, LeftRing3,
	LeftLittle0, LeftLittle1, LeftLittle2, LeftLittle3,
	RightThumb0, RightThumb1, RightThumb2,
	RightIndex1, RightIndex2, RightIndex3,
	RightMiddle0, RightMiddle1, RightMiddle2, RightMiddle3,
	RightRing0, RightRing1, RightRing2, RightRing3,
	RightLittle0, RightLittle1, RightLittle2, RightLittle3,
	Dummy, // 腕IKダミー（リグ側での銃の基準位置）

	LeftLeg1, RightLeg1,
	LeftLeg2, RightLeg2,
	LeftLeg3, RightLeg3,

	Max,
};
// CharaBoneに対応するPMXモデル上の日本語ボーン名
static constexpr const char* CharaBoneName[static_cast<size_t>(CharaBone::Max)] = {
	"センター",
	"SlingPos", "SlingZVec", "SlingYVec",
	"右腕", "右ひじ", "右手首",
	"左腕", "左ひじ", "左手首",
	"左手外部親", "右手外部親",
	"右目",
	"上半身", "上半身2", "首", "頭", "両目",
	"下半身",
	"左肩P", "左手捩",
	"右肩P", "右手捩",
	"左親指０", "左親指１", "左親指２",
	"左人指０", "左人指１", "左人指２", "左人指３",
	"左中指０", "左中指１", "左中指２", "左中指３",
	"左薬指０", "左薬指１", "左薬指２", "左薬指３",
	"左小指０", "左小指１", "左小指２", "左小指３",
	"右親指０", "右親指１", "右親指２",
	"右人指１", "右人指２", "右人指３",
	"右中指０", "右中指１", "右中指２", "右中指３",
	"右薬指０", "右薬指１", "右薬指２", "右薬指３",
	"右小指０", "右小指１", "右小指２", "右小指３",
	"腕IKダミー",

	"左足","右足",
	"左ひざ","右ひざ",
	"左足首","右足首",
};
