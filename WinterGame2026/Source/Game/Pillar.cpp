#include "Pillar.h"
#include "DxLib.h"
#include <cmath>
#include "../Common/Model.h"
#include "../Math/Vector3.h"
#include "../System/StageCollision.h"

namespace
{
	//ボスの広場の中心
	const Vector3 kCenter = Vector3(0.0f, 0.0f, 15600.0f);
	//中心から柱までの距離//壁までは約2470//柱と壁の間にボスが挟まらない距離にする
	constexpr float kRingRadius = 1700.0f;
	//柱の本数
	constexpr int kPillarNum = 8;
	//柱と柱の間の角度
	constexpr float kStepAngle = DX_TWO_PI_F / kPillarNum;
	//半分ずらして、入口の正面に柱が立たないようにする
	constexpr float kStartAngle = kStepAngle * 0.5f;
}

Pillar::~Pillar()
{
	for (int handle : m_modelHandles)
	{
		MV1DeleteModel(handle);
	}
	for (int handle : m_collHandles)
	{
		MV1DeleteModel(handle);
	}
}

void Pillar::Init()
{
	for (int i = 0; i < kPillarNum; i++)
	{
		const float angle = kStartAngle + kStepAngle * i;
		const Vector3 pos = kCenter + Vector3(sinf(angle), 0.0f, cosf(angle)) * kRingRadius;

		const int modelHandle = Model::Instance().CreatePillarModel();
		MV1SetPosition(modelHandle, pos);
		m_modelHandles.push_back(modelHandle);

		//当たり判定の情報は今の位置で作られるので、先に位置を決める
		const int collHandle = Model::Instance().CreatePillarCollModel();
		MV1SetPosition(collHandle, pos);
		MV1SetupCollInfo(collHandle, -1, 1, 1, 1);
		m_collHandles.push_back(collHandle);
	}
}

void Pillar::Draw() const
{
	for (int handle : m_modelHandles)
	{
		MV1DrawModel(handle);
	}
}

bool Pillar::ResolveWall(Character& character)
{
	bool isHit = false;
	//途中で返すと残りの柱から押し出されないので、全部調べてから返す
	for (int handle : m_collHandles)
	{
		if (StageCollision::CheckWall(character, handle))
		{
			isHit = true;
		}
	}
	return isHit;
}
