#pragma once
#include "Scene.h"
#include "../System/ClearResult.h"
#include "../Game/Stage.h"
#include "../Game/EventCamera.h"
#include "../Game/Character/CharacterViewer.h"

class GameClearScene : public Scene
{
public:
	//resultはクリアしたときの記録//コピーして持つので、渡した側が消えても大丈夫
	GameClearScene(SceneController& controller, const ClearResult& result);

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//案内文の点滅に使うフレーム数
	int m_frameCount = 0;
	//クリアしたときの記録//GameSceneは切り替えで消えるので、参照ではなく値で持つ
	ClearResult m_result;

	//背景に映すステージ//見るだけなので当たり判定は作らない
	Stage m_stage;
	//勝利ポーズをとるARISSA
	CharacterViewer m_character;
	//遠くからARISSAへゆっくり寄るカメラ
	EventCamera m_camera;
};
