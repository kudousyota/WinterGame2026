#pragma once
#include <string>
#include "UIBase.h"

class BlinkTextUI : public UIBase
{
public:
	//出す文字と場所を決める//Initより前に呼ぶ
	//x,yは文字の中心//intervalは点滅の周期のフレーム数
	void Setup(int x, int y, const std::string& text, unsigned int color, int fontSize, int interval = 60);

	//点滅を最初から始める//最初は表示している状態
	void Init()override;
	void Update(Input& input)override;
	void Draw()override;

private:
	std::string m_text;
	unsigned int m_color = 0xffffff;
	int m_fontSize = 32;

	//点滅の周期
	int m_interval = 60;
	//点滅に使うフレーム数
	int m_frame = 0;
};
