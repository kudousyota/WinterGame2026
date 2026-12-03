#include "GameClearScene.h"
#include <cstdio>
#include <string>
#include "DxLib.h"
#include "SceneController.h"
#include "TitleScene.h"
#include "../System/Input.h"
#include "../System/SoundManager.h"
#include "../Common/FontManager.h"
#include "../Common/Model.h"
#include "../Game.h"
#include "../Color.h"

namespace
{
	//見出しの文字の大きさ
	constexpr int kTitleFontSize = 80;
	//案内文の文字の大きさ
	constexpr int kGuideFontSize = 32;
	//文字はARISSAと重ならないよう画面の右半分に置く
	//右半分の真ん中//見出しと案内文はここを中心にする
	constexpr int kTextCenterX = 960;
	//見出しの中心の高さ//下にリザルトを並べるので上に寄せる
	constexpr int kTitlePosY = 150;
	//案内文の中心の高さ//リザルトの下に置く
	constexpr int kGuidePosY = 620;

	//文字の後ろに敷く暗い板//背景の神殿が明るくても文字が読めるようにする
	constexpr int kPanelLeft = 700;
	constexpr int kPanelTop = 80;
	constexpr int kPanelRight = 1220;
	constexpr int kPanelBottom = 670;
	//板の濃さ//0で透明、255で真っ黒
	constexpr int kPanelAlpha = 140;

	//背景のカメラ//画角と映る距離は本編のCameraと同じにする
	constexpr float kFov = DX_PI_F / 3.0f;
	constexpr float kNear = 20.0f;
	constexpr float kFar = 20000.0f;

	//ARISSAを立たせる位置//タイトルと同じ神殿の床の上
	const Vector3 kCharacterPos = Vector3(0.0f, 0.0f, 5400.0f);
	//ARISSAの大きさ//モデルの元の大きさのまま
	const Vector3 kCharacterScale = Vector3(1.0f, 1.0f, 1.0f);
	//勝利ポーズのアニメーション//勝利のモーションを用意するまではタイトルのポーズで代わりにする
	const char* const kVictoryAnimName = "Player|Title_Start";

	//カメラが始まる位置//斜め上の少し遠いところから
	const CameraPose kCameraStartPose = { Vector3(260.0f, 220.0f, 4900.0f), Vector3(150.0f, 120.0f, 5400.0f) };
	//カメラが最後に止まる位置
	//見る点をキャラの右にずらして、キャラが画面の左寄り、文字が右に来るようにする
	const EventShot kCameraEndShot = { { Vector3(180.0f, 135.0f, 5090.0f), Vector3(150.0f, 115.0f, 5400.0f) }, 0.02f };
	//案内文の点滅の周期
	constexpr int kBlinkInterval = 60;

	//1秒のフレーム数//クリアタイムをフレーム数から分と秒に直すのに使う
	constexpr int kFps = 60;
	//1分の秒数
	constexpr int kSecondsPerMinute = 60;

	//リザルトの文字の大きさ//FontManagerが用意している大きさから選ぶ
	constexpr int kResultFontSize = 40;
	//リザルトの1行目の中心の高さ
	constexpr int kResultStartY = 280;
	//リザルトの行の間隔
	constexpr int kResultSpacing = 70;
	//項目名の左端
	constexpr int kLabelPosX = 740;
	//値の左端//項目名と縦をそろえるため、どちらも左寄せで描く
	constexpr int kValuePosX = 1030;

	//ランクごとに出す文字//D C B A S SSの順
	//RankUI.cppと同じ表//後でBattleRankにまとめる
	constexpr const char* kRankTexts[] = { "D", "C", "B", "A", "S", "SS" };

	//フレーム数を「分:秒」の文字にする
	std::string FormatTime(int frame)
	{
		const int totalSeconds = frame / kFps;
		const int minutes = totalSeconds / kSecondsPerMinute;
		const int seconds = totalSeconds % kSecondsPerMinute;
		//1桁でも0を付けて2桁にする//例 3分5秒なら03:05
		char buf[16];
		snprintf(buf, sizeof(buf), "%02d:%02d", minutes, seconds);
		return buf;
	}
}

GameClearScene::GameClearScene(SceneController& controller, const ClearResult& result) :
	Scene(controller),
	m_result(result)
{
}

void GameClearScene::Init()
{
	m_frameCount = 0;

	//クリア画面では当たり判定を使わない
	m_stage.Init(Stage::Type::Temple, false);

	//ARISSAを立たせる//モデルはCharacterViewerが消すので、ここでは消さない
	m_character.Init(Model::Instance().CreatPlayerModel(), kVictoryAnimName, kCharacterPos, kCharacterScale);

	//遠くから始めて、最後のショットへゆっくり寄せる
	m_camera.Start(kCameraStartPose, kCameraEndShot);

	//本編ではCamera::Initがやっていることをここでする
	SetupCamera_Perspective(kFov);
	SetCameraNearFar(kNear, kFar);
	SetCameraPositionAndTarget_UpVecY(kCameraStartPose.pos.ToDxLibVector(), kCameraStartPose.target.ToDxLibVector());
	//ライトは最後のショットの向きから当てる//寄っていく途中で明るさが変わらないようにここで1回だけ決める
	const CameraPose& endPose = kCameraEndShot.pose;
	SetLightDirection((endPose.target - endPose.pos).Normalize().ToDxLibVector());

	SoundManager::Instance().PlayBGM(SoundType::BgmClear);
}

void GameClearScene::Update()
{
	m_frameCount++;

	//ポーズを進める
	m_character.Update();

	//カメラを最後のショットへ寄せて反映する//反映はDrawではなくここでする
	m_camera.Update();
	const CameraPose& camPose = m_camera.GetPose();
	SetCameraPositionAndTarget_UpVecY(camPose.pos.ToDxLibVector(), camPose.target.ToDxLibVector());

	if (Input::Instance().IsTriggered("ok"))
	{
		SoundManager::Instance().PlaySE(SoundType::Ok);
		m_controller.ChangeScene(std::make_shared<TitleScene>(m_controller));
	}
}

void GameClearScene::Draw()
{
	auto& font = FontManager::Instance();

	//ステージは一番奥なので最初に描く
	m_stage.Draw();
	m_character.Draw();

	//文字の後ろの暗い板//半透明にして背景を少し見せる
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kPanelAlpha);
	DrawBox(kPanelLeft, kPanelTop, kPanelRight, kPanelBottom, Color::kBlack, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	//見出し
	font.DrawCenteredText(kTextCenterX, kTitlePosY, "GAME CLEAR", Color::kGold, kTitleFontSize, Color::kBlack);

	//リザルト//項目名と値を同じ順番で並べる
	const char* labels[] =
	{
		"CLEAR TIME",
		"MAX RANK",
		"DAMAGE",
		"JUST DODGE",
	};
	const std::string values[] =
	{
		FormatTime(m_result.time),
		kRankTexts[static_cast<int>(m_result.maxComboRank)],
		std::to_string(m_result.damageCount),
		std::to_string(m_result.justDodgeCount),
	};
	for (int i = 0; i < static_cast<int>(std::size(labels)); i++)
	{
		const int y = kResultStartY + i * kResultSpacing;
		font.DrawLeftText(kLabelPosX, y, labels[i], Color::kWhite, kResultFontSize, Color::kBlack);
		font.DrawLeftText(kValuePosX, y, values[i], Color::kGold, kResultFontSize, Color::kBlack);
	}

	//案内文(周期の前半だけ表示して点滅させる)
	if (m_frameCount % kBlinkInterval < kBlinkInterval / 2)
	{
		font.DrawCenteredText(kTextCenterX, kGuidePosY, "PRESS ENTER TO TITLE", Color::kWhite, kGuideFontSize, Color::kBlack);
	}
}
