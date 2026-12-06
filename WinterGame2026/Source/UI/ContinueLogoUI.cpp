#include "ContinueLogoUI.h"
#include "DxLib.h"
#include <cmath>

namespace
{
	//ロゴの画像//元の画像は1280x720で、まわりは透明
	const char* const kImagePath = "Data/Image/Continue.png";
	//基準の大きさ
	constexpr double kBaseScale = 0.6;
	//基準からどれだけ大きく小さくするか//0.05なら基準の前後5%
	constexpr double kPulseAmplitude = 0.05;
	//1フレームで進む波の角度//0.05なら約2秒で1往復
	constexpr double kPulseSpeed = 0.05;
}

ContinueLogoUI::~ContinueLogoUI()
{
	//シーンが終わるときに画像を手放す
	DeleteGraph(m_handle);
}

void ContinueLogoUI::Setup(int x, int y)
{
	m_x = x;
	m_y = y;
}

void ContinueLogoUI::Init()
{
	m_handle = LoadGraph(kImagePath);
	m_frame = 0;
	m_isVisible = true;
}

void ContinueLogoUI::Update(Input& input)
{
	m_frame++;
}

void ContinueLogoUI::Draw()
{
	if (!m_isVisible) return;

	//sinは-1から1をなめらかに行き来するので、基準の大きさを中心に膨らんだり縮んだりする
	const double scale = kBaseScale + std::sin(m_frame * kPulseSpeed) * kPulseAmplitude;

	//縮めたときに縁がガタガタにならないように、なめらかに描く
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	//DrawRotaGraphは画像の中心を基準に拡大するので、ロゴがその場で脈を打つ
	DrawRotaGraph(m_x, m_y, scale, 0.0, m_handle, true);
	SetDrawMode(DX_DRAWMODE_NEAREST);
}
