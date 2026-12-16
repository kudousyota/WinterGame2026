#pragma once
#include "Scene.h"
#include "../UI/ContinueLogoUI.h"
#include "../UI/MenuCursorUI.h"
#include <vector>

class GameOverScene : public Scene
{
public:
	//canContinueがtrueならボスの前から始める項目を出す//ボス戦で負けたときだけtrue
	GameOverScene(SceneController& controller, bool canContinue);
	~GameOverScene();

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//選んだときに何をするか
	enum class Action
	{
		//ボスの前から始める
		Continue,
		//最初から始める
		Retry,
		//タイトルに戻る
		Title,
	};
	//項目
	struct Item
	{
		//表示名
		const char* name;
		//選んだときに何をするか
		Action action;
	};

	//上下の入力から動かす向きを出す
	int GetMoveDir()const;
	//カーソルを動かす//端まで来たら反対側へ回る
	void MoveCursor(int dir);
	//選んでいる項目のActionを行う
	void Decide();

	//脈を打つ見出しのロゴ
	ContinueLogoUI m_logo;

	//並べる項目
	std::vector<Item> m_items;
	//選んでいる項目の番号
	int m_cursor = 0;
	//選んでいる項目を指す矢印
	MenuCursorUI m_cursorUI;

	//深海の背景//文字より奥に描く
	int m_abyssHandle = -1;
	//前のシーンから続く花びら//文字より手前に描く
	int m_petalHandle = -1;
};
