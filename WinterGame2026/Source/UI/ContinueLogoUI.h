#pragma once
#include "UIBase.h"

class ContinueLogoUI : public UIBase
{
public:
	ContinueLogoUI() = default;
	~ContinueLogoUI();

	//ロゴの中心の場所を決める//Initより前に呼ぶ
	void Setup(int x, int y);

	void Init()override;
	void Update(Input& input)override;
	void Draw()override;

private:
	//ロゴの画像
	int m_handle = -1;
	//拡大縮小の波に使うフレーム数
	int m_frame = 0;
};
