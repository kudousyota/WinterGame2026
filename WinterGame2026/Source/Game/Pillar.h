#pragma once
#include <vector>

class Character;

//ボスの広場を囲むように立っている柱
//ボスの突進がぶつかるとスタンする//スタンさせるのはEnemyStateCharge
class Pillar
{
public:
	Pillar() = default;
	Pillar(const Pillar&) = delete;
	Pillar& operator=(const Pillar&) = delete;
	~Pillar();

	//柱を輪の形に並べて置く//呼ばなければ1本も立たない
	void Init();
	void Draw() const;

	//柱にめり込んでいたら押し出す//どれかの柱に当たったらtrueを返す
	bool ResolveWall(Character& character);
	//カメラが柱に隠れないようにするために渡す
	const std::vector<int>& GetCollisionHandles() const { return m_collHandles; }

private:
	//描画に使うモデル
	std::vector<int> m_modelHandles;
	//当たり判定に使うモデル//溝や上の板に引っかからないようにただの円柱にしている
	std::vector<int> m_collHandles;
};
