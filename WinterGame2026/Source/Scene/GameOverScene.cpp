#include "GameOverScene.h"
#include "DxLib.h"
#include "PetalSetting.h"
#include "SceneController.h"
#include "TitleScene.h"
#include "GameScene.h"
#include "../System/Input.h"
#include "../System/SoundManager.h"
#include "../Common/FontManager.h"
#include "../Game/CameraSetting.h"
#include "../Effect/EffectManager.h"
#include "../Game.h"
#include "../Color.h"

namespace
{
	//見出しも項目も画面の横の真ん中に置く
	constexpr int kCenterX = Game::kScreenWidth / 2;
	//見出しの中心の高さ
	constexpr int kTitlePosY = 280;

	//項目の文字の大きさ
	constexpr int kItemFontSize = 40;
	//一番上の項目の中心の高さ
	constexpr int kItemStartY = 460;
	//項目どうしの間隔
	constexpr int kItemSpacing = 70;
	//選んでいる項目の拡大率
	constexpr float kSelectedScale = 1.2f;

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

GameOverScene::GameOverScene(SceneController& controller, bool canContinue) :
	Scene(controller)
{
	//ボス戦で負けたときだけボスの前から始められる//一番上に置いてすぐ選べるようにする
	if (canContinue)
	{
		m_items.push_back({ "ボスから再開", Action::Continue });
	}
	m_items.push_back({ "最初から", Action::Retry });
	m_items.push_back({ "タイトルへ", Action::Title });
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
		PetalSetting::kDistance * kPetalNearRate, PetalSetting::kScale * kPetalNearRate, PetalSetting::kCoverFrame);
	//フェードインの間はUpdateが呼ばれないので、ここで1回更新してカメラをEffekseerに伝えておく
	EffectManager::Instns().Update();

	m_logo.Setup(kCenterX, kTitlePosY);
	m_logo.Init();
	m_cursorUI.Init();
	SoundManager::Instance().PlayBGM(SoundType::BgmGameOver);
}

void GameOverScene::Update()
{
	auto& input = Input::Instance();
	m_logo.Update(input);
	m_cursorUI.Update(input);

	//光の筋と泡を動かす
	EffectManager::Instns().Update();

	//決定を先に見る//画面で見ていた項目が選ばれるようにする
	if (input.IsTriggered("ok"))
	{
		Decide();
		return;
	}

	MoveCursor(GetMoveDir());
}

int GameOverScene::GetMoveDir()const
{
	auto& input = Input::Instance();
	//上下を同時に押したら打ち消しあって動かない
	int dir = 0;
	if (input.IsTriggered("down")) dir++;
	if (input.IsTriggered("up")) dir--;
	return dir;
}

void GameOverScene::MoveCursor(int dir)
{
	if (dir == 0) return;
	const int itemNum = static_cast<int>(m_items.size());
	//-1のあまりが-1になるので、項目の数を足してからあまりを取る
	m_cursor = (m_cursor + dir + itemNum) % itemNum;
	SoundManager::Instance().PlaySE(SoundType::Cursor);
}

void GameOverScene::Decide()
{
	SoundManager::Instance().PlaySE(SoundType::Ok);
	switch (m_items[m_cursor].action)
	{
	case Action::Continue:
		m_controller.ChangeScene(std::make_shared<GameScene>(m_controller, true));
		break;
	case Action::Retry:
		m_controller.ChangeScene(std::make_shared<GameScene>(m_controller));
		break;
	case Action::Title:
		m_controller.ChangeScene(std::make_shared<TitleScene>(m_controller));
		break;
	default:
		break;
	}
}

void GameOverScene::Draw()
{
	auto& effect = EffectManager::Instns();
	//深海の背景は一番奥なので最初に描く
	effect.DrawEffect(m_abyssHandle);

	//見出しのロゴ
	m_logo.Draw();

	//項目
	auto& font = FontManager::Instance();
	for (int i = 0; i < static_cast<int>(m_items.size()); i++)
	{
		const int y = kItemStartY + i * kItemSpacing;

		if (i != m_cursor)
		{
			font.DrawCenteredText(kCenterX, y, m_items[i].name, Color::kWhite, kItemFontSize, Color::kBlack);
			continue;
		}

		//選んでいる項目は大きくして左に矢印を付ける
		font.DrawCenteredExtendText(kCenterX, y, m_items[i].name, Color::kPurple, kItemFontSize, Color::kBlack, kSelectedScale);
		m_cursorUI.SetItemPos(kCenterX, y);
		m_cursorUI.Draw();
	}

	//花びらは文字も覆うので最後に描く
	effect.DrawEffect(m_petalHandle);
}
