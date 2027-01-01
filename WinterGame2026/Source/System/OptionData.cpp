#include "OptionData.h"
#include "DxLib.h"
#include <algorithm>
#include <exception>
#include <fstream>
#include "SoundManager.h"
#include "../Game/CameraSetting.h"

namespace
{
	const char* const kSavePath = "Save.csv";

	//保存するときの名前
	const char* const kKeyBgm = "bgm";
	const char* const kKeySe = "se";
	const char* const kKeyCamera = "camera";
	const char* const kKeyFullScreen = "fullscreen";

	//0にするとカメラが回せなくなるので1までにする
	constexpr int kMinCameraLevel = 1;
	//倍率が1になる段階
	constexpr float kBaseCameraLevel = 5.0f;
}

OptionData& OptionData::Instance()
{
	static OptionData instance;
	return instance;
}

void OptionData::Load()
{
	std::ifstream file(kSavePath);
	//初めて遊ぶときはまだファイルがない
	if (!file.is_open()) return;

	std::string line;
	while (std::getline(file, line))
	{
		const size_t comma = line.find(',');
		if (comma == std::string::npos) continue;

		//数字が読めない行は飛ばして、その項目は初期値のままにする
		try
		{
			ApplyValue(line.substr(0, comma), std::stoi(line.substr(comma + 1)));
		}
		catch (const std::exception&)
		{
			continue;
		}
	}
}

void OptionData::Save() const
{
	std::ofstream file(kSavePath);
	//書き込めない場所でもゲームは続けられるようにする
	if (!file.is_open()) return;

	const auto& sound = SoundManager::Instance();
	file << kKeyBgm << ',' << sound.GetBgmVolume() << '\n';
	file << kKeySe << ',' << sound.GetSeVolume() << '\n';
	file << kKeyCamera << ',' << m_cameraLevel << '\n';
	file << kKeyFullScreen << ',' << (m_isFullScreen ? 1 : 0) << '\n';
}

void OptionData::ApplyValue(const std::string& key, int value)
{
	if (key == kKeyBgm)
	{
		SoundManager::Instance().SetBgmVolume(value);
	}
	else if (key == kKeySe)
	{
		SoundManager::Instance().SetSeVolume(value);
	}
	else if (key == kKeyCamera)
	{
		SetCameraLevel(value);
	}
	else if (key == kKeyFullScreen)
	{
		m_isFullScreen = (value != 0);
	}
}

void OptionData::SetCameraLevel(int level)
{
	m_cameraLevel = std::clamp(level, kMinCameraLevel, m_maxCameraLevel);
}

float OptionData::GetCameraRate() const
{
	return static_cast<float>(m_cameraLevel) / kBaseCameraLevel;
}

void OptionData::SetFullScreen(bool isFullScreen)
{
	if (m_isFullScreen == isFullScreen) return;

	//後ろのシーンは止まっていてカメラを設定し直さないので、今の位置を覚えておく
	const VECTOR cameraPos = GetCameraPosition();
	const VECTOR cameraTarget = GetCameraTarget();

	ChangeWindowMode(!isFullScreen);
	//切り替えに失敗したときは元の画面に戻るので、実際の状態を見る
	m_isFullScreen = (GetWindowModeFlag() == FALSE);

	//切り替えで描画先とカメラが変わっても元に戻す
	SetDrawScreen(DX_SCREEN_BACK);
	CameraSetting::SetupProjection();
	SetCameraPositionAndTarget_UpVecY(cameraPos, cameraTarget);
}
