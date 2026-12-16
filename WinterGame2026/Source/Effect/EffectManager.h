#pragma once
#include "../Math/Vector3.h"
#include <vector>
#include <array>
#include <memory>

enum class EffectType
{
	Hit,
	WickedWeave,
	WickedWeaveLeg,
	WickedWeaveStomp,
	AttackTelegraph,
	//弾を撃つときの魔法陣(止めるまで残る)
	SummonCircle,
	//魔法の弾(止めるまで残る)
	MagicBullet,
	//ロックオン中の敵に付けるマーカー(止めるまで残る)
	LockOn,
	//ウェーブ中に通れない壁(止めるまで残る)
	GateWall,
	//ボスの背中の弱点の目印(止めるまで残る)
	WeakPoint,
	//ボスのジャンプ攻撃の衝撃波(止めるまで残る。大きさはコードで半径に合わせる)
	Shockwave,
	//エイリアンのブレス//Effekseerの+Z方向に伸びるので攻撃の向きに回して出す
	AlienBreath,
	//敵が消えるときの光の粒//紫の光が広がって粒が上へ昇りながら消える
	EnemyDeath,
	//ボスの弱点に当たったときの金色の破裂//普通のヒットに重ねて出す
	WeakPointHit,
	//敵が出てくるときの魔法陣//足元に広がって光の柱と粒が昇る
	EnemySpawn,
	//ジャスト回避が決まったときの光//白い光と輪が広がって星が飛び散る
	JustDodge,
	//ゲームオーバーに切り替わる前の赤い花びら//渦を巻いて画面を埋めてから消える
	GameOverPetals,
	//ゲームオーバー画面の深海の背景//光の筋と泡が出続けるので止めるまで残る
	GameOverAbyss,
	Max
};
class Effect;
class EffectManager
{
public:
	static EffectManager& Instns();
	void Init();
	void Update();
	void Draw();
	//再生中のエフェクト停止とロード済みリソースの解放
	void Terminate();
	//指定した種類と座標でエフェクトを再生する
	//rotは各軸の回転(ラジアン。xが上下の傾き、yが水平の向き)
	//scaleは拡大率(1単位=1cmなのでEffekseer側の大きさに合わせて拡大する)
	//startFrameを渡すと、そのフレームまで進めた状態から再生する(シーンをまたいで演出の続きを出すときに使う)
	int PlayEffect(EffectType type, const Vector3& pos, const Vector3& rot = Vector3(), float scale = 20.0f, int startFrame = 0);
	//カメラの正面のdistanceだけ離れたところに、カメラのほうへ向けてエフェクトを出す
	//画面全体を覆う演出用//Effekseerで-Z方向を奥として作ったエフェクトに使う
	int PlayEffectInFrontOfCamera(EffectType type, const Vector3& cameraPos, const Vector3& cameraTarget, float distance, float scale, int startFrame = 0);
	//再生中のエフェクトを、今のカメラの正面へ置き直す(カメラが動いても画面の真ん中に出し続ける)
	void SetEffectInFrontOfCamera(int handle, const Vector3& cameraPos, const Vector3& cameraTarget, float distance);
	//再生中のエフェクトを1つだけ描画する(UIの上下に分けて重ねたいときに使う)
	//-1や再生が終わったハンドルを渡したときは何もしない
	void DrawEffect(int handle);
	//個別でエフェクトを停止する
	//止めた後、渡したハンドルを-1にする。-1を渡したときは何もしない
	void StopEffect(int& handle);
	//エフェクトを停止する
	void StopAll();
	//再生中のエフェクトを動かす(弾などについていかせる)
	void SetEffectPos(int handle, const Vector3& pos);
	//再生中のエフェクトの大きさを軸ごとに変える(広がるリングなどに使う)
	void SetEffectScale(int handle, const Vector3& scale);
	//再生中のエフェクトの不透明度を変える(0で見えない、1で普通)
	void SetEffectAlpha(int handle, float alpha);
	//すぐ消さずに、エフェクト側で決めたフェードアウトをしてから消す
	//止めた後、渡したハンドルを-1にする。-1を渡したときは何もしない
	void FadeOutEffect(int& handle);

	int GetResourceHandle(EffectType type) const;

private:
	//コンストラクタとデストラクタをプライベートにして、シングルトンパターンを実装
	EffectManager() = default;
	virtual ~EffectManager() = default;
	//コピーコンストラクタと代入演算子を削除して、シングルトンのインスタンスが複製されないようにする
	EffectManager(const EffectManager&) = delete;
	EffectManager& operator=(const EffectManager&) = delete;

	//エフェクトの種類ごとのリソースハンドル(未読み込みは-1)
	std::array<int, static_cast<int>(EffectType::Max)> m_resourceHandles;
	std::vector<std::unique_ptr<Effect>> m_effects;
};
