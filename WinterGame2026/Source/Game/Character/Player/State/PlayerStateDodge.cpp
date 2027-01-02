#include "PlayerStateDodge.h"
#include "PlayerStateIdle.h"
#include "PlayerStateWalk.h"
#include "../../../../DataLoader/DataManager.h"
#include "../../../../System/SoundManager.h"

//回避の長さや速さはPlayerParam.csvに書く

void PlayerStateDodge::Enter()
{
	//空中で出したら権利を使い切る//どのステートから来てもここで使う
	if (!m_player.IsGround())
	{
		m_player.UseAirDodge();
	}

	//入力方向に回避する。入力がなければ向いている方向に回避する
	auto input = GetMoveInput();
	if (input.SqMagnitude() > 0.0f)
	{
		m_dir = input.Normalize();
	}
	else
	{
		m_dir = m_player.GetForward();
	}
	//アニメーションの再生
	m_player.GetAnim().ChangeAnim("Player|Dodge",false,1.5f);

	//回避中は無敵
	m_player.SetInvincible(true);
	//回避の出始めはジャスト回避を受け付ける
	m_player.SetJustDodgeWindow(true);

	SoundManager::Instance().PlaySE(SoundType::Dodge);
}

void PlayerStateDodge::Update()
{
	const auto& param = DataManager::GetInstance().GetPlayerParam();

	//回避が終わったら入力に応じてIdleかWalkにする
	if (m_frame >= param.dodgeFrame)
	{
		if (GetMoveInput().SqMagnitude() > 0.0f)
		{
			ChangeState<PlayerStateWalk>();
		}
		else
		{
			StopMove();
			ChangeState<PlayerStateIdle>();
		}
		return;
	}

	//回避方向に移動する
	auto move = m_dir * (m_player.GetSpeed() * param.dodgeSpeedScale);
	auto vel = m_player.GetVelocity();
	m_player.SetVelocity(Vector3(move.x, vel.y, move.z));

	m_frame++;

	//受付時間を過ぎたらジャスト回避は成立しない(無敵は続く)
	if (m_frame >= param.justDodgeFrame)
	{
		m_player.SetJustDodgeWindow(false);
	}
}

void PlayerStateDodge::Exit()
{
	//無敵を解除する
	m_player.SetInvincible(false);
	m_player.SetJustDodgeWindow(false);
}
