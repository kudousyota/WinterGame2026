#include "PlayerStateJump.h"
#include "PlayerStateDodge.h"
#include "../../../../System/Input.h"
#include "../../../../DataLoader/DataManager.h"

PlayerStateJump::PlayerStateJump(Player& player, bool isJump):
PlayerStateBase(player)
{
	m_isJump = isJump;
}

void PlayerStateJump::Enter()
{
	//落下状態になったらアニメーションを変える
	m_player.GetAnim().ChangeAnim("Player|Jump", false);
	if (m_isJump)
	{
		//ジャンプ状態になったら上方向に速度を与える
		auto vel = m_player.GetVelocity();
		vel.y = DataManager::GetInstance().GetPlayerParam().jumpPower;
		m_player.SetVelocity(vel);
	}
	else
	{
		//空中コンボの後、段差から落ちた時は浮ける権利を使い切る
		m_player.UseAirHover();
	}
}

void PlayerStateJump::Update()
{
	auto& input = Input::Instance();
	const auto& param = DataManager::GetInstance().GetPlayerParam();

	//着地したら入力に応じてIdleかWalkにする
	if (m_player.IsGround())
	{
		ChangeToGroundState();
		return;
	}

	//回避ボタンが押されたらDodgeにする//着地するまで1回だけ
	//空中で回避が終わったら、IdleかWalkが空中なのを見て落下に戻す
	if (input.IsBuffered("Dodge", param.inputBufferFrame) && m_player.CanDodge())
	{
		//回避に使ったので消費する
		input.ConsumeBuffer("Dodge");
		ChangeState<PlayerStateDodge>();
		return;
	}

	//パンチボタンが押されたらパンチコンボの1段目を出す
	if (input.IsBuffered("Punch", param.inputBufferFrame))
	{
		//1段目に使った入力を消して2段目が勝手に出ないようにする
		input.ConsumeBuffer("Punch");
		ChangeAttackState(AttackType::AirPunch, "Punch");
		return;
	}
	//キックボタンが押されたらキックコンボの1段目を出す
	if (input.IsBuffered("Kick", param.inputBufferFrame))
	{
		//1段目に使った入力を消して2段目が勝手に出ないようにする
		input.ConsumeBuffer("Kick");
		ChangeAttackState(AttackType::AirSkyKick, "Kick");
		return;
	}
	if (input.IsBuffered("Jump", param.inputBufferFrame) && m_player.CanDobuleJump())
	{
		//1段目に使った入力を消して2段目が勝手に出ないようにする
		input.ConsumeBuffer("Jump");
		//権利を使い切る
		m_player.UseDoubuleJump();
		//上方向に速度を与えなおす
		auto vel = m_player.GetVelocity();
		vel.y = param.jumpPower;
		m_player.SetVelocity(vel);
		//アニメーションの再生
		m_player.GetAnim().ChangeAnim("Player|Jump", false);
	}
	//空中でも移動できる
	Move(param.airMoveSpeedScale);
}
