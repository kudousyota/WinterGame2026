#include "PlayerStateAttack.h"
#include "PlayerStateIdle.h"
#include "PlayerStateWalk.h"
#include "PlayerStateDodge.h"
#include "PlayerStateJump.h"
#include "../../../../System/Input.h"
#include "../../../../DataLoader/DataManager.h"
#include "../../../../Effect/EffectManager.h"
#include "../../../../System/SoundManager.h"
#include "../../../WickedWeave.h"
#include <algorithm>

namespace
{
	//PlayerParam.csvの値//読み直しがすぐ反映されるように毎回ここから読む
	const PlayerParam& Param()
	{
		return DataManager::GetInstance().GetPlayerParam();
	}

	//弾を撃つときの魔法陣の拡大率
	constexpr float kShotCircleScale = 7.0f;
	//ウィケッドウィーブのエフェクトの拡大率
	constexpr float kWitchHandScale = 40.0f;
	//エフェクトの原点から拳までの距離
	constexpr float kWitchHandFistDistance = 1.1f;
	//踏みつけエフェクトで衝撃が出る位置
	constexpr float kStompImpactOffset = 0.9f;

	//最初が速く、だんだん遅くなる
	float EaseOut(float t)
	{
		return 1.0f - (1.0f - t) * (1.0f - t);
	}
}

PlayerStateAttack::PlayerStateAttack(Player& player, AttackType type, const char* buttonName):
	PlayerStateBase(player),
	m_info(DataManager::GetInstance().GetAttackTable().GetInfo(type)),
	m_buttonName(buttonName)
{
}

void PlayerStateAttack::Enter()
{
	//狙う相手がいなかったらCSVの値分進む
	m_moveDistance = m_info.moveDistance;
	//空中で出した攻撃か
	m_isAir = !m_player.IsGround();
	//地面まで落ちる攻撃は、振りかぶる間だけその場に浮いて攻撃判定が出たら落ち始める
	m_isFalling = m_isAir && m_info.fallSpeed > 0.0f;
	if (m_isFalling)
	{
		auto vel = m_player.GetVelocity();
		vel.y = 0.0f;
		m_player.SetVelocity(vel);
		//落ちる速さは自分で決めるので重力は使わない
		m_player.SetGravityScale(0.0f);
	}
	else if (m_isAir && m_player.CanAirHover())
	{
		//空中の時は縦の速度を0にする
		auto vel = m_player.GetVelocity();
		vel.y = 0.0f;
		m_player.SetVelocity(vel);
		m_player.SetGravityScale(0.0f);
	}
	

	//上がる攻撃は縦の速度を自分で決めるので重力を使わない
	//地上でたまっていた下向きの速度が残ると沈むから縦の速度も0にしておく
	if (m_info.riseSpeed > 0.0f)
	{
		auto vel = m_player.GetVelocity();
		vel.y = 0.0f;
		m_player.SetVelocity(vel);
		m_player.SetGravityScale(0.0f);
	}

	//狙う相手がいればそちらを向く
	if (auto target = m_player.GetAttackTarget())
	{
		//敵への向き
		Vector3 toTarget = target->GetPos() - m_player.GetPos();
		toTarget.y = 0.0f;
		//重なっていると向きが決まらないそのときは向きを変えない
		if (toTarget.SqMagnitude() > 0.0f)
		{
			m_player.FaceTo(toTarget.Normalize());
		}

		//踏み込む攻撃だけ敵との距離に合わせて進む距離を変える
		if (m_info.moveDistance > 0.0f)
		{
			//体同士が触れる少し前で止まる
			float stopDistance = m_player.GetCollisionRadius() + target->GetCollisionRadius() + Param().stopMargin;
			float maxDistance = m_info.moveDistance * Param().maxMoveScale;
			//近すぎるときは進まず、遠すぎるときは最大距離まで
			float reach = std::clamp(toTarget.Magnitude() - stopDistance, 0.0f,maxDistance);
			//敵を運ぶ攻撃は敵を押していくので敵が近くても止まらずにCSVの距離は進む
			m_moveDistance = m_info.carry ? (std::max)(reach, m_info.moveDistance) : reach;
		}
	}
	//いなければ、入力があればその方向に向く
	else
	{
		auto dir = GetMoveInput();
		if (dir.SqMagnitude() > 0.0f)
		{
			//長さが1より短いと攻撃判定がずれるので正規化する
			m_player.FaceTo(dir.Normalize());
		}
	}
	//攻撃中はその場で止まる
	StopMove();
	//振りかぶりがある攻撃は最初だけ早回しにして腕が伸びきるまでを短くする
	//振りかぶりがない攻撃はCSVの再生速度で最初から再生する
	const float animScale = (m_info.windupFrame > 0) ? m_info.windupAnimScale : m_info.animScale;
	m_player.GetAnim().ChangeAnim(m_info.animName, m_info.loopAnim, animScale);
	//攻撃ごとに新しい番号をもらう
	m_attackId = m_player.IssueAttackId();
	m_hitIndex = 1;
}

void PlayerStateAttack::Update()
{
	auto& input = Input::Instance();

	//振りかぶりが終わったらCSVの再生速度に戻す
	//長押しや落下で途中returnしても戻し忘れないように最初に見る
	if (m_info.windupFrame > 0 && m_frame >= m_info.windupFrame)
	{
		m_player.GetAnim().SetAnimTimeScale(m_info.animScale);
	}

	//空中の攻撃から出す回避も、着地するまで1回だけ
	if (input.IsBuffered("Dodge", Param().inputBufferFrame) && m_player.CanDodge())
	{
		input.ConsumeBuffer("Dodge");
		ChangeState<PlayerStateDodge>();
		return;
	}

	//空中で出した攻撃は着地したら終わる
	if (m_isAir && !m_isFalling && m_player.IsGround())
	{
		ChangeToGroundState();
		return;
	}

	//受付フレームを過ぎたら次の攻撃の入力と回避キャンセルを受け付ける
	if (m_frame >= m_info.comboStartFrame)
	{
		//押したボタンによって次の攻撃が変わる
		//次の攻撃がないボタンは押されていない扱いにする
		std::optional<int> punchFrame;
		std::optional<int> kickFrame;
		if (m_info.nextPunch)
		{
			punchFrame = input.GetBufferedFrame("Punch", Param().inputBufferFrame);
		}
		if (m_info.nextKick)
		{
			kickFrame = input.GetBufferedFrame("Kick", Param().inputBufferFrame);
		}

		if (punchFrame || kickFrame)
		{
			//押したフレームが新しい方を選ぶ
			if (kickFrame && (!punchFrame || *kickFrame >= *punchFrame))
			{
				m_reservedNext = m_info.nextKick;
				m_reservedButton = "Kick";
			}
			else
			{
				m_reservedNext = m_info.nextPunch;
				m_reservedButton = "Punch";
			}
			//負けた方も消費しないと次のフレームで予約が上書きされてしまう
			input.ConsumeBuffer("Punch");
			input.ConsumeBuffer("Kick");
		}
	}

	//次の攻撃が予約されていたら構えに戻るモーションを待たずに次の攻撃にする
	if (m_reservedNext && m_frame >= m_info.cancelFrame)
	{
		ChangeAttackState(*m_reservedNext, m_reservedButton);
		return;
	}
	//自動でつながる攻撃はボタンを押さなくても次の攻撃になる
	if (m_info.autoNext && m_frame >= m_info.cancelFrame)
	{
		ChangeAttackState(*m_info.autoNext, m_buttonName);
		return;
	}

	//攻撃が終わったらIdleかWalkにする
	if (m_frame >= m_info.totalFrame)
	{
		ChangeToGroundState();
		return;
	}

	//攻撃判定が出た瞬間に振る音を鳴らす//落ちる攻撃は落ち始めに鳴る
	if (!m_isSwingPlayed && m_frame >= m_info.hitStartFrame)
	{
		SoundManager::Instance().PlaySE(SoundType::Swing);
		m_isSwingPlayed = true;
	}

	//地面まで落ちる攻撃は攻撃判定が出るフレームで止めて着地するまで落ち続ける
	if (m_isFalling && m_frame >= m_info.hitStartFrame)
	{
		if (!m_player.IsGround())
		{
			//振り上げた形のまま真下に一定の速さで落ちる
			m_player.SetAnimPause(true);
			m_player.SetVelocity(Vector3(0.0f, -m_info.fallSpeed, 0.0f));
			//落ちている間も当たる
			RequestHit();
			//フレームを進めないので、着地したらこのフレームから続きが再生される
			return;
		}

		//着地したら続きを再生する
		m_isFalling = false;
		//ここからは地上の攻撃として扱うので、空中攻撃の着地処理にかからないようにする
		m_isAir = false;
		m_player.SetAnimPause(false);
		m_player.SetGravityScale(1.0f);
		//落ちている間に当たった相手にも、着地の一撃をもう一度当てる
		//着地の一撃は2段目として数える
		m_attackId = m_player.IssueAttackId();
		m_hitIndex++;
	}

	//コンボの締めはCSVで決めたフレームでウィケッドウィーブを呼び出す
	//witchHandFrameが0なら攻撃判定が出た瞬間に呼び出す
	//地面まで落ちる攻撃は上でフレームを止めているので着地した瞬間に呼び出される
	const int witchHandFrame = (m_info.witchHandFrame > 0) ? m_info.witchHandFrame : m_info.hitStartFrame;
	if (m_info.witchHand && !m_isWitchHandSummoned && m_frame == witchHandFrame)
	{
		SummonWitchHand();
	}

	//攻撃判定が終わってもボタンを押し続けていたら弾を出す
	//操作を止めている間は押し続けても弾を出さない
	bool isHold = m_frame >= m_info.hitEndFrame && !m_player.IsInputLocked() && input.IsPressed(m_buttonName) && !m_reservedNext;
	m_player.SetAnimPause(isHold);
	if (isHold)
	{
		//長押しは前進も止める
		StopMove();
		//撃ち始めに魔法陣を出す
		if (m_shotCircleHandle == -1)
		{
			OpenShotCircle();
		}
		m_shotTimer--;
		if (m_shotTimer <= 0)
		{
			//弾を出す
			m_shotTimer = Param().shotInterval;
			ShotRequest request{AttackData(CharacterType::Player, m_info.type, Param().bulletDamage, Param().bulletRadius)};
			//弾では敵をのけぞらせない
			request.data.SetCanFlinch(false);
			request.speed = Param().bulletSpeed;
			request.forwardOffset = Param().hitForwardOffset;
			request.height = Param().hitHeight;
			m_player.RequestShot(request);
		}
		//フレームを進めないでボタンを離すと続きから進む
		return;
	}
	//ボタンを離したら魔法陣を消す
	CloseShotCircle();

	//後隙はスティックの移動かジャンプで切り上げられる
	if (TryRecoverCancel())
	{
		return;
	}

	//前進する
	UpdateMove();

	//多段ヒットの攻撃は、間隔ごとに新しい番号にして同じ相手にもう一度当たるようにする
	if (m_info.hitInterval > 0 && m_frame > m_info.hitStartFrame &&
		(m_frame - m_info.hitStartFrame) % m_info.hitInterval == 0)
	{
		m_attackId = m_player.IssueAttackId();
		m_hitIndex++;
	}

	if (IsHitActive())
	{
		RequestHit();
	}
	m_frame++;
}

bool PlayerStateAttack::TryRecoverCancel()
{
	//空中の攻撃は着地で終わるので、地上の攻撃だけ
	if (m_isAir) return false;
	//0なら切り上げられない技
	if (m_info.recoverFrame <= 0 || m_frame < m_info.recoverFrame) return false;
	//演出で操作を止めている間は動かさない
	if (m_player.IsInputLocked()) return false;

	auto& input = Input::Instance();
	//ジャンプで切り上げる
	if (input.IsBuffered("Jump", Param().inputBufferFrame))
	{
		input.ConsumeBuffer("Jump");
		m_player.ChangeState(std::make_unique<PlayerStateJump>(m_player, true));
		return true;
	}
	//スティックを倒したら歩き出す
	if (GetMoveInput().SqMagnitude() > 0.0f)
	{
		ChangeState<PlayerStateWalk>();
		return true;
	}
	return false;
}

void PlayerStateAttack::RequestHit()
{
	//攻撃を申請するだけ
	AttackRequest request{AttackData(CharacterType::Player, m_info.type, m_info.damage, m_info.radius)};
	request.data.SetKnockback(m_info.knockback);
	request.data.SetCanKnockdown(m_info.canKnockDown);
	request.data.SetCarry(m_info.carry);
	request.attackId = m_attackId;
	request.hitIndex = m_hitIndex;
	request.forwardOffset = Param().hitForwardOffset;
	request.height = Param().hitHeight;
	m_player.RequestAttack(request);
}

void PlayerStateAttack::OpenShotCircle()
{
	const Vector3& forward = m_player.GetForward();
	//弾が出る位置に出して、魔法陣から弾が出てくるように見せる
	const Vector3 pos = m_player.GetPos() + forward * Param().hitForwardOffset + Vector3(0.0f, Param().hitHeight, 0.0f);

	//魔法陣は地面に寝ているので、x軸で90度起こしてから撃つ方向へ向ける
	Vector3 rot;
	rot.x = DX_PI_F * 0.5f;
	rot.y = atan2f(-forward.x, -forward.z);
	m_shotCircleHandle = EffectManager::Instns().PlayEffect(EffectType::SummonCircle, pos, rot, kShotCircleScale);
}

void PlayerStateAttack::CloseShotCircle()
{
	EffectManager::Instns().FadeOutEffect(m_shotCircleHandle);
}

void PlayerStateAttack::Exit()
{
	//回避などで攻撃が途中で終わっても魔法陣を残さない
	CloseShotCircle();
	m_player.SetAnimPause(false);
	m_player.SetGravityScale(1.0f);
}

#ifdef _DEBUG
std::string PlayerStateAttack::GetDebugInfo() const
{
	char buf[160];
	sprintf_s(buf, "%s  Frame:%d/%d  Hit:%s  Id:%d  HitIndex:%d  Move:%.0f",
		m_info.animName.c_str(), m_frame, m_info.totalFrame, IsHitActive() ? "ON" : "OFF", m_attackId, m_hitIndex, m_moveDistance);
	return buf;
}
#endif

bool PlayerStateAttack::IsHitActive() const
{
	return m_info.hitStartFrame <= m_frame && m_frame < m_info.hitEndFrame;
}

void PlayerStateAttack::SummonWitchHand()
{
	m_isWitchHandSummoned = true;
	const AttackType type = *m_info.witchHand;

	const Vector3& forward = m_player.GetForward();
	//プレイヤーの右方向
	const Vector3 right(forward.z, 0.0f, -forward.x);
	const Vector3 up(0.0f, 1.0f, 0.0f);

	WickedWeave::SummonParam param;
	//拳や足が当たる場所//呼び出した瞬間に決めて、プレイヤーが動いてもその場に残す
	param.hitPos = m_player.GetPos() + forward * Param().witchHandForwardOffset + up * Param().hitHeight;
	param.effectScale = kWitchHandScale;

	if (type == AttackType::WitchStomp)
	{
		//踏みつけは真上から落ちてくるので、向きは水平だけ渡す
		param.effectType = EffectType::WickedWeaveStomp;
		//衝撃は原点より下に出るので、その分持ち上げて攻撃判定の位置で衝撃が出るようにする
		param.effectPos = param.hitPos + up * (kStompImpactOffset * kWitchHandScale);
		param.effectRot.y = atan2f(-forward.x, -forward.z);
	}
	else
	{
		//足技の締めは足、それ以外は腕
		const bool isLeg = (type == AttackType::WitchLeg);
		param.effectType = isLeg ? EffectType::WickedWeaveLeg : EffectType::WickedWeave;
		const float portalHeight = isLeg ? Param().witchLegPortalHeight : Param().witchHandPortalHeight;

		//カメラがいる側と反対の横から出す
		const bool isCameraRight = m_player.GetCameraForward().Dot(right) < 0.0f;
		const float side = isCameraRight ? -Param().witchHandPortalSide : Param().witchHandPortalSide;

		//魔法陣を出したい位置から着弾点へ向かう方向に拳を突き出す
		//後ろから出すと前の敵へ向かう線が体を通るので、横に離して体の外を通す
		const Vector3 portalPos = m_player.GetPos() - forward * Param().witchHandPortalBack + up * portalHeight + right * side;
		const Vector3 punchDir = (param.hitPos - portalPos).Normalize();

		//拳が着弾点に来るように、原点を拳の分だけ手前にずらす
		param.effectPos = param.hitPos - punchDir * (kWitchHandFistDistance * kWitchHandScale);
		param.effectRot.x = asinf(punchDir.y);
		param.effectRot.y = atan2f(-punchDir.x, -punchDir.z);
	}

	//足技とは別の番号にして、足技が当たった相手にも当たるようにする
	const auto& info = DataManager::GetInstance().GetAttackTable().GetInfo(type);
	m_player.AddWickedWeave(std::make_unique<WickedWeave>(info, m_player.IssueAttackId(), param));
	//呼び出した瞬間に鳴らす
	SoundManager::Instance().PlaySE(SoundType::WickedWeave);
}

void PlayerStateAttack::UpdateMove()
{
	//上がる攻撃は、攻撃判定が出ている間は上昇する
	if (m_info.riseSpeed > 0.0f)
	{
		auto vel = m_player.GetVelocity();
		vel.y = IsHitActive() ? m_info.riseSpeed : 0.0f;
		m_player.SetVelocity(vel);
	}

	//前進するフレームの外では止まる
	if (m_frame < m_info.moveStartFrame || m_frame >= m_info.moveEndFrame)
	{
		StopMove();
		return;
	}

	//前進の何割まで進んだかを、今のフレームと次のフレームで求める
	float moveFrame = static_cast<float>(m_info.moveEndFrame - m_info.moveStartFrame);
	float t0 = (m_frame - m_info.moveStartFrame) / moveFrame;
	float t1 = (m_frame + 1 - m_info.moveStartFrame) / moveFrame;
	//その差がこのフレームで進む距離
	float step = m_moveDistance * (EaseOut(t1) - EaseOut(t0));

	//落下の速度は残して、横の移動だけ入れる
	//上がる攻撃は、前進している間だけ上向きの速度にする(前へ進みながら上がるので斜め上に動く)
	Vector3 move = m_player.GetForward() * step;
	auto vel = m_player.GetVelocity();
	float velY = (m_info.riseSpeed > 0.0f) ? m_info.riseSpeed : vel.y;
	m_player.SetVelocity(Vector3(move.x, velY, move.z));
}
