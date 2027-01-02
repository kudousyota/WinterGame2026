#include "BattleRank.h"
#include <algorithm>
#include <iterator>

namespace
{
	//各ランクになる点数//D C B A S SS 上限の順
	//最後の上限があるので、SSでも次の区間の点数を読める
	constexpr float kRankScores[] = { 0.0f, 100.0f, 250.0f, 450.0f, 700.0f, 1000.0f, 1400.0f };
	static_assert(std::size(kRankScores) == static_cast<size_t>(BattleRank::Rank::Max) + 1, "ランクの数と点数の表が合っていない");
	//点数の上限
	constexpr float kMaxScore = kRankScores[std::size(kRankScores) - 1];

	//ランクごとに出す文字//D C B A S SSの順
	constexpr const char* kRankTexts[] = { "D", "C", "B", "A", "S", "SS" };
	static_assert(std::size(kRankTexts) == static_cast<size_t>(BattleRank::Rank::Max), "ランクの数と文字の表が合っていない");

	//打撃を当てたときの点数//多段ヒットは1段目だけ
	constexpr float kHitPoint = 30.0f;
	//多段ヒットの2段目からの点数//回転蹴りなどで上がりすぎないように少なくする
	constexpr float kMultiHitPoint = 10.0f;
	//弾を当てたときの点数//連射できるので打撃よりずっと少なくする
	constexpr float kBulletPoint = 3.0f;
	//ジャスト回避の点数
	constexpr float kJustDodgePoint = 50.0f;
	//被弾したときに残す点数の割合
	constexpr float kDamagedScoreRate = 0.5f;
	//最後に点が入ってから減り始めるまでのフレーム
	constexpr int kGraceFrame = 150;
	//猶予が切れてから1フレームに減る点数
	constexpr float kDecayPerFrame = 0.5f;
}

const char* BattleRank::ToText(Rank rank)
{
	return kRankTexts[static_cast<int>(rank)];
}

void BattleRank::Consume(const std::vector<BattleEvent>& events)
{
	for (const BattleEvent& event : events)
	{
		//攻撃された側で見分ける//飛び道具は攻撃した側がnullptrなので
		if (!event.target) continue;
		const bool isPlayerTarget = event.target->GetCharacterType() == CharacterType::Player;

		if (event.type == BattleEvent::Type::Hit)
		{
			//無敵などで受けなかったときは数えない
			if (event.result == HitResult::Ignored) continue;

			if (isPlayerTarget)
			{
				//被弾したら点数を減らす//猶予はそのまま
				m_score *= kDamagedScoreRate;
			}
			//飛び道具は攻撃した側がnullptr//弾のhitIndexはいつも1なので、打撃より先に見分ける
			else if (!event.attacker)
			{
				AddPoint(kBulletPoint);
			}
			else if (event.hitIndex >= 2)
			{
				AddPoint(kMultiHitPoint);
			}
			else
			{
				AddPoint(kHitPoint);
			}
		}
		else if (event.type == BattleEvent::Type::JustDodge && isPlayerTarget)
		{
			AddPoint(kJustDodgePoint);
		}
	}
}

void BattleRank::Update()
{
	//点が入ってすぐは減らさない
	if (m_idleFrame < kGraceFrame)
	{
		m_idleFrame++;
		return;
	}
	m_score = (std::max)(m_score - kDecayPerFrame, 0.0f);
}

BattleRank::Rank BattleRank::GetRank()const
{
	//上のランクから見て、点数が届いている最初のランク
	for (int i = static_cast<int>(Rank::Max) - 1; i > 0; i--)
	{
		if (m_score >= kRankScores[i]) return static_cast<Rank>(i);
	}
	return Rank::D;
}

float BattleRank::GetGaugeRate()const
{
	const int rank = static_cast<int>(GetRank());
	const float start = kRankScores[rank];
	const float end = kRankScores[rank + 1];
	return (m_score - start) / (end - start);
}

void BattleRank::AddPoint(float point)
{
	//上限で止めるのでSSのゲージは1を超えない
	m_score = (std::min)(m_score + point, kMaxScore);
	m_idleFrame = 0;
}
