#include "GameOverScene.h"
#include "DxLib.h"
#include "SceneController.h"
#include "TitleScene.h"
#include "../System/Input.h"
#include "../System/SoundManager.h"
#include "../Common/FontManager.h"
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
}

GameOverScene::GameOverScene(SceneController& controller) :
	Scene(controller)
{
}

void GameOverScene::Init()
{
	m_guide.Setup(kCenterX, kGuidePosY, "PRESS ENTER TO TITLE", Color::kWhite, kGuideFontSize);
	m_guide.Init();
	SoundManager::Instance().PlayBGM(SoundType::BgmGameOver);
}

void GameOverScene::Update()
{
	auto& input = Input::Instance();
	m_guide.Update(input);

	if (input.IsTriggered("ok"))
	{
		SoundManager::Instance().PlaySE(SoundType::Ok);
		m_controller.ChangeScene(std::make_shared<TitleScene>(m_controller));
	}
}

void GameOverScene::Draw()
{
	//見出し
	FontManager::Instance().DrawCenteredText(kCenterX, kTitlePosY, "GAME OVER", Color::kRed, kTitleFontSize, Color::kBlack);

	//案内文
	m_guide.Draw();
}
