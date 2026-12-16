#pragma once

//ゲームオーバーへつなぐ花びら//GameSceneで画面を埋め、GameOverSceneで続きを流して散らす
//2つのシーンで同じ値を使うのでここにまとめる
namespace PetalSetting
{
	//花びらが画面を埋めるまでのフレーム数//Effekseerで作ったときの見た目に合わせる
	constexpr int kCoverFrame = 65;
	//花びらをカメラから離して置く距離
	constexpr float kDistance = 300.0f;
	//花びらの拡大率//Effekseerの1単位を20cmにする
	constexpr float kScale = 20.0f;
}
