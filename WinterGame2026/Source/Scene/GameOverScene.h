#pragma once
#include "Scene.h"
#include "../UI/BlinkTextUI.h"
#include "../UI/ContinueLogoUI.h"

class GameOverScene : public Scene
{
public:
	GameOverScene(SceneController& controller);
	~GameOverScene();

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//脈を打つ見出しのロゴ
	ContinueLogoUI m_logo;
	//点滅する案内文
	BlinkTextUI m_guide;
};
