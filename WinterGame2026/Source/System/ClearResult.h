#pragma once
#include "BattleRank.h"

//クリアしたときのスコア
struct ClearResult
{
	//ゲームクリアするまでにかかった時間
	int time;
	//クリアするまでに一番高かったコンボランク
	BattleRank::Rank maxComboRank = BattleRank::Rank::D;
	//被弾した回数
	int damageCount;
	//ジャスト回避した回数
	int justDodgeCount;

};
