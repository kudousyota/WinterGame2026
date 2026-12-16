#pragma once
#include <vector>
#include "BattleSystem.h"

class BattleRank
{
public:
	enum class Rank
	{
		D,
		C,
		B,
		A,
		S,
		SS,
		Max
	};

	//ランクを画面に出す文字にする//例 Rank::SSなら"SS"
	static const char* ToText(Rank rank);

	//このフレームの戦闘イベントから点数を足したり減らしたりする
	//同じイベントを2回渡さないように、TakeEventsで受け取ったばかりの分だけ渡す
	void Consume(const std::vector<BattleEvent>& events);
	//毎フレーム//しばらく点が入らなければ点数を減らす
	void Update();

	//点数からランクを出す
	Rank GetRank()const;
	//今のランクの区間の中でどこまで進んだか//0から1
	float GetGaugeRate()const;
	//点数が入っているか//0まで減ったらfalse//UIを出すかどうかに使う
	bool HasScore()const { return m_score > 0.0f; }

private:
	//点数を足して、減り始めるまでの猶予を最初からにする
	void AddPoint(float point);

	//今の合計点
	float m_score = 0.0f;
	//最後に点が入ってからのフレーム
	int m_idleFrame = 0;
};
