#pragma once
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
		Max
	};
	//毎フレーム
	void Update();
	//点数を足す
	void AddPoint(float point);
};

