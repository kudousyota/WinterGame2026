#include "PlayerStateDamage.h"
#include "PlayerStateIdle.h"
#include "PlayerStateWalk.h"
#include "PlayerStateJump.h"
#include "PlayerStateDodge.h"
#include "../../../../System/Input.h"
#include "../../../../DataLoader/DataManager.h"

namespace
{
	//被弾のアニメーション
	const char* const kDamageAnimName = "Player|Hit";
}

void PlayerStateDamage::Enter()
{
	//のけぞり中はその場で止まる
	StopMove();
	//のけぞりが長いと動けない時間が長くてもっさりするので、速めに再生する
	m_player.GetAnim().ChangeAnim(kDamageAnimName, false, DataManager::GetInstance().GetPlayerParam().hitAnimScale);
	m_frame = 0;
}

void PlayerStateDamage::Update()
{
	StopMove();
	m_frame++;

	const auto& param = DataManager::GetInstance().GetPlayerParam();
	//演出で操作を止めている間は、アニメーションが終わるまで待つ
	const bool canInput = !m_player.IsInputLocked();

	//少し経ったら回避でのけぞりから抜けられる
	if (canInput && m_player.IsGround() && m_frame >= param.hitDodgeFrame)
	{
		auto& input = Input::Instance();
		if (input.IsBuffered("Dodge", param.inputBufferFrame))
		{
			input.ConsumeBuffer("Dodge");
			ChangeState<PlayerStateDodge>();
			return;
		}
	}

	//のけぞりの終わりぎわは、アニメーションが終わるのを待たずに動き出せる
	const bool canRecover = canInput && m_frame >= param.hitRecoverFrame;
	if (canRecover && m_player.IsGround())
	{
		//ジャンプ、回避、攻撃
		if (TryGroundAction(param.inputBufferFrame)) return;
		//移動
		if (GetMoveInput().SqMagnitude() > 0.0f)
		{
			ChangeState<PlayerStateWalk>();
			return;
		}
	}

	//それまではのけぞりのアニメーションが終わるまで動けない
	if (!canRecover && !m_player.GetAnim().GetAnimEndFlag()) return;
	//地上で何も入力していなければ、アニメーションを最後まで見せる
	//空中なら動き出せるようになった時点で下の落下にする
	if (!m_player.GetAnim().GetAnimEndFlag() && m_player.IsGround()) return;

	//空中ならそのまま落下にする
	if (!m_player.IsGround())
	{
		m_player.ChangeState(std::make_unique<PlayerStateJump>(m_player, false));
		return;
	}

	//地上なら入力に応じてIdleかWalkにする
	if (GetMoveInput().SqMagnitude() > 0.0f)
	{
		ChangeState<PlayerStateWalk>();
	}
	else
	{
		ChangeState<PlayerStateIdle>();
	}
}