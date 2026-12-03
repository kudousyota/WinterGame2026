#pragma once
#include <vector>
#include "BattleSystem.h"
#include "BattleRank.h"
#include "ClearResult.h"

//1回のプレイの記録を数える//クリア画面に出す数字をここで集める
//GameManagerが持つので、やり直すとGameManagerと一緒に作り直されて0から数え直す
class Score
{
public:
	Score() = default;

	//コピー禁止
	Score(const Score&) = delete;
	Score& operator=(const Score&) = delete;

	//このフレームの戦闘イベントから被弾とジャスト回避を数える
	//同じイベントを2回渡さないように、TakeEventsで受け取ったばかりの分だけ渡す
	void Consume(const std::vector<BattleEvent>& events);
	//毎フレーム//クリアタイムを進めて、今までで一番高いランクを覚えておく
	void Update(BattleRank::Rank currentRank);

	//今までの記録をクリア画面に渡す形にまとめる
	ClearResult MakeResult()const;

private:
	//ゲームが進んだフレーム数//ヒットストップで止まっている間は数えない
	int m_frame = 0;
	//今までで一番高かったランク
	BattleRank::Rank m_maxRank = BattleRank::Rank::D;
	//被弾した回数//多段攻撃は当たった段の数だけ数える
	int m_damageCount = 0;
	//ジャスト回避した回数
	int m_justDodgeCount = 0;
};
