#include "GameOverScene.h"
#include "DxLib.h"
#include "SceneController.h"
#include "TitleScene.h"
#include "../System/Input.h"
#include "../System/SoundManager.h"
#include "../Common/FontManager.h"
#include "../Game/CameraSetting.h"
#include "../Effect/EffectManager.h"
#include "../Game.h"
#include "../Color.h"

namespace
{
	//見出しの文字の大きさ
	constexpr int kTitleFontSize = 80;
	//案内文の文字の大きさ
	constexpr int kGuideFontSize = 32;
	//見出しも案内文も画面の横の真ん中に置く
	constexpr int kCenterX = Game::kScreenWidth / 2;
	//見出しの中心の高さ
	constexpr int kTitlePosY = 280;
	//案内文の中心の高さ
	constexpr int kGuidePosY = 500;

	//深海の背景を見るカメラ//ステージは描かないので、どこを向いていてもよい
	const CameraPose kCameraPose = { Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 100.0f) };
	//背景をカメラから離して置く距離
	constexpr float kAbyssDistance = 300.0f;
	//背景の拡大率//Effekseerの1単位を20cmにする
	constexpr float kAbyssScale = 20.0f;
}

GameOverScene::GameOverScene(SceneController& controller) :
	Scene(controller)
{
}

GameOverScene::~GameOverScene()
{
	//深海の背景は止めるまで出続けるので、次のシーンに持ち越さないようにここで止める
	EffectManager::Instns().StopAll();
}

void GameOverScene::Init()
{
	//エフェクトの奥と手前を正しく描くためにZバッファを使う
	SetUseZBuffer3D(true);
	SetWriteZBuffer3D(true);

	//画角と映る距離は本編と同じ設定を使う
	CameraSetting::SetupProjection();
	CameraSetting::ApplyPose(kCameraPose);

	EffectManager::Instns().PlayEffectInFrontOfCamera(EffectType::GameOverAbyss, kCameraPose.pos, kCameraPose.target, kAbyssDistance, kAbyssScale);
	//フェードインの間はUpdateが呼ばれないので、ここで1回更新してカメラをEffekseerに伝えておく
	EffectManager::Instns().Update();

	m_guide.Setup(kCenterX, kGuidePosY, "PRESS ENTER TO TITLE", Color::kWhite, kGuideFontSize);
	m_guide.Init();
	SoundManager::Instance().PlayBGM(SoundType::BgmGameOver);
}

void GameOverScene::Update()
{
	auto& input = Input::Instance();
	m_guide.Update(input);

	//光の筋と泡を動かす
	EffectManager::Instns().Update();

	if (input.IsTriggered("ok"))
	{
		SoundManager::Instance().PlaySE(SoundType::Ok);
		m_controller.ChangeScene(std::make_shared<TitleScene>(m_controller));
	}
}

void GameOverScene::Draw()
{
	//深海の背景は一番奥なので最初に描く
	EffectManager::Instns().Draw();

	//見出し
	FontManager::Instance().DrawCenteredText(kCenterX, kTitlePosY, "GAME OVER", Color::kRed, kTitleFontSize, Color::kBlack);

	//案内文
	m_guide.Draw();
}
