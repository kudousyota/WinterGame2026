#pragma once
#include <array>
#include <vector>

enum class SoundType
{
	//BGM
	//一旦使いそうなやつを洗い出す
	BgmTitle,
	BgmSelect,
	BgmGame,
	BgmBoss,
	BgmClear,
	BgmGameOver,
	//SE
	Ok,
	Cursor,
	Pause,
	Dodge,
	JustDodge,
	WitchTimeStart,
	WitchTimeEnd,
	Hit,
	StrongHit,
	NoHit,
	Swing,
	GateOpen,
	TaskClear,
	Dead,
	Breath,
	Shout,
	Landing,
	WickedWeave,
	WickedWeaveHit,
	Max

};

class SoundManager
{
public:
	static SoundManager& Instance();
	void Load();
	void Terminate();

	void PlaySE(SoundType type);
	void PlayBGM(SoundType type, bool isLoop = true);
	void StopBGM();

public:
	//BGMの段階を設定する//0から最大まで
	void SetBgmVolume(int volume);
	//SEの段階を設定する//0から最大まで
	void SetSeVolume(int volume);
	//今の段階を返す//オプション画面でバーを描くのに使う
	int GetBgmVolume() const;
	int GetSeVolume() const;
	//段階の最大値を返す//バーの目盛りの数に使う
	int GetMaxVolume() const;

private:
	SoundManager() = default;
	~SoundManager() = default;
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;

	//音1つ分の実際の音量を返す
	int CalcVolume(int index) const;
	//全部のハンドルに音量をかけ直す
	void ApplyVolume();

	//同じ音を重ねて鳴らすために複製したハンドルを持つ
	struct Sound
	{
		std::vector<int> handles;
		//次に鳴らすハンドルの番号
		int next = 0;
	};

	//ボリューム
	int m_bgmVolume = 10;
	int m_seVolume = 10;
	//段階の最大値
	const int m_maxVolume = 10;

	std::array<Sound, static_cast<int>(SoundType::Max)> m_sounds;
	//鳴っていないときはMax
	SoundType m_currentBgm = SoundType::Max;

};

