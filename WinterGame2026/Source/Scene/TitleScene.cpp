#include "TitleScene.h"
#include "DxLib.h"
#include "SceneController.h"
#include "SelectScene.h"
#include "../System/Input.h"
#include "../System/SoundManager.h"
#include "../Common/FontManager.h"
#include "../Common/Model.h"
#include "../System/Application.h"
#include "../Color.h"

namespace
{
	//タイトルロゴの画像
	const char* const kLogoImagePath = "Data/Image/title_logo_kudonetta2.png";
	//タイトルロゴの大きさ//キャラを右に立たせるので、左上に小さめに置く
	constexpr double kLogoScale = 0.4;
	//タイトルロゴの中心
	constexpr int kTitlePosX = 380;
	constexpr int kTitlePosY = 170;

	//メニューの文字//ロゴの下に縦に並べる
	constexpr int kMenuPosX = 380;
	constexpr int kMenuStartY = 420;
	constexpr int kMenuSpacing = 70;
	constexpr int kMenuFontSize = 40;

	//選んでいる項目の拡大率
	constexpr float kSelectedScale = 1.2f;

	//背景のカメラ//画角と映る距離は本編のCameraと同じにする
	constexpr float kFov = DX_PI_F / 3.0f;
	constexpr float kNear = 20.0f;
	constexpr float kFar = 20000.0f;

	//メニュー1項目ぶんの演出
	struct MenuPose
	{
		//メニューに出す名前
		const char* label = nullptr;
		//その項目を選んでいる間に流すアニメーション名
		const char* animName = nullptr;
		//その項目を選んだときのカメラの行き先と寄る速さ
		EventShot shot;
	};
	//メニューの項目数//Menuから出すので、項目を増やしても書き換えなくてよい
	constexpr int kMenuNum = static_cast<int>(TitleScene::Menu::Num);

	//カメラが1フレームで残りの何割寄るか
	constexpr float kCameraFollowRate = 0.1f;

	//見る点をキャラの左にずらして、キャラが画面の右寄りメニューが左に来るようにする
	const MenuPose kMenuPoses[kMenuNum] =
	{
		//はじめる
		{ "はじめる", "Player|Title_Start",{ { Vector3(-130.0f, 150.0f, 5100.0f), Vector3(-130.0f, 125.0f, 5400.0f) }, kCameraFollowRate } },
		//オプション
		{ "オプション", "Player|Title_Option",{ { Vector3(218.0f, 150.0f, 5089.0f), Vector3(-123.0f, 120.0f, 5314.0f) }, kCameraFollowRate } },
		//ゲーム終了
		{ "ゲーム終了", "Player|Title_Exit",{ { Vector3(-190.0f, 170.0f, 4920.0f), Vector3(-190.0f, 115.0f, 5400.0f) }, kCameraFollowRate } },
	};
	//モデルを立たせる位置
	const VECTOR kModelPos = VGet(0.0f, 0.0f, 5400.0f);

	//モデルの向き
	constexpr float kModelAngle = 0.0f;
}

TitleScene::TitleScene(SceneController& controller) :
	Scene(controller)
{
}

TitleScene::~TitleScene()
{
	DeleteGraph(m_logoHandle);
	MV1DeleteModel(m_modelHandle);
}

void TitleScene::Init()
{
	m_logoHandle = LoadGraph(kLogoImagePath);
	m_cursorUI.Init();

	//タイトルでは当たり判定を使わない
	m_stage.Init(Stage::Type::Temple, false);

	//プレイヤーのモデルを作って立たせる//動かないので位置と向きはここで1回だけ決める
	m_modelHandle = Model::Instance().CreatPlayerModel();
	MV1SetPosition(m_modelHandle, kModelPos);
	MV1SetRotationXYZ(m_modelHandle, VGet(0.0f, kModelAngle, 0.0f));

	//最初はメニューの先頭を選んでいるので、そのポーズから始める
	m_selectIndex = 0;
	const MenuPose& pose = kMenuPoses[m_selectIndex];
	m_anim.Init(m_modelHandle, pose.animName, true);

	//最初から行き先にいる状態で始めて、開いた瞬間に画面が動かないようにする
	m_camera.Start(pose.shot.pose, pose.shot);

	//本編ではCamera::Initがやっていることをここでする
	SetupCamera_Perspective(kFov);
	SetCameraNearFar(kNear, kFar);
	SetCameraPositionAndTarget_UpVecY(pose.shot.pose.pos, pose.shot.pose.target);
	//ライトはカメラの向きから当てる//当てないと神殿の正面が暗くなる
	SetLightDirection(VNorm(VSub(pose.shot.pose.target, pose.shot.pose.pos)));

	SoundManager::Instance().PlayBGM(SoundType::BgmTitle);
}

void TitleScene::Update()
{
	auto& input = Input::Instance();
	m_cursorUI.Update(input);

	//選んでいる項目のポーズを進める
	m_anim.Update();

	//カメラを今のショットへ寄せて反映する//反映はDrawではなくここでする
	m_camera.Update();
	const CameraPose& camPose = m_camera.GetPose();
	SetCameraPositionAndTarget_UpVecY(camPose.pos, camPose.target);

	//決定を先に見る//画面で見ていた項目が選ばれるようにする
	if (input.IsTriggered("ok"))
	{
		Decide();
		return;
	}

	MoveCursor(GetMoveDir());
}

int TitleScene::GetMoveDir() const
{
	auto& input = Input::Instance();
	//上下を同時に押したら打ち消しあって動かない
	int dir = 0;
	if (input.IsTriggered("down")) dir++;
	if (input.IsTriggered("up")) dir--;
	return dir;
}

void TitleScene::MoveCursor(int dir)
{
	if (dir == 0) return;
	//項目の数を足してからあまりを取って上下をつなげる
	m_selectIndex = (m_selectIndex + dir + kMenuNum) % kMenuNum;
	SoundManager::Instance().PlaySE(SoundType::Cursor);

	//新しい項目のポーズへクロスフェードしてカメラはそのショットへ寄せ始める
	const MenuPose& pose = kMenuPoses[m_selectIndex];
	m_anim.ChangeAnim(pose.animName, true);
	m_camera.SetShot(pose.shot);
}

void TitleScene::Decide()
{
	SoundManager::Instance().PlaySE(SoundType::Ok);

	switch (static_cast<Menu>(m_selectIndex))
	{
	case Menu::Start:
		m_controller.ChangeScene(std::make_shared<SelectScene>(m_controller));
		break;
	case Menu::Option:
		//オプション画面はまだない今は音だけ鳴らす
		break;
	case Menu::Exit:
		Application::GetInstance().RequestExit();
		break;
	default:
		break;
	}
}

void TitleScene::Draw()
{
	auto& font = FontManager::Instance();

	//ステージは一番奥なので最初に描く
	m_stage.Draw();
	//キャラはロゴより先に描いて、ロゴが手前に出るようにする
	MV1DrawModel(m_modelHandle);

	//タイトルロゴ
	//縮めて描くので、ガタガタにならないようになめらかに描く
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	DrawRotaGraph(kTitlePosX, kTitlePosY, kLogoScale, 0.0, m_logoHandle, true);
	SetDrawMode(DX_DRAWMODE_NEAREST);

	//メニュー
	for (int i = 0; i < kMenuNum; i++)
	{
		const int y = kMenuStartY + i * kMenuSpacing;
		const char* label = kMenuPoses[i].label;
		if (i != m_selectIndex)
		{
			font.DrawCenteredText(kMenuPosX, y, label, Color::kWhite, kMenuFontSize, Color::kBlack);
			continue;
		}
		//選んでいる項目は大きくして色を変え、左に矢印を付ける
		font.DrawCenteredExtendText(kMenuPosX, y, label, Color::kPurple, kMenuFontSize, Color::kBlack, kSelectedScale);
		m_cursorUI.SetItemPos(kMenuPosX, y);
		m_cursorUI.Draw();
	}
}
