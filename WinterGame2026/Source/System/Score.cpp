#include "Score.h"

void Score::Consume(const std::vector<BattleEvent>& events)
{
	for (const BattleEvent& event : events)
	{
		//攻撃された側で見分ける//BattleRankと同じ見分け方
		if (!event.target) continue;
		//記録するのはプレイヤーに起きたことだけ
		if (event.target->GetCharacterType() != CharacterType::Player) continue;

		if (event.type == BattleEvent::Type::Hit)
		{
			//無敵などで受けなかったときは被弾に数えない
			if (event.result == HitResult::Ignored) continue;
			m_damageCount++;
		}
		else if (event.type == BattleEvent::Type::JustDodge)
		{
			m_justDodgeCount++;
		}
	}
}

void Score::Update(BattleRank::Rank currentRank)
{
	m_frame++;
	//ランクはD C B A S SSの順に並んでいるので、大きさで比べられる
	if (currentRank > m_maxRank)
	{
		m_maxRank = currentRank;
	}
}

ClearResult Score::MakeResult()const
{
	ClearResult result{};
	result.time = m_frame;
	result.maxComboRank = m_maxRank;
	result.damageCount = m_damageCount;
	result.justDodgeCount = m_justDodgeCount;
	return result;
}
