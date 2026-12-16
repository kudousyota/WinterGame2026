#pragma once
#include "Scene.h"
#include "../UI/BlinkTextUI.h"
#include "../UI/ContinueLogoUI.h"

class GameOverScene : public Scene
{
public:
	//ゲームオーバーへつなぐ花びら//GameSceneで画面を埋め、このシーンで続きを流して散らす
	//花びらが画面を埋めるまでのフレーム数//Effekseerで作ったときの見た目に合わせる
	static constexpr int kPetalCoverFrame = 65;
	//花びらをカメラから離して置く距離
	static constexpr float kPetalDistance = 300.0f;
	//花びらの拡大率//Effekseerの1単位を20cmにする
	static constexpr float kPetalScale = 20.0f;

	GameOverScene(SceneController& controller);
	~GameOverScene();

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//脈を打つ見出しのロゴ
	ContinueLogoUI m_logo;
	//点滅する案内文
	BlinkTextUI m_guide;

	//深海の背景//文字より奥に描く
	int m_abyssHandle = -1;
	//前のシーンから続く花びら//文字より手前に描く
	int m_petalHandle = -1;
};
