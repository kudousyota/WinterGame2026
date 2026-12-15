#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include <optional>
#include "AttackData.h"

class AttackTable
{
public:
	struct AttackInfo
	{
		//攻撃の種類
		AttackType type = AttackType::Punch;
		//攻撃全体のフレーム数
		int totalFrame = 0;
		//攻撃判定が出るフレーム
		int hitStartFrame = 0;
		//攻撃判定が消えるフレーム
		int hitEndFrame = 0;
		//次の攻撃の入力を受け付け始めるフレーム
		int comboStartFrame = 0;
		//次の攻撃が予約されていたら、このフレームで次の攻撃に切り替える
		int cancelFrame = 0;
		//地上の攻撃は、このフレームからスティックの移動とジャンプで後隙を切り上げられる
		//0なら切り上げられず、totalFrameまで待つ
		int recoverFrame = 0;
		//ダメージ
		int damage = 0;
		//攻撃判定の半径
		float radius = 0.0f;
		//多段ヒットの間隔(このフレームごとに別の攻撃として当たり直す。0なら1回だけ当たる)
		int hitInterval = 0;
		//前進を始めるフレーム
		int moveStartFrame = 0;
		//前進を終えるフレーム
		int moveEndFrame = 0;
		//進む距離
		float moveDistance = 0.0f;
		//落ちるスピード
		float fallSpeed = 0.0f;
		//吹っ飛ぶ距離
		float knockback = 0.0f;
		//浮いている敵を叩き落とせるか
		bool canKnockDown = false;
		//攻撃判定の長さ(0なら球で0より大きかったらカプセル状に延びていく)
		float length = 0.0f;
		//攻撃判定が1フレームに伸びる長さ
		float growSpeed = 0.0f;
		//アニメーションの名前
		std::string animName;
		//コンボ中にパンチを押したとき次に出す攻撃(なければ空)
		std::optional<AttackType> nextPunch;
		//コンボ中にキックを押したとき次に出す攻撃(なければ空)
		std::optional<AttackType> nextKick;
		//コンボの締めで攻撃判定が出たときに呼び出すウィケッドウィーブ(なければ空)
		std::optional<AttackType> witchHand;
		//この攻撃が終わったら、ボタンを押さなくても自動で出す攻撃(なければ空)
		std::optional<AttackType> autoNext;
		//前進している間、1フレームに上がる高さ(cm)。0なら上がらない
		float riseSpeed = 0.0f;
		//当たった敵を自分の目の前に引き寄せて一緒に運ぶか
		bool carry = false;
		//予備動作の振りかぶりを、普通と違う速さで再生するフレーム数//0なら普通の速さのまま
		//敵は1より小さくして溜めに見せ、プレイヤーは1より大きくして早回しにする
		int windupFrame = 0;
		//予備動作の間のアニメーションの再生速度//1.0で等倍
		float windupAnimScale = 1.0f;
		//予備動作の後のアニメーションの再生速度//1.0で等倍
		//技の長さ(フレーム数)や上がる速さとは別なので、速くしても上がる高さは変わらない
		float animScale = 1.0f;
		//アニメーションを繰り返すか//速く再生すると技の途中でアニメが終わるので、回り続ける技はループさせる
		bool loopAnim = false;
		//ウィケッドウィーブを呼び出すフレーム//0なら攻撃判定が出たフレームで呼び出す
		int witchHandFrame = 0;
		//当たったときのヒットストップのフレーム数
		int hitStopFrame = 0;
		//当たったときのカメラシェイクの強さとフレーム数
		float shakePower = 0.0f;
		int shakeFrame = 0;
		//当たった相手をのけぞらせるか//falseならダメージだけ与える
		bool canFlinch = true;
	};

	//CSVの行データ
	using Rows = std::vector<std::vector<std::string>>;

	void Load(const Rows& hitRows, const Rows& motionRows, const Rows& comboRows);

	//攻撃の種類からパラメータを取得
	const AttackInfo& GetInfo(AttackType type)const;
private:
	std::unordered_map<AttackType, AttackInfo> m_infoList;
};
