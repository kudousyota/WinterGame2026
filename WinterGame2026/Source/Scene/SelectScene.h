#pragma once
#include "Scene.h"
#include "../UI/MenuCursorUI.h"

//タイトルの次の画面
//チュートリアルかステージを選んで始める
class SelectScene : public Scene
{
public:
	//選べる項目
	//戻ってきたときにカーソルを合わせるなど、外から項目を指定できるようにpublicに置く
	//表示名や説明などの中身はSelectScene.cppに書く
	enum class Item
	{
		Tutorial,
		Stage1,
		Stage2,
		Num,
	};

	SelectScene(SceneController& controller);
	~SelectScene();

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//上下の入力から動かす向きを出す
	int GetMoveDir()const;
	//カーソルを動かす//端まで来たら反対側へ回る
	void MoveCursor(int dir);
	//選んでいる項目で始める//ロック中なら揺らすだけ
	void Decide();
	//handlesのうちindex番目の写真を(x1,y1)～(x2,y2)に引き伸ばして描く//alphaは0～255//写真がなければ何もしない
	void DrawPhoto(const int* handles, int index, int alpha, int x1, int y1, int x2, int y2)const;
	//前の写真から今の写真へ重ねながら(x1,y1)～(x2,y2)に描く
	//handlesは右の写真ならm_photoHandles、背景ならm_backHandlesを渡す
	void DrawPhotoFade(const int* handles, int x1, int y1, int x2, int y2)const;

	//選んでいる項目の番号
	int m_cursor = 0;
	//カーソルを動かす前に選んでいた項目//写真を切り替えるときに前の写真から重ねる
	int m_prevCursor = 0;
	//写真の切り替えの残りフレーム数
	int m_fadeFrame = 0;
	//項目ごとの写真//読めなかったら-1
	int m_photoHandles[static_cast<int>(Item::Num)] = {};
	//背景用にぼかした写真//右の写真と同じ絵だとくどいので、ぼかして別に持つ
	int m_backHandles[static_cast<int>(Item::Num)] = {};
	//ロック中の項目を決定したときに揺らす残りフレーム数
	int m_shakeFrame = 0;
	//選んでいる項目を指す矢印
	MenuCursorUI m_cursorUI;
};
