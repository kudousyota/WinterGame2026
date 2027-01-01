#include "Model.h"
#include <DxLib.h>
//ベースモデルを一括でロードする
//起動時に一度だけ呼び出して作成して利用する
void Model::PreloadAll()
{
	m_playerBaseHandle = MV1LoadModel("Data/Model/Player.mv1");
	m_alienBaseHandle = MV1LoadModel("Data/Model/Alien.mv1");
	m_warrokBaseHandle = MV1LoadModel("Data/Model/Warrok.mv1");
	m_goblinBaseHandle = MV1LoadModel("Data/Model/Goblin.mv1");
	m_gateBaseHandle = MV1LoadModel("Data/Model/Gate.mv1");
	m_pillarBaseHandle = MV1LoadModel("Data/Model/Pillar.mv1");
	m_pillarCollBaseHandle = MV1LoadModel("Data/Model/Pillar_Coll.mv1");

	//ステージと同じように環境光の色をマテリアルの色に合わせる//合わせないと影の面が真っ黒になる
	const int materialNum = MV1GetMaterialNum(m_pillarBaseHandle);
	for (int i = 0; i < materialNum; i++)
	{
		MV1SetMaterialAmbColor(m_pillarBaseHandle, i, MV1GetMaterialDifColor(m_pillarBaseHandle, i));
	}
}
//ロードしたベースモデルを解放する
//ゲーム終了時に呼び出す
void Model::ReleseAll()
{
	if (m_playerBaseHandle != -1)MV1DeleteModel(m_playerBaseHandle);
	if (m_alienBaseHandle != -1)MV1DeleteModel(m_alienBaseHandle);
	if (m_warrokBaseHandle != -1)MV1DeleteModel(m_warrokBaseHandle);
	if (m_goblinBaseHandle != -1)MV1DeleteModel(m_goblinBaseHandle);
	if (m_gateBaseHandle != -1)MV1DeleteModel(m_gateBaseHandle);
	if (m_pillarBaseHandle != -1)MV1DeleteModel(m_pillarBaseHandle);
	if (m_pillarCollBaseHandle != -1)MV1DeleteModel(m_pillarCollBaseHandle);
}
