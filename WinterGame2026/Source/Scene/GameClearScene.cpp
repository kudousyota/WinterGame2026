#include "GameClearScene.h"
#include <cstdio>
#include "DxLib.h"
#include "SceneController.h"
#include "TitleScene.h"
#include "../System/Input.h"
#include "../System/SoundManager.h"
#include "../System/BattleRank.h"
#include "../Common/FontManager.h"
#include "../Common/Model.h"
#include "../Game/CameraSetting.h"
#include "../Game.h"
#include "../Color.h"

namespace
{
	//文字の後ろに敷く暗い板
	constexpr int kPanelLeft = 700;
	constexpr int kPanelTop = 80;
	constexpr int kPanelWidth = 520;
	constexpr int kPanelHeight = 590;
	constexpr int kPanelRight = kPanelLeft + kPanelWidth;
	constexpr int kPanelBottom = kPanelTop + kPanelHeight;
	//板の濃さ
	constexpr int kPanelAlpha = 140;

	//見出しと案内文は板の横の真ん中に置く
	constexpr int kTextCenterX = kPanelLeft + kPanelWidth / 2;

	//見出し//下にリザルトを並べるので上に寄せる
	constexpr int kTitleFontSize = 80;
	constexpr int kTitlePosY = kPanelTop + 70;

	//リザルト//FontManagerが用意している大きさから選ぶ
	constexpr int kResultFontSize = 40;
	//1行目の中心の高さと行の間隔
	constexpr int kResultStartY = kPanelTop + 200;
	constexpr int kResultSpacing = 70;
	//項目名と値の左端//縦をそろえるため、どちらも左寄せで描く
	constexpr int kLabelPosX = kPanelLeft + 40;
	constexpr int kValuePosX = kPanelLeft + 330;

	//案内文//リザルトの下に置く
	constexpr int kGuideFontSize = 32;
	constexpr int kGuidePosY = kPanelTop + 540;

	//プレイヤーを立たせる位置
	const Vector3 kCharacterPos = Vector3(0.0f, 0.0f, 5400.0f);
	//プレイヤーの大きさ//モデルの元の大きさのまま
	const Vector3 kCharacterScale = Vector3(1.0f, 1.0f, 1.0f);
	//勝利ポーズのアニメーション//勝利のモーションを用意するまではタイトルのポーズで代わりにする
	const char* const kVictoryAnimName = "Player|Victory";

	//カメラが始まる位置//斜め上の少し遠いところから
	const CameraPose kCameraStartPose = { Vector3(260.0f, 220.0f, 4900.0f), Vector3(150.0f, 120.0f, 5400.0f) };
	//カメラが最後に止まる位置
	//見る点をキャラの右にずらして、キャラが画面の左寄り、文字が右に来るようにする
	const EventShot kCameraEndShot = { { Vector3(180.0f, 135.0f, 5090.0f), Vector3(150.0f, 115.0f, 5400.0f) }, 0.02f };

	//1分の秒数
	constexpr int kSecondsPerMinute = 60;

	//フレーム数を分:秒の文字にする
	std::string FormatTime(int frame)
	{
		const int totalSeconds = frame / Game::kFps;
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
	BuildResultRows();
	m_guide.Setup(kTextCenterX, kGuidePosY, "PRESS ENTER TO TITLE", Color::kWhite, kGuideFontSize);
	m_guide.Init();

	//クリア画面では当たり判定を使わない
	m_stage.Init(Stage::Type::Temple, false);

	//ARISSAを立たせる//モデルはCharacterViewerが消すので、ここでは消さない
	m_character.Init(Model::Instance().CreatPlayerModel(), kVictoryAnimName, kCharacterPos, kCharacterScale);

	//遠くから始めて、最後のショットへゆっくり寄せる
	m_camera.Start(kCameraStartPose, kCameraEndShot);

	//画角と映る距離は本編のCameraと同じ設定を使う
	CameraSetting::SetupProjection();
	CameraSetting::ApplyPose(kCameraStartPose);
	//ライトは最後のショットの向きから当てる//寄っていく途中で明るさが変わらないようにここで1回だけ決める
	CameraSetting::SetLightFromPose(kCameraEndShot.pose);

	SoundManager::Instance().PlayBGM(SoundType::BgmClear);
}

void GameClearScene::BuildResultRows()
{
	m_rows =
	{
		{ "CLEAR TIME", FormatTime(m_result.time) },
		{ "MAX RANK",   BattleRank::ToText(m_result.maxComboRank) },
		{ "DAMAGE",     std::to_string(m_result.damageCount) },
		{ "JUST DODGE", std::to_string(m_result.justDodgeCount) },
	};
}

void GameClearScene::Update()
{
	auto& input = Input::Instance();

	//ポーズを進める
	m_character.Update();
	m_guide.Update(input);

	//カメラを進める
	m_camera.Update();
	CameraSetting::ApplyPose(m_camera.GetPose());

	if (input.IsTriggered("ok"))
	{
		SoundManager::Instance().PlaySE(SoundType::Ok);
		m_controller.ChangeScene(std::make_shared<TitleScene>(m_controller));
	}
}

void GameClearScene::Draw()
{
	//ステージは一番奥なので最初に描く
	m_stage.Draw();
	m_character.Draw();

	DrawPanel();

	//見出し
	FontManager::Instance().DrawCenteredText(kTextCenterX, kTitlePosY, "GAME CLEAR", Color::kGold, kTitleFontSize, Color::kBlack);

	DrawResultRows();

	//案内文
	m_guide.Draw();
}

void GameClearScene::DrawPanel()const
{
	//半透明にして背景を少し見せる
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kPanelAlpha);
	DrawBox(kPanelLeft, kPanelTop, kPanelRight, kPanelBottom, Color::kBlack, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void GameClearScene::DrawResultRows()const
{
	auto& font = FontManager::Instance();
	for (int i = 0; i < static_cast<int>(m_rows.size()); i++)
	{
		const int y = kResultStartY + i * kResultSpacing;
		font.DrawLeftText(kLabelPosX, y, m_rows[i].label, Color::kWhite, kResultFontSize, Color::kBlack);
		font.DrawLeftText(kValuePosX, y, m_rows[i].value, Color::kGold, kResultFontSize, Color::kBlack);
	}
}
