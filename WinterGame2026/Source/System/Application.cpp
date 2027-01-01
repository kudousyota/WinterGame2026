#include "Application.h"
#include "DxLib.h"
#include <cassert>
#include "../System/Input.h"
#include "../System/Timer.h"
#include "../Scene/TitleScene.h"
#include "../Scene/SceneController.h"
#include "../Game.h"
#include "../Common/Model.h"
#include "../Common/FontManager.h"
#include "../DataLoader/DataManager.h"
#include "../Effect/EffectManager.h"
#include "SoundManager.h"
#include "OptionData.h"
#include "EffekseerForDXLib.h"


Application::Application()
{

}

Application::~Application()
{
}

Application& Application::GetInstance()
{
	//staticなのでメモリの場所が一つで確定
	static Application instance;
	return instance;

}

bool Application::Init()
{
	//Log.txtを出力しない
	SetOutApplicationLogValidFlag(false);

	//保存した設定を読み込む//画面モードを決めるので一番先に行う
	OptionData::Instance().Load();

	//フルスクリーンは枠のないウィンドウを画面いっぱいに広げる//切り替えが速い
	SetFullScreenResolutionMode(DX_FSRESOLUTIONMODE_BORDERLESS_WINDOW);
	//ウィンドウモード設定
	ChangeWindowMode(!OptionData::Instance().IsFullScreen());
	//タイトル変更
	SetMainWindowText("KudoNetta2");
	//画面のサイズ変更
	SetGraphMode(Game::kScreenWidth, Game::kScreenHeight, Game::kColorBitNum);
	//フォントの読み込み
	//AddFontResourceEx("Constantia", FR_PRIVATE, NULL);

	//DirectX11をしようするための初期化
	//Effecseerを使用するには必ず設定する
	SetUseDirect3DVersion(DX_DIRECT3D_11);

	if (DxLib_Init() == -1)
	{
		return false;
	}

	//Effekseer使用の初期化
	//引数には画面に表示する最大パーティクルを設定する
	if (Effekseer_Init(8000) == -1)
	{
		return false;			//エラーが起きたら直ちに終了
	}

	//フルスクリーンウインドウの切り替えでリソースが消えるのを防ぐ
	SetChangeScreenModeGraphicsSystemResetFlag(false);

	//SetDrawScreenでカメラの設定が消えないようにする
	//(画面の歪みで描画先を切り替えるため。カメラはUpdateで設定している)
	SetUseSetDrawScreenSettingReset(false);
	//描画対象をバックバッファに変更
	SetDrawScreen(DX_SCREEN_BACK);
	//カリングの設定
	SetUseBackCulling(true);
	//モデルのロード
	Model::Instance().PreloadAll();
	//ステータスのロード
	DataManager::GetInstance().LoadData();
	//エフェクトのロード
	EffectManager::Instns().Init();
	//サウンドのロード
	SoundManager::Instance().Load();
	//フォントのロード
	FontManager::Instance().LoadFont();
	//黒
	SetBackgroundColor(0, 0, 0);

	return true;
}

void Application::Run()
{
	Input::Instance();
	SceneController controller;
	//タイトルから始める
	//切り替えは予約だから最初のUpdateでInitが呼ばれる
	controller.ChangeScene(std::make_shared<TitleScene>(controller));


	while (ProcessMessage() != -1 && !m_IsRequstendExit)
	{

		//このフレームの開始時間を取得
		LONGLONG start = GetNowHiPerformanceCount();

		ClearDrawScreen();
		//入力は毎フレーム読む
		//タイマーはゲームが進むときだけ進めたいので、シーンの中で更新する
		Input::Instance().Update(Timer::Instance().GetGameTime());

		controller.Update();
		controller.Draw();
		
		//escキーで終了
		if (CheckHitKey(KEY_INPUT_ESCAPE))
		{
			break;
		}
		ScreenFlip();

		//フレームレート６０に固定
		while (GetNowHiPerformanceCount() - start < 16667)
		{

		}
	}
}

void Application::Terminate()
{
	//オプションを開いたまま終了しても設定が残るようにする
	OptionData::Instance().Save();
	//サウンドの解放//DxLib_Endより前に行う
	SoundManager::Instance().Terminate();
	//フォントの解放
	FontManager::Instance().Destroy();
	//EffectManagerの終了処理を先に行う
	EffectManager::Instns().Terminate();
	//Effekseer 使用の終了処理
	Effkseer_End();
	//プリロードしたモデルを解放
	//Model::Instance().ReleseAll();
	DxLib_End();
}

void Application::RequestExit()
{
	m_IsRequstendExit = true;
}
