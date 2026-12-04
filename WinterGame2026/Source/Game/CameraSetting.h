#pragma once
#include "CameraPose.h"

//本編のCameraと、タイトルやクリア画面のカメラで共通の設定
//画角や映る距離をシーンごとに書くと、片方だけ変えて見え方がずれるのでここにまとめる
namespace CameraSetting
{
	//画角と映る距離をDxLibに設定する//シーンの始めに1回呼ぶ
	void SetupProjection();
	//カメラの位置と見る点をDxLibに反映する
	void ApplyPose(const CameraPose& pose);
	//ライトをポーズの向きから当てる//向きはカメラから見る点への方向
	void SetLightFromPose(const CameraPose& pose);
}
