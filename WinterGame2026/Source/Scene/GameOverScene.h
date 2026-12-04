#pragma once
#include "Scene.h"
#include "../UI/BlinkTextUI.h"

class GameOverScene : public Scene
{
public:
	GameOverScene(SceneController& controller);

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//点滅する案内文
	BlinkTextUI m_guide;
};
