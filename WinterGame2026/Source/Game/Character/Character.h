#pragma once
#include "Vector3.h"
#include "Geometry.h"
#include "StateBase.h"
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include "../../System/Animation.h"
#include "../../Common/CharacterType.h"
#include "../../DataLoader/AttackData.h"

//攻撃の申請
struct AttackRequest
{
	//ダメージ、半径、誰の攻撃か
	AttackData data;
	//攻撃1回ごとの番号
	int attackId = 0;
	//多段ヒットの何段目か//1から数える//書かなければ1段目
	int hitIndex = 1;
	//足元からキャラクターの前方への距離
	float forwardOffset = 0.0f;
	//足元からの高さ
	float height = 0.0f;
	//カプセル判定の向きと長さ
	Vector3 dir = Vector3(0.0f, 0.0f, 0.0f);
	float length = 0.0f;
	//trueならキャラクターの位置に関係なくworldPosで判定する
	//呼び出した後もその場に残る攻撃に使う
	bool useWorldPos = false;
	Vector3 worldPos = Vector3(0.0f, 0.0f, 0.0f);
};
//飛び道具の種類
enum class ShotKind
{
	//まっすぐ飛ぶ弾
	Bullet,
	//足元から広がる衝撃波
	Shockwave,
};

struct ShotRequest
{
	AttackData data;
	//書かなければ今まで通り弾になる
	ShotKind kind = ShotKind::Bullet;
	//弾は飛ぶ速さ、衝撃波は1フレームに広がる量
	float speed = 0.0f;
	float forwardOffset = 0.0f;
	float height = 0.0f;
};

//攻撃を受けた結果
//BattleSystemがイベントに入れて、チュートリアルやスコアで使う
enum class HitResult
{
	//無敵中か死亡中で当たっていない
	Ignored,
	//ダメージだけ受けた//倒れている間の追い打ちなど
	DamageOnly,
	//怯んだか吹っ飛んだ
	Flinch,
	//浮いているところを叩き落とされた
	Knockdown,
	//このダメージで倒れた
	Killed,
};

class Character
{
public:
	Character();
	virtual~Character();

	virtual void Init();
	virtual void Update();
	//当たり判定の押し出しなどが終わった後に呼ばれる
	//確定した位置と向きをモデルに反映する
	virtual void LateUpdate() {}
	virtual void Draw();

	//ダメージ
	virtual void Damage(int damage);

	//死亡判定
	bool IsDead()const;

	//ステートを変更する
	//Update中に今のステートを破棄しないよう実際の切り替えはUpdateStateの中で行う
	void ChangeState(std::unique_ptr<StateBase> nextState);
	//現在のステートの種類を取得
	StateBase::StateKind GetStateKind()const;

	//水平方向の速度を0にする
	void StopMove();

	//ステートから操作するためのアクセサ
	const Vector3& GetPos()const { return m_pos; }
	void SetPosition(const Vector3& pos) { m_pos = pos; }
	//瞬間移動させる//前の位置も一緒に移すので、壁のすり抜け判定に引っかからない
	//出現やリスポーンなど間を通ってきたことにしたくない移動で使う
	void Warp(const Vector3& pos) { m_pos = pos; m_prevPos = pos; }
	//今の位置を前の位置として覚える//全員が動く前に1回だけ呼ぶ
	void SavePrevPos() { m_prevPos = m_pos; }
	//このフレームに動き始める前の位置//壁のすり抜けを防ぐ線の始点に使う
	const Vector3& GetPrevPos()const { return m_prevPos; }
	const Vector3& GetVelocity()const { return m_velocity; }
	void SetVelocity(const Vector3& velocity) { m_velocity = velocity; }
	const Vector3& GetForward()const { return m_forward; }
	
	//速度
	float GetSpeed()const { return m_speed; }

	//HP
	int GetHp()const { return m_hp; }
	int GetMaxHp()const { return m_maxhp; }

	bool IsGround()const { return m_isGround; }
	//ステージとの当たり判定の結果を反映する
	void SetGround(bool isGround) { m_isGround = isGround; }
	void SetInvincible(bool isInvincible) { m_isInvincible = isInvincible; }
	void SetJustDodgeWindow(bool isWindow) { m_isJustDodgeWindow = isWindow; }
	//キャラクタータイプを取得
	virtual CharacterType GetCharacterType()const = 0;
	//アニメーション
	Animation& GetAnim() { return m_anim; }

	//体の大きさ、部位の位置
	//身長
	float GetHeight()const { return m_height; }
	//体の中心
	Vector3 GetCenterPos()const { return Vector3(m_pos.x, m_pos.y + m_height * 0.5f, m_pos.z); }
	//頭のてっぺん
	Vector3 GetHeadPos()const { return Vector3(m_pos.x, m_pos.y + m_height, m_pos.z); }

	//当たり判定
	//当たり判定のカプセル
	Geometry::Capsule GetCollisionCapsule()const;
	//ジャスト回避判定のカプセル
	Geometry::Capsule GetJustDodgeCapsule()const;
	//カプセル軸の長さ
	//身長が直径より小さい場合は球として扱う
	float GetCollisionHeight()const;
	//カプセルの半径
	float GetCollisionRadius()const { return m_collisionRadius; }
	//ジャスト回避判定の半径(通常の当たり判定より少し大きくする)
	float GetJustDodgeRadius()const { return m_justDodgeRadius; }
	//ジャスト回避の受付中か
	bool IsJustDodgeWindow()const { return m_isJustDodgeWindow; }

	//攻撃を受けられる状態か
	bool CanBeHit()const { return !m_isInvincible && m_hitInvincibleFrame <= 0 && !m_isDead; }
	//無敵中か//今は回避中だけ無敵になる//被弾後の無敵は含まない
	bool IsInvincible()const { return m_isInvincible && !m_isDead; }
	//攻撃を受けたときに呼ばれる(damageは補正を計算した後の最終ダメージ)
	//どうなったかを返す
	virtual HitResult OnHit(const AttackData& attackData, int damage);
	//ジャスト回避に成功したときに呼ばれる
	virtual void OnJustDodge() {}

	//攻撃する側
	//攻撃を始めるたびに新しい番号を発行する
	//番号は全キャラクターで共通にして同じ番号が二度と出ないようにする
	int IssueAttackId() { return ++s_attackIdCounter; }
	//攻撃を申請する
	void RequestAttack(const AttackRequest& request) { m_attackRequests.push_back(request); }
	
	void RequestShot(const ShotRequest& request) { m_shotRequests.push_back(request); }

	//このフレームに申請された攻撃を取り出す
	std::vector<AttackRequest> TakeAttackRequests();
	//このフレームに申請された飛び道具を取り出す
	std::vector<ShotRequest> TakeShotRequests();
	//申請された攻撃の判定位置
	Vector3 GetAttackPos(const AttackRequest& request)const;
	Vector3 GetShotPos(const ShotRequest& request)const;
	//攻撃を受ける側
	//この攻撃はもう受けたか
	bool HasReceivedAttack(const Character* attacker, int attackId)const;
	//この攻撃を受けたことを記録する
	void MarkAttackReceived(const Character* attacker, int attackId);

	//読み直したステータスを反映する
	virtual void ReloadStatus();
	//受けるダメージ倍率
	virtual float GetDamageRate(const Vector3& start, const Vector3& end, float radius)const { return 1.0f; }

	//壁に当たったか
	void SetHitWall(bool isHit) { m_isHitWall = isHit; }
	bool IsHitWall()const { return m_isHitWall; }
	//ボスの広場の柱に当たったか
	void SetHitPillar(bool isHit) { m_isHitPillar = isHit; }
	bool IsHitPillar()const { return m_isHitPillar; }
#ifdef _DEBUG
	//デバッグ表示用のステート情報
	std::string GetDebugStateText()const;
#endif

protected:
	
	void LoadStatus(const std::string& name);
	//ステートの更新と切り替えを行う
	void UpdateState();
	
private:
	//予約されているステートがあれば切り替える
	void ApplyNextState();

protected:
	//現在のステート
	std::unique_ptr<StateBase> m_pState;
	//次のステート
	std::unique_ptr<StateBase> m_pNextState;
	Animation m_anim;

	//位置
	Vector3 m_pos = Vector3(0.0f,0.0f,0.0f);
	//このフレームに動き始める前の位置
	Vector3 m_prevPos = Vector3(0.0f, 0.0f, 0.0f);
	//向いている方向
	Vector3 m_forward = Vector3(0.0f, 0.0f, 0.0f);
	//速度
	Vector3 m_velocity = Vector3(0.0f, 0.0f, 0.0f);
	//モデルのY軸回転の角度
	float m_angle = 0.0f;
	//スピード
	float m_speed = 0.0f;
	//重力
	float m_gravity = 0.0f;

	//ステータス
	//HP
	int m_hp = 0;
	//HPの最大値
	int m_maxhp = 0;
	//State.csvでの名前
	std::string m_statusName;

	//攻撃
	//発行した攻撃番号
	inline static int s_attackIdCounter = 0;
	//このフレームに申請された攻撃
	std::vector<AttackRequest> m_attackRequests;
	//このフレームに申請された飛び道具
	std::vector<ShotRequest> m_shotRequests;
	//攻撃してきた相手ごとに、最近受けた攻撃番号を覚えておく
	std::unordered_map<const Character*, std::vector<int>> m_receivedAttackIds;
	//状態
	//今地面にいるか
	bool m_isGround = false;
	//今ダメージを食らっているか
	bool m_isDamage = false;
	//無敵中
	bool m_isInvincible = false;
	//死亡しているか
	bool m_isDead = false;
	//ジャスト回避の受付中か
	bool m_isJustDodgeWindow = false;
	//壁に当たったか
	bool m_isHitWall = false;
	bool m_isHitPillar = false;

	//体の大きさ、当たり判定
	//身長
	float m_height = 0.0f;
	//カプセルの半径
	float m_collisionRadius = 0.0f;
	//ジャスト回避判定の半径
	float m_justDodgeRadius = 0.0f;
	//被弾後の無敵の残りフレーム数
	int m_hitInvincibleFrame = 0;
};

