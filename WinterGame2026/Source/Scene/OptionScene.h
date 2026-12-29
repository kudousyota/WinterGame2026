#pragma once
#include "Scene.h"
#include "../UI/MenuCursorUI.h"

//音量を変える画面
//タイトルとポーズの上に積んで出す//閉じると下のシーンに戻る
class OptionScene : public Scene
{
public:
	OptionScene(SceneController& controller);

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//並べる項目//上から順
	enum class Item
	{
		Bgm,
		Se,
		Back,
		Num,
	};

	//上下の入力から動かす向きを出す
	int GetMoveDir() const;
	//左右の入力から値を変える向きを出す
	int GetChangeDir() const;
	//カーソルを動かす//端まで来たら反対側へ回る
	void MoveCursor(int dir);
	//選んでいる項目の音量を変える
	void ChangeVolume(int dir);
	//閉じて下のシーンに戻る
	void Close();

	//音量の段階を目盛りで描く//左端の位置と今の段階を渡す
	void DrawVolumeBar(int left, int centerY, int level, bool isSelected) const;

	//選んでいる項目の番号
	int m_cursor = 0;
	//選んでいる項目を指す矢印
	MenuCursorUI m_cursorUI;
};
