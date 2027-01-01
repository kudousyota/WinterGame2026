#pragma once
#include "Scene.h"
#include "../UI/MenuCursorUI.h"

//音量とカメラ感度と画面モードを変える画面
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
		Camera,
		Screen,
		Back,
		Num,
	};

	//上下の入力から動かす向きを出す
	int GetMoveDir() const;
	//左右の入力から値を変える向きを出す
	int GetChangeDir() const;
	//カーソルを動かす//端まで来たら反対側へ回る
	void MoveCursor(int dir);
	//選んでいる項目の値を変える
	void ChangeValue(int dir);
	//設定を保存して閉じて下のシーンに戻る
	void Close();

	//項目の右側に今の値を描く
	void DrawValue(Item item, int y, bool isSelected) const;
	//段階を目盛りで描く//左端の位置と今の段階と最大の段階を渡す
	void DrawLevelBar(int left, int centerY, int level, int maxLevel, bool isSelected) const;

	//選んでいる項目の番号
	int m_cursor = 0;
	//選んでいる項目を指す矢印
	MenuCursorUI m_cursorUI;
};
