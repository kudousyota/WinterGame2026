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
	//毎フレーム
	void Update();
	
	//このフレームの戦闘から点数を足したり引いたりする
	void Consume(const std::vector<BattleSystem>& battles);

	Rank GetRank()const { return m_rank; }
	//今のランクの中での割合
	float GetGaugeRate()const { return m_gauge; }


private:
	//点数を足す
	void AddPoint(float point);
	//被弾したときにランクを下げる
	void Penalty();

	float m_point = 0.0f;
	Rank m_rank = Rank::D;
	float m_gauge = 0.0f;
	//最後に点がはいってからのフレーム
	int m_lastFrame = 0;
};

