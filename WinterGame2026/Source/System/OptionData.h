#pragma once
#include <string>

//オプションで変えられる設定を持ち、ファイルに保存する
//音量はSoundManagerが持っているので、保存と読み込みのときだけやり取りする
class OptionData
{
public:
	static OptionData& Instance();

	//保存した設定を読み込む//ファイルがないときは初期値のまま
	void Load();
	//今の設定をファイルに書き出す
	void Save() const;

public:
	//カメラ感度の段階を設定する//1から最大まで
	void SetCameraLevel(int level);
	int GetCameraLevel() const { return m_cameraLevel; }
	int GetMaxCameraLevel() const { return m_maxCameraLevel; }
	//カメラの回る速さに掛ける倍率を返す
	float GetCameraRate() const;

	//ゲーム中に画面モードを切り替える//起動時はLoadで決まる
	void SetFullScreen(bool isFullScreen);
	bool IsFullScreen() const { return m_isFullScreen; }

private:
	OptionData() = default;
	~OptionData() = default;
	OptionData(const OptionData&) = delete;
	OptionData& operator=(const OptionData&) = delete;

	//ファイルの1行分を設定に入れる
	void ApplyValue(const std::string& key, int value);

	//カメラ感度の段階
	int m_cameraLevel = 5;
	//段階の最大値
	const int m_maxCameraLevel = 10;

	bool m_isFullScreen = false;
};
