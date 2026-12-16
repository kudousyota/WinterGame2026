#include "RankUI.h"
#include "DxLib.h"
#include "../System/BattleRank.h"
#include "../Common/FontManager.h"
#include "../Color.h"
#include "../Game.h"
#include <iterator>
#include <algorithm>

namespace
{
	//基準点の画面上の座標//ランクの文字の中心をここに合わせる
	//ここを変えるとUI全体が動く
	constexpr int kBaseX = 1120;
	constexpr int kBaseY = 200;

	//ランクの文字の大きさ//FontManagerで使える一番大きいサイズ
	constexpr int kFontSize = 88;
	//ゲージの大きさと、文字の中心からどれだけ下に置くか
	constexpr int kGaugeWidth = 120;
	constexpr int kGaugeHeight = 8;
	constexpr int kGaugeOffsetY = 60;

	//文字を描く画像の大きさ//一番幅の広いSSが入るようにして全ランク同じにする
	constexpr int kTexW = 200;
	constexpr int kTexH = 100;

	//器の文字の色//暗い灰色
	constexpr unsigned int kBackColor = 0x303030;
	//中身の文字の色//D C B A S SSの順//上のランクほど派手にする
	constexpr unsigned int kFillColors[] = { Color::kLightGray, Color::kCyan, Color::kGreen, Color::kPurple, Color::kGold, Color::kRed };

	//攻撃を当てて点数が入ったら出す//出るときは素早く、消えるときはゆっくり
	constexpr float kFadeInFrame = 8.0f;
	constexpr float kFadeOutFrame = 30.0f;
}

//文字を描いた画像を作る//作った画像のハンドルを返す
int RankUI::CreateRankTex(const char* text, unsigned int color)
{
	//画面とは別の透明なキャンバスを作る
	const int handle = MakeScreen(kTexW, kTexH, true);
	//これから描くものは画面ではなくキャンバスに描く
	SetDrawScreen(handle);
	ClearDrawScreen();
	//キャンバスの真ん中に文字を描く
	FontManager::Instance().DrawCenteredText(kTexW / 2, kTexH / 2, text, color, kFontSize, Color::kBlack);
	//描画先を画面に戻す
	SetDrawScreen(DX_SCREEN_BACK);
	return handle;
}

RankUI::RankUI(const BattleRank& rank)
{
	m_pRank = &rank;
}

RankUI::~RankUI()
{
	//Initで作った画像はここで消す
	for (const int handle : m_backHandles)
	{
		DeleteGraph(handle);
	}
	for (const int handle : m_fillHandles)
	{
		DeleteGraph(handle);
	}
}

void RankUI::Init()
{
	m_x = kBaseX;
	m_y = kBaseY;
	m_isVisible = true;
	//最初は点数がないので出さない
	m_alpha = 0.0f;

	//ランクごとに同じ文字を色違いで2枚作る//画像の配列はランクと同じ順番に並んでいる
	for (int i = 0; i < static_cast<int>(m_fillHandles.size()); i++)
	{
		const char* text = BattleRank::ToText(static_cast<BattleRank::Rank>(i));
		//器//どのランクも同じ暗い色
		m_backHandles[i] = CreateRankTex(text, kBackColor);
		//中身//ランクごとの色
		m_fillHandles[i] = CreateRankTex(text, kFillColors[i]);
	}
}

void RankUI::Update(Input& input)
{
	//点数があるうちは出し、0まで減ったら消していく
	if (m_pRank->HasScore())
	{
		m_alpha = (std::min)(m_alpha + 1.0f / kFadeInFrame, 1.0f);
	}
	else
	{
		m_alpha = (std::max)(m_alpha - 1.0f / kFadeOutFrame, 0.0f);
	}
}

void RankUI::Draw()
{
	if (!m_isVisible) return;
	//消えきっている
	if (m_alpha <= 0.0f) return;

	//ここから下はすべて今の濃さで描く
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * m_alpha));

	//今のランクの番号//画像の配列の添字に使う
	const int rank = static_cast<int>( m_pRank->GetRank());
	//今のランクの中でどこまで溜まったか//0から1
	const float gaugeRate = m_pRank->GetGaugeRate();

	//器を描く//DrawRotaGraphは画像の真ん中を指定した座標に合わせる
	DrawRotaGraph(m_x, m_y, 1.0, 0.0, m_backHandles[rank], true);

	//中身を描いてよい範囲を決める//文字の下端から、割合の分だけ上まで
	//画面のYは下に行くほど大きいので、上端は下端から引いて求める
	const int texBottom = m_y + kTexH / 2;
	const int fillTop = texBottom - static_cast<int>(kTexH * gaugeRate);
	SetDrawArea(0, fillTop, Game::kScreenWidth, texBottom);
	//中身を器と同じ位置に重ねる//範囲の外は描かれないので、下から溜まって見える
	DrawRotaGraph(m_x, m_y, 1.0, 0.0, m_fillHandles[rank], true);
	//描いてよい範囲を画面全体に戻す//戻さないとこの後のUIまで切れる
	SetDrawArea(0, 0, Game::kScreenWidth, Game::kScreenHeight);

	//ゲージの進み具合を描画する//ランクの文字の下に横長のバーを描く
	//左端から割合の分だけ伸ばすので、0で空、1で満タンになる
	const int left = m_x - kGaugeWidth / 2;
	const int top = m_y + kGaugeOffsetY;
	const int right = left + kGaugeWidth;
	const int bottom = top + kGaugeHeight;
	const int fillRight = left + static_cast<int>(kGaugeWidth * gaugeRate);
	//枠//空のときもどこまで溜まれば満タンかわかるように先に描く
	DrawBox(left, top, right, bottom, Color::kGray, false);
	//中身
	DrawBox(left, top, fillRight, bottom, Color::kPurple, true);

	//濃さを戻す//戻さないとこの後のUIまで薄くなる
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
