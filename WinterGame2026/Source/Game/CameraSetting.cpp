#include "CameraSetting.h"
#include "DxLib.h"

namespace
{
	//視野角
	constexpr float kFov = DX_PI_F / 3.0f;
	//映る一番近い距離と遠い距離//ステージの端から端まで映るようにする
	constexpr float kNear = 20.0f;
	constexpr float kFar = 20000.0f;
}

void CameraSetting::SetupProjection()
{
	SetupCamera_Perspective(kFov);
	SetCameraNearFar(kNear, kFar);
}

void CameraSetting::ApplyPose(const CameraPose& pose)
{
	SetCameraPositionAndTarget_UpVecY(pose.pos.ToDxLibVector(), pose.target.ToDxLibVector());
}

void CameraSetting::SetLightFromPose(const CameraPose& pose)
{
	SetLightDirection((pose.target - pose.pos).Normalize().ToDxLibVector());
}
