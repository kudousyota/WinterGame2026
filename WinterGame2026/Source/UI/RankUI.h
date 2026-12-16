#pragma once
#include "UIBase.h"
#include <array>
#include "../System/BattleRank.h"

class RankUI : public UIBase
{
public:
	//rank:表示するランク//GameManagerが持っていてUIより長く残るので借りるだけにする
	explicit RankUI(const BattleRank& rank);
	~RankUI();
	void Init()override;
	void Update(Input& input)override;
	void Draw()override;

private:
	//文字を描いた画像を作る//作った画像のハンドルを返す
	//メンバ変数を触らないのでstatic
	static int CreateRankTex(const char* text, unsigned int color);

	//表示するランク//所有しない//読むだけなのでconst
	const BattleRank* m_pRank = nullptr;
	//ランクごとの器の画像//暗い文字//まだ溜まっていない部分を見せる
	std::array<int, static_cast<int>(BattleRank::Rank::Max)> m_backHandles = {};
	//ランクごとの中身の画像//明るい文字//溜まった部分を見せる
	std::array<int, static_cast<int>(BattleRank::Rank::Max)> m_fillHandles = {};
	//表示の濃さ//0で見えない、1で普通
	//点数が入ったら濃くし、0まで減ったら薄くして消す
	float m_alpha = 0.0f;
};
