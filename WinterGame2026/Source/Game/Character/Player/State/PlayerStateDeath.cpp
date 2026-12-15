#include "PlayerStateDeath.h"

namespace
{
	//倒れるアニメーション
	const char* const kDeathAnimName = "Player|Dead";
	//倒れるアニメーションの再生速度
	//等倍だと地面に着く前にゲームオーバーの花びらが画面を覆い始めるので、少し速くして倒れきるところまで見せる
	constexpr float kDeathAnimScale = 1.5f;
}

void PlayerStateDeath::Enter()
{
	StopMove();
	//倒れたまま止めるのでループしない
	m_player.GetAnim().ChangeAnim(kDeathAnimName, false, kDeathAnimScale);
}

void PlayerStateDeath::Update()
{
	//その場で止まる
	StopMove();
}
