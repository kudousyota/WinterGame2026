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

	//花びらは背景より手前に置く
	//距離と拡大率を同じ割合で縮めると、画面での見え方は前のシーンと変わらない
	constexpr float kPetalNearRate = 0.5f;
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

	auto& effect = EffectManager::Instns();
	m_abyssHandle = effect.PlayEffectInFrontOfCamera(EffectType::GameOverAbyss, kCameraPose.pos, kCameraPose.target, kAbyssDistance, kAbyssScale);
	//前のシーンで画面を埋めた花びらの続きを流す//散っていくと深海の背景が見えてくる
	//黒のフェードはしないので、切り替わった瞬間も花びらで埋まったままに見える
	m_petalHandle = effect.PlayEffectInFrontOfCamera(EffectType::GameOverPetals, kCameraPose.pos, kCameraPose.target,
		kPetalDistance * kPetalNearRate, kPetalScale * kPetalNearRate, kPetalCoverFrame);
	//フェードインの間はUpdateが呼ばれないので、ここで1回更新してカメラをEffekseerに伝えておく
	EffectManager::Instns().Update();

	m_logo.Setup(kCenterX, kTitlePosY);
	m_logo.Init();
	m_guide.Setup(kCenterX, kGuidePosY, "PRESS ENTER TO TITLE", Color::kWhite, kGuideFontSize);
	m_guide.Init();
	SoundManager::Instance().PlayBGM(SoundType::BgmGameOver);
}

void GameOverScene::Update()
{
	auto& input = Input::Instance();
	m_logo.Update(input);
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
	auto& effect = EffectManager::Instns();
	//深海の背景は一番奥なので最初に描く
	effect.DrawEffect(m_abyssHandle);

	//見出しのロゴ
	m_logo.Draw();

	//案内文
	m_guide.Draw();

	//花びらは文字も覆うので最後に描く
	effect.DrawEffect(m_petalHandle);
}
