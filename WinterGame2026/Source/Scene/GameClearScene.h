#pragma once
#include <string>
#include <vector>
#include "Scene.h"
#include "../System/ClearResult.h"
#include "../Game/Stage.h"
#include "../Game/EventCamera.h"
#include "../Game/Character/CharacterViewer.h"
#include "../UI/BlinkTextUI.h"

class GameClearScene : public Scene
{
public:
	//resultはクリアしたときの記録//コピーして持つ渡した側が消えても大丈夫
	GameClearScene(SceneController& controller, const ClearResult& result);

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//リザルトの1行//項目名と、画面に出す形にした値
	struct ResultRow
	{
		const char* label;
		std::string value;
	};

	//記録から画面に出す行を作る//値は変わらないのでInitで1回だけ作る
	void BuildResultRows();
	//文字の後ろの暗い板を描く
	void DrawPanel()const;
	//リザルトの行を描く
	void DrawResultRows()const;

private:
	//クリアしたときの記録//GameSceneは切り替えで消える参照ではなく値で持つ
	ClearResult m_result;
	//画面に出すリザルトの行
	std::vector<ResultRow> m_rows;

	//背景に映すステージ//見るだけなので当たり判定は作らない
	Stage m_stage;
	//勝利ポーズをとる
	CharacterViewer m_character;
	//遠くからプレイヤーへゆっくり寄るカメラ
	EventCamera m_camera;
	//点滅する案内文
	BlinkTextUI m_guide;
};
