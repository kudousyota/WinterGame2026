#pragma once
#include "Scene.h"
#include "../Game/Stage.h"
#include "../Game/EventCamera.h"
#include "../System/Animation.h"
#include "../UI/MenuCursorUI.h"

class TitleScene : public Scene
{
public:
	//選べる項目//表示名やポーズ、カメラなどの中身はTitleScene.cppに書く
	//cppの無名namespaceにある表から項目の数を使うので、publicに置く
	enum class Menu
	{
		Start,
		Option,
		Exit,
		Num,
	};

	TitleScene(SceneController& controller);
	~TitleScene() override;

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//上下の入力から動かす向きを返す//下が+1、上が-1、どちらもなければ0
	int GetMoveDir()const;
	//カーソルを動かして、ポーズとカメラを新しい項目に切り替える
	void MoveCursor(int dir);
	//選んでいる項目を決定する
	void Decide();

	//タイトルロゴの画像
	int m_logoHandle = -1;
	//背景に映すステージ//見るだけなので当たり判定は作らない
	Stage m_stage;
	//タイトルに立たせるプレイヤーのモデル
	int m_modelHandle = -1;
	//モデルのアニメーション
	Animation m_anim;
	//項目ごとのショットへ寄せるカメラ//どこを映すかはこのシーンが決める
	EventCamera m_camera;
	//今選んでいるメニューの番号//0がはじめる、1がオプション、2がゲーム終了
	int m_selectIndex = 0;
	//選んでいる項目の左に出す矢印
	MenuCursorUI m_cursorUI;
};
