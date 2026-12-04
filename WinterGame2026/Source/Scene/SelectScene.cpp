#include "SelectScene.h"
#include "DxLib.h"
#include <cmath>
#include "SceneController.h"
#include "TitleScene.h"
#include "GameScene.h"
#include "TutorialScene.h"
#include "../System/Input.h"
#include "../System/SoundManager.h"
#include "../Common/FontManager.h"
#include "../Game.h"
#include "PauseScene.h"
#include "../Color.h"

namespace
{
	//選べる項目はSelectScene.hに置いている
	using Item = SelectScene::Item;
	constexpr int kItemNum = static_cast<int>(Item::Num);

	//項目ごとの表示内容
	struct ItemInfo
	{
		//表示名
		const char* label;
		//選んでいるときに画面下に出す説明
		const char* description;
		//まだ選べないか
		bool isLocked;
		//選んでいるときに右に出す写真//なければ枠だけ出す
		const char* photoPath;
	};

	//Itemの順番どおりに並べる
	const ItemInfo kItems[kItemNum] =
	{
		{ "チュートリアル", "操作と戦い方を覚えよう", false, "Data/Image/Select/Tutorial.png" },
		{ "ステージ1", "神殿の敵を全滅させよう", false, "Data/Image/Select/Stage1.png" },
		{ "ステージ2", "Coming Soon", true, "Data/Image/Select/Stage2.png" },
	};

	//見出しと項目は左の列に並べて、右に写真を出す
	constexpr int kMenuPosX = 300;
	//見出し
	constexpr int kHeaderFontSize = 56;
	constexpr int kHeaderPosY = 150;
	//項目
	constexpr int kItemFontSize = 40;
	constexpr int kItemStartY = 300;
	constexpr int kItemSpacing = 80;
	//選んでいる項目の拡大率
	constexpr float kSelectedScale = 1.2f;

	//写真//画面と同じ16:9で半分の大きさ
	constexpr int kPhotoWidth = 640;
	constexpr int kPhotoHeight = 360;
	constexpr int kPhotoCenterX = 860;
	constexpr int kPhotoCenterY = 330;
	constexpr int kPhotoLeft = kPhotoCenterX - kPhotoWidth / 2;
	constexpr int kPhotoTop = kPhotoCenterY - kPhotoHeight / 2;
	constexpr int kPhotoRight = kPhotoLeft + kPhotoWidth;
	constexpr int kPhotoBottom = kPhotoTop + kPhotoHeight;
	//写真の枠の太さ
	constexpr int kFrameThickness = 4;
	//写真の切り替えにかけるフレーム数
	constexpr int kFadeFrame = 12;
	//背景いっぱいに出す写真の上に重ねる黒の濃さ//文字と右の写真が目立つように暗くする
	//ぼかして形がわからなくなる分、色が見えるように少し薄めにする
	constexpr int kBackDarkAlpha = 150;
	//背景の写真のぼかし//DxLibのガウスフィルタに渡す値
	//使うピクセル幅は8,16,32のどれか//強さは100で約1ピクセル分ぼける
	constexpr int kBackBlurPixelWidth = 32;
	constexpr int kBackBlurParam = 2000;
	//ロック中の項目の写真の上に重ねる黒の濃さ
	constexpr int kLockedDarkAlpha = 150;

	//説明文//写真の下に出す
	constexpr int kDescFontSize = 24;
	constexpr int kDescPosY = kPhotoBottom + 50;

	//ロック中を決定したときの揺れ
	constexpr int kShakeFrame = 20;
	constexpr float kShakeAmplitude = 8.0f;
	constexpr float kShakeSpeed = 1.5f;
}

SelectScene::SelectScene(SceneController& controller) :
	Scene(controller)
{
	for (int& handle : m_photoHandles) handle = -1;
	for (int& handle : m_backHandles) handle = -1;
}

SelectScene::~SelectScene()
{
	for (int handle : m_photoHandles)
	{
		if (handle != -1) DeleteGraph(handle);
	}
	for (int handle : m_backHandles)
	{
		if (handle != -1) DeleteGraph(handle);
	}
}

void SelectScene::Init()
{
	//ステージ1から始める
	m_cursor = static_cast<int>(Item::Stage1);
	m_prevCursor = m_cursor;
	m_fadeFrame = 0;
	m_shakeFrame = 0;
	m_cursorUI.Init();

	//まだ写真がない項目もあるので、読めなくても止めない//読めなかった項目は枠だけ出す
	for (int i = 0; i < kItemNum; i++)
	{
		m_photoHandles[i] = LoadGraph(kItems[i].photoPath);
		if (m_photoHandles[i] == -1) continue;

		//背景用はもう1枚読んでぼかす//フィルタは画像そのものを書き換えるので右の写真とは別にする
		m_backHandles[i] = LoadGraph(kItems[i].photoPath);
		GraphFilter(m_backHandles[i], DX_GRAPH_FILTER_GAUSS, kBackBlurPixelWidth, kBackBlurParam);
	}

	SoundManager::Instance().PlayBGM(SoundType::BgmSelect);
}

void SelectScene::Update()
{
	if (m_shakeFrame > 0) m_shakeFrame--;
	if (m_fadeFrame > 0) m_fadeFrame--;

	auto& input = Input::Instance();
	m_cursorUI.Update(input);

	//決定を先に見る//画面で見ていた項目が選ばれるようにする
	if (input.IsTriggered("ok"))
	{
		Decide();
		return;
	}
	if (input.IsTriggered("cancel"))
	{
		m_controller.ChangeScene(std::make_shared<TitleScene>(m_controller));
		return;
	}

	MoveCursor(GetMoveDir());
}



int SelectScene::GetMoveDir()const
{
	auto& input = Input::Instance();
	//上下を同時に押したら打ち消しあって動かない
	int dir = 0;
	if (input.IsTriggered("down")) dir++;
	if (input.IsTriggered("up")) dir--;
	return dir;
}

void SelectScene::MoveCursor(int dir)
{
	if (dir == 0) return;
	//別の項目に移ったら揺れは止める
	m_shakeFrame = 0;
	//写真は前の項目から重ねて切り替える
	m_prevCursor = m_cursor;
	m_fadeFrame = kFadeFrame;
	//-1%3が-1の項目の数を足してからあまりを取る
	m_cursor = (m_cursor + dir + kItemNum) % kItemNum;
	SoundManager::Instance().PlaySE(SoundType::Cursor);
}

void SelectScene::Decide()
{
	const ItemInfo& info = kItems[m_cursor];
	//選べないことを揺れで伝える
	if (info.isLocked)
	{
		m_shakeFrame = kShakeFrame;
		return;
	}
	SoundManager::Instance().PlaySE(SoundType::Ok);

	switch (static_cast<Item>(m_cursor))
	{
	case Item::Tutorial:
		m_controller.ChangeScene(std::make_shared<TutorialScene>(m_controller));
		break;
	case Item::Stage1:
		m_controller.ChangeScene(std::make_shared<GameScene>(m_controller));
		break;
	case Item::Stage2:
		break;
	default:
		break;
	}
}

void SelectScene::DrawPhoto(const int* handles, int index, int alpha, int x1, int y1, int x2, int y2) const
{
	const int handle = handles[index];
	if (handle == -1 || alpha <= 0) return;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawExtendGraph(x1, y1, x2, y2, handle, false);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void SelectScene::DrawPhotoFade(const int* handles, int x1, int y1, int x2, int y2) const
{
	//縮めて描くので、ガタガタにならないようになめらかに描く
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	//前の写真をそのまま描いて、その上に今の写真をだんだん濃く重ねる
	if (m_fadeFrame > 0) DrawPhoto(handles, m_prevCursor, 255, x1, y1, x2, y2);
	const int alpha = 255 * (kFadeFrame - m_fadeFrame) / kFadeFrame;
	DrawPhoto(handles, m_cursor, alpha, x1, y1, x2, y2);
	SetDrawMode(DX_DRAWMODE_NEAREST);
}

void SelectScene::Draw()
{
	auto& font = FontManager::Instance();
	const ItemInfo& selected = kItems[m_cursor];

	//背景//選んでいる項目のぼかした写真を画面いっぱいに出して暗くする
	DrawPhotoFade(m_backHandles, 0, 0, Game::kScreenWidth, Game::kScreenHeight);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kBackDarkAlpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, Color::kBlack, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//右の写真//写真がない項目は黒い枠だけになる
	DrawBox(kPhotoLeft, kPhotoTop, kPhotoRight, kPhotoBottom, Color::kBlack, true);
	DrawPhotoFade(m_photoHandles, kPhotoLeft, kPhotoTop, kPhotoRight, kPhotoBottom);
	//ロック中は暗くして選べないことを伝える
	if (selected.isLocked)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, kLockedDarkAlpha);
		DrawBox(kPhotoLeft, kPhotoTop, kPhotoRight, kPhotoBottom, Color::kBlack, true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
	//枠//項目の文字と同じ色にする
	const unsigned int frameColor = selected.isLocked ? Color::kDarkGray : Color::kPurple;
	for (int i = 1; i <= kFrameThickness; i++)
	{
		DrawBox(kPhotoLeft - i, kPhotoTop - i, kPhotoRight + i, kPhotoBottom + i, frameColor, false);
	}

	//見出し
	font.DrawCenteredText(kMenuPosX, kHeaderPosY, "SELECT", Color::kPurple, kHeaderFontSize, Color::kBlack);

	//項目
	for (int i = 0; i < kItemNum; i++)
	{
		const ItemInfo& info = kItems[i];
		const bool isSelected = (i == m_cursor);
		const int y = kItemStartY + i * kItemSpacing;

		//ロック中は選んでいても灰色のままにして、選べる項目と見分けられるようにする
		unsigned int color = Color::kWhite;
		if (info.isLocked) color = Color::kDarkGray;
		else if (isSelected) color = Color::kPurple;

		if (!isSelected)
		{
			font.DrawCenteredText(kMenuPosX, y, info.label, color, kItemFontSize, Color::kBlack);
			continue;
		}

		//ロック中を決定したら少しのあいだ横に揺らす
		int x = kMenuPosX;
		if (m_shakeFrame > 0)
		{
			//残りが減るほど揺れを小さくする
			const float rate = static_cast<float>(m_shakeFrame) / kShakeFrame;
			x += static_cast<int>(std::sin(m_shakeFrame * kShakeSpeed) * kShakeAmplitude * rate);
		}

		//選んでいる項目は大きくして左に矢印を付ける//矢印も一緒に揺らす
		font.DrawCenteredExtendText(x, y, info.label, color, kItemFontSize, Color::kBlack, kSelectedScale);
		m_cursorUI.SetItemPos(x, y);
		m_cursorUI.Draw();
	}

	//選んでいる項目の説明//写真の下に出す
	font.DrawCenteredText(kPhotoCenterX, kDescPosY, selected.description, Color::kWhite, kDescFontSize, Color::kBlack);
}
