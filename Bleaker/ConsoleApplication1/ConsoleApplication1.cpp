#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>
#include <cmath>
#include <random>
#include <cstdint>

#pragma pack(push, 1)
struct VmdHeader {
    char header[30];    // "Vocaloid Motion Data 0002"
    char modelName[20]; // モデル名
};

struct VmdMotion {
    char boneName[15];         // ボーン名（Shift-JIS）
    uint32_t frameNo;          // フレーム番号
    float location[3];         // 位置 (X, Y, Z)
    float rotation[4];         // 回転クォータニオン (X, Y, Z, W)
    uint8_t interpolation[64]; // 補間曲線データ
};
#pragma pack(pop)

void MultiplyQuat(const float q1[4], const float q2[4], float out[4]) {
    float x1 = q1[0], y1 = q1[1], z1 = q1[2], w1 = q1[3];
    float x2 = q2[0], y2 = q2[1], z2 = q2[2], w2 = q2[3];
    out[0] = w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2;
    out[1] = w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2;
    out[2] = w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2;
    out[3] = w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2;
}

void AxisAngleToQuat(float ax, float ay, float az, float angleRad, float out[4]) {
    float len = std::sqrt(ax * ax + ay * ay + az * az);
    if (len < 1e-6f) {
        out[0] = out[1] = out[2] = 0.0f;
        out[3] = 1.0f;
        return;
    }
    ax /= len; ay /= len; az /= len;
    float half = angleRad * 0.5f;
    float s = std::sin(half);
    out[0] = ax * s;
    out[1] = ay * s;
    out[2] = az * s;
    out[3] = std::cos(half);
}

void SetSmoothInterpolation(uint8_t interp[64]) {
    for (int i = 0; i < 4; ++i) {
        uint8_t* p = &interp[i * 16];
        p[0] = 20;  p[4] = 20;  p[8] = 95;  p[12] = 115;
        p[1] = 20;  p[5] = 20;  p[9] = 95;  p[13] = 115;
        p[2] = 20;  p[6] = 20;  p[10] = 95; p[14] = 115;
        p[3] = 20;  p[7] = 20;  p[11] = 95; p[15] = 115;
    }
}

struct BoneInfo {
    std::string name;
    float initX, initY, initZ;
    float floorMargin; // 倒れた状態で床(Y=0)にめり込まない接地高さ
    float powerScale;  // パーツごとの吹っ飛びやすさ
};

void GenerateBenchRollingVmd(const std::string& filename, float dirX, float dirZ, uint32_t seed) {
    // ベンチPMDから抽出した bone2 ～ bone11 の初期座標と接地マージン
    std::vector<BoneInfo> partBones = {
        { "bone2",  -8.014f,  3.844f,  2.643f, 0.25f, 1.10f }, // 板パーツ群1
        { "bone3",  -8.027f,  4.904f,  1.056f, 0.25f, 1.15f }, // 板パーツ群2
        { "bone4",  -9.035f,  4.979f, -0.723f, 0.25f, 1.15f }, // 板パーツ群3
        { "bone5",  -9.048f,  4.985f, -3.337f, 0.25f, 1.10f }, // 板パーツ群4
        { "bone6",  -7.141f,  0.052f, -2.416f, 0.25f, 0.80f }, // 左脚フレーム（重め・低め）
        { "bone7",  -7.187f,  0.056f,  3.732f, 0.25f, 0.80f }, // 左脚フレーム
        { "bone8",   7.090f,  0.047f,  3.451f, 0.25f, 0.80f }, // 右脚フレーム
        { "bone9",   7.089f,  0.026f, -2.135f, 0.25f, 0.80f }, // 右脚フレーム
        { "bone10",  7.812f,  4.383f,  1.754f, 0.25f, 1.05f }, // 右側座面・背もたれパーツ
        { "bone11",  7.823f,  4.342f, -3.016f, 0.25f, 1.05f }  // 右側座面・背もたれパーツ
    };

    const uint32_t totalFrames = 60; // 60F完結
    const float gravity = -0.042f;   // 控えめな落下加速度
    const float restitution = 0.22f; // 跳ねすぎず「ゴロッ」と転がる低い反発係数

    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> distForward(0.32f, 0.58f);
    std::uniform_real_distribution<float> distSide(-0.15f, 0.15f);
    std::uniform_real_distribution<float> distUp(0.08f, 0.26f);
    std::uniform_real_distribution<float> distAxis(-0.35f, 0.35f);
    std::uniform_real_distribution<float> distRotSpeed(0.055f, 0.11f);

    std::vector<VmdMotion> motions;

    for (const auto& bone : partBones) {
        float forwardSpeed = distForward(rng) * bone.powerScale;
        float vx = dirX * forwardSpeed + distSide(rng);
        float vz = dirZ * forwardSpeed + distSide(rng);
        float vy = distUp(rng);

        // 吹っ飛ぶ方向に対して倒れ込む回転軸
        float baseAxisX = dirZ;
        float baseAxisZ = -dirX;
        float ax = baseAxisX + distAxis(rng);
        float ay = distAxis(rng) * 0.8f;
        float az = baseAxisZ + distAxis(rng);
        float rotSpeed = distRotSpeed(rng);

        float px = 0.0f, py = 0.0f, pz = 0.0f;
        float currentQuat[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

        for (uint32_t f = 0; f <= totalFrames; ++f) {
            VmdMotion m{};
            std::strncpy(m.boneName, bone.name.c_str(), 14);
            m.boneName[14] = '\0';

            m.frameNo = f;
            m.location[0] = px;
            m.location[1] = py;
            m.location[2] = pz;

            m.rotation[0] = currentQuat[0];
            m.rotation[1] = currentQuat[1];
            m.rotation[2] = currentQuat[2];
            m.rotation[3] = currentQuat[3];

            SetSmoothInterpolation(m.interpolation);
            motions.push_back(m);

            // 平面の床に接地した後の転がり摩擦処理
            float worldY = bone.initY + py;
            bool isGrounded = (worldY <= bone.floorMargin + 0.05f);

            if (isGrounded) {
                float groundFriction = (f > 35) ? 0.86f : 0.93f;
                vx *= groundFriction;
                vz *= groundFriction;
                rotSpeed *= (f > 35) ? 0.84f : 0.94f;
            }
            else {
                vx *= 0.98f;
                vz *= 0.98f;
            }

            px += vx;
            py += vy;
            pz += vz;
            vy += gravity;

            // 平面床（Y = 0）へのめり込み防止と控えめバウンド
            if (bone.initY + py < bone.floorMargin) {
                py = bone.floorMargin - bone.initY;
                if (vy < 0.0f) {
                    if (std::abs(vy) < 0.08f) {
                        vy = 0.0f;
                    }
                    else {
                        vy = -vy * restitution;
                        vx *= 0.78f;
                        vz *= 0.78f;
                    }
                }
            }

            // 52F以降はピタッと静止へ向かうよう収束
            if (f > 52) {
                vx *= 0.6f;
                vz *= 0.6f;
                rotSpeed *= 0.6f;
            }

            float deltaQuat[4];
            AxisAngleToQuat(ax, ay, az, rotSpeed, deltaQuat);
            float nextQuat[4];
            MultiplyQuat(currentQuat, deltaQuat, nextQuat);
            std::memcpy(currentQuat, nextQuat, sizeof(float) * 4);
        }
    }

    std::ofstream ofs(filename, std::ios::binary);
    if (!ofs) {
        std::cerr << filename << " を開けませんでした。\n";
        return;
    }

    VmdHeader header{};
    std::strcpy(header.header, "Vocaloid Motion Data 0002");
    std::strcpy(header.modelName, "bench");
    ofs.write(reinterpret_cast<const char*>(&header), sizeof(VmdHeader));

    uint32_t motionCount = static_cast<uint32_t>(motions.size());
    ofs.write(reinterpret_cast<const char*>(&motionCount), sizeof(uint32_t));
    ofs.write(reinterpret_cast<const char*>(motions.data()), sizeof(VmdMotion) * motionCount);

    uint32_t zeroCount = 0;
    ofs.write(reinterpret_cast<const char*>(&zeroCount), sizeof(uint32_t));
    ofs.write(reinterpret_cast<const char*>(&zeroCount), sizeof(uint32_t));
    ofs.write(reinterpret_cast<const char*>(&zeroCount), sizeof(uint32_t));
    ofs.write(reinterpret_cast<const char*>(&zeroCount), sizeof(uint32_t));

    ofs.close();
    std::cout << "生成完了: " << filename << "\n";
}

int main() {
    // 1. 真後ろに転がり飛ぶ（+Z方向）
    GenerateBenchRollingVmd("model000.vmd", 0.0f, 1.0f, 101);

    // 2. 真前に転がり飛ぶ（-Z方向）
    GenerateBenchRollingVmd("model001.vmd", 0.0f, -1.0f, 202);

    // 3. 左に転がり飛ぶ（-X方向）
    GenerateBenchRollingVmd("model002.vmd", -1.0f, 0.0f, 303);

    // 4. 右に転がり飛ぶ（+X方向）
    GenerateBenchRollingVmd("model003.vmd", 1.0f, 0.0f, 404);

    return 0;
}
