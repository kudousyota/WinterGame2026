#include "BlinkTextUI.h"
#include "../Common/FontManager.h"
#include "../Color.h"

void BlinkTextUI::Setup(int x, int y, const std::string& text, unsigned int color, int fontSize, int interval)
{
	m_x = x;
	m_y = y;
	m_text = text;
	m_color = color;
	m_fontSize = fontSize;
	m_interval = interval;
}

void BlinkTextUI::Init()
{
	m_frame = 0;
	m_isVisible = true;
}

void BlinkTextUI::Update(Input& input)
{
	m_frame++;
}

void BlinkTextUI::Draw()
{
	if (!m_isVisible) return;
	//周期の後半は描かない
	if (m_frame % m_interval >= m_interval / 2) return;

	FontManager::Instance().DrawCenteredText(m_x, m_y, m_text, m_color, m_fontSize, Color::kBlack);
}
