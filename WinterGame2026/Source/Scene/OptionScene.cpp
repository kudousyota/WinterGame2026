#include "OptionScene.h"
#include "DxLib.h"
#include <iterator>
#include <string>
#include "SceneController.h"
#include "../System/Input.h"
#include "../System/SoundManager.h"
#include "../System/OptionData.h"
#include "../Common/FontManager.h"
#include "../Game.h"
#include "../Color.h"

namespace
{
	//後ろの画面を暗くする濃さ//ポーズの上にも重なるのでポーズより濃くする
	constexpr int kBackAlpha = 230;

	//見出し
	constexpr int kTitleFontSize = 56;
	constexpr int kTitlePosY = 200;

	//項目
	constexpr int kItemFontSize = 40;
	constexpr int kItemStartY = 310;
	constexpr int kItemSpacing = 70;
	//項目名の左端
	constexpr int kLabelLeft = 250;
	//一番長い項目名の幅//矢印の位置を決めるのに使う
	constexpr int kLabelWidth = 200;
	//選んでいる項目の拡大率
	constexpr float kSelectedScale = 1.2f;

	//段階の目盛り
	constexpr int kBarLeft = 490;
	constexpr int kBarCellWidth = 36;
	constexpr int kBarCellHeight = 28;
	constexpr int kBarCellSpace = 8;
	//文字は中心より少し下に見えるので、目盛りも下げて高さをそろえる
	constexpr int kBarOffsetY = 5;
	//目盛りの右に段階の数字を出す
	constexpr int kBarValueSpace = 40;

	//項目の表示名//Itemと同じ並びにする
	const char* const kItemNames[] =
	{
		"BGM",
		"SE",
		"カメラ感度",
		"画面モード",
		"戻る",
	};
	constexpr int kItemNum = static_cast<int>(std::size(kItemNames));
}

OptionScene::OptionScene(SceneController& controller) :
	Scene(controller)
{
}

void OptionScene::Init()
{
	static_assert(kItemNum == static_cast<int>(Item::Num), "Itemと表示名の数が合っていない");

	//開くたびに一番上から選ぶ
	m_cursor = 0;
	m_cursorUI.Init();
}

void OptionScene::Update()
{
	auto& input = Input::Instance();
	m_cursorUI.Update(input);

	//戻るボタンとポーズボタンはどの項目からでも閉じる
	if (input.IsTriggered("cancel") || input.IsTriggered("pause"))
	{
		Close();
		return;
	}
	//決定は戻るのときだけ閉じる//ほかの項目は左右で変える
	if (input.IsTriggered("ok") && static_cast<Item>(m_cursor) == Item::Back)
	{
		SoundManager::Instance().PlaySE(SoundType::Ok);
		Close();
		return;
	}

	MoveCursor(GetMoveDir());
	ChangeValue(GetChangeDir());
}

int OptionScene::GetMoveDir() const
{
	auto& input = Input::Instance();
	//上下を同時に押したら打ち消しあって動かない
	int dir = 0;
	if (input.IsTriggered("down")) dir++;
	if (input.IsTriggered("up")) dir--;
	return dir;
}

int OptionScene::GetChangeDir() const
{
	auto& input = Input::Instance();
	int dir = 0;
	if (input.IsTriggered("right")) dir++;
	if (input.IsTriggered("left")) dir--;
	return dir;
}

void OptionScene::MoveCursor(int dir)
{
	if (dir == 0) return;
	//-1のあまりが-1になるので、項目の数を足してからあまりを取る
	m_cursor = (m_cursor + dir + kItemNum) % kItemNum;
	SoundManager::Instance().PlaySE(SoundType::Cursor);
}

void OptionScene::ChangeValue(int dir)
{
	if (dir == 0) return;
	auto& sound = SoundManager::Instance();
	auto& option = OptionData::Instance();

	switch (static_cast<Item>(m_cursor))
	{
	case Item::Bgm:
		//BGMは流れている曲の大きさがそのまま変わるので聞いて確かめられる
		sound.SetBgmVolume(sound.GetBgmVolume() + dir);
		break;
	case Item::Se:
		sound.SetSeVolume(sound.GetSeVolume() + dir);
		break;
	case Item::Camera:
		option.SetCameraLevel(option.GetCameraLevel() + dir);
		break;
	case Item::Screen:
		//2つしかないので左右どちらでも切り替える
		option.SetFullScreen(!option.IsFullScreen());
		break;
	default:
		//戻るは左右で何もしない
		return;
	}
	//変えたあとの音量で鳴らす//SEの大きさを耳で確かめられる
	sound.PlaySE(SoundType::Cursor);
}

void OptionScene::Close()
{
	OptionData::Instance().Save();
	m_controller.PopScene();
}

void OptionScene::Draw()
{
	auto& font = FontManager::Instance();
	const int centerX = Game::kScreenWidth / 2;

	//後ろの画面を暗くして文字を読みやすくする
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kBackAlpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Color::kBlack, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//見出し
	font.DrawCenteredText(centerX, kTitlePosY, "OPTION", Color::kPurple, kTitleFontSize, Color::kBlack);

	for (int i = 0; i < kItemNum; i++)
	{
		const int y = kItemStartY + i * kItemSpacing;
		const bool isSelected = (i == m_cursor);
		const unsigned int color = isSelected ? Color::kPurple : Color::kWhite;
		const Item item = static_cast<Item>(i);

		//戻るは真ん中に出す//ほかの項目は左に名前を出して右に値を出す
		int textCenterX = centerX;
		if (item == Item::Back)
		{
			if (isSelected)
			{
				font.DrawCenteredExtendText(centerX, y, kItemNames[i], color, kItemFontSize, Color::kBlack, kSelectedScale);
			}
			else
			{
				font.DrawCenteredText(centerX, y, kItemNames[i], color, kItemFontSize, Color::kBlack);
			}
		}
		else
		{
			font.DrawLeftText(kLabelLeft, y, kItemNames[i], color, kItemFontSize, Color::kBlack);
			DrawValue(item, y, isSelected);
			//名前の長さが違っても矢印の位置をそろえる
			textCenterX = kLabelLeft + kLabelWidth / 2;
		}

		//選んでいる項目は左に矢印を付ける//色だけに頼らない
		if (isSelected)
		{
			m_cursorUI.SetItemPos(textCenterX, y);
			m_cursorUI.Draw();
		}
	}
}

void OptionScene::DrawValue(Item item, int y, bool isSelected) const
{
	const auto& sound = SoundManager::Instance();
	const auto& option = OptionData::Instance();

	switch (item)
	{
	case Item::Bgm:
		DrawLevelBar(kBarLeft, y, sound.GetBgmVolume(), sound.GetMaxVolume(), isSelected);
		break;
	case Item::Se:
		DrawLevelBar(kBarLeft, y, sound.GetSeVolume(), sound.GetMaxVolume(), isSelected);
		break;
	case Item::Camera:
		DrawLevelBar(kBarLeft, y, option.GetCameraLevel(), option.GetMaxCameraLevel(), isSelected);
		break;
	case Item::Screen:
	{
		const char* const text = option.IsFullScreen() ? "フルスクリーン" : "ウィンドウ";
		const unsigned int color = isSelected ? Color::kPurple : Color::kWhite;
		FontManager::Instance().DrawLeftText(kBarLeft, y, text, color, kItemFontSize, Color::kBlack);
		break;
	}
	default:
		break;
	}
}

void OptionScene::DrawLevelBar(int left, int centerY, int level, int maxLevel, bool isSelected) const
{
	const int top = centerY - kBarCellHeight / 2 + kBarOffsetY;
	const int bottom = top + kBarCellHeight;
	//選んでいる項目は目盛りも同じ色にしてどれを変えているか分かるようにする
	const unsigned int onColor = isSelected ? Color::kPurple : Color::kWhite;

	for (int i = 0; i < maxLevel; i++)
	{
		const int x = left + i * (kBarCellWidth + kBarCellSpace);
		if (i < level)
		{
			DrawBox(x, top, x + kBarCellWidth, bottom, onColor, true);
		}
		else
		{
			//空の目盛りは枠だけにする
			DrawBox(x, top, x + kBarCellWidth, bottom, Color::kDarkGray, false);
		}
	}

	//目盛りの右に段階を数字で出す//0のときに消えて見えないので数字でも分かるようにする
	const int barRight = left + maxLevel * (kBarCellWidth + kBarCellSpace) - kBarCellSpace;
	FontManager::Instance().DrawLeftText(barRight + kBarValueSpace, centerY, std::to_string(level), onColor, kItemFontSize, Color::kBlack);
}
