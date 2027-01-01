#pragma once
#include "DxLib.h"

//ゲーム内で使用する各種3Dモデルのベースを管理するシングルトン
//起動時にベースモデルを一度読み込み以後は複製を返すことで複数インスタンスを生成する
//複製数が増えるとメモリを消費するため必要な時のみ複製を行うこと
class Model
{
public:
	// シングルトン取得
	static Model& Instance()
	{
		static Model instance;
		return instance;
	}

	//起動時に一括でベースモデルをロードする
	void PreloadAll();

	//ベースモデルから複製を作成して返す
	//呼び出し側は複製したモデルの破棄を行う
	int CreatPlayerModel() const { return MV1DuplicateModel(m_playerBaseHandle); }
	int CreatAlienModel() const { return MV1DuplicateModel(m_alienBaseHandle); }
	int CreatWarrokModel() const { return MV1DuplicateModel(m_warrokBaseHandle); }
	int CreatGoblinModel() const { return MV1DuplicateModel(m_goblinBaseHandle); }
	int CreateGateModel() const { return MV1DuplicateModel(m_gateBaseHandle); }
	int CreatePillarModel() const { return MV1DuplicateModel(m_pillarBaseHandle); }
	//柱の当たり判定用のモデル//描画しない
	int CreatePillarCollModel() const { return MV1DuplicateModel(m_pillarCollBaseHandle); }
	//ベースモデルをすべて解放する
	void ReleseAll();

private:
	int m_playerBaseHandle = -1;
	int m_alienBaseHandle = -1;
	int m_warrokBaseHandle = -1;
	int m_goblinBaseHandle = -1;
	int m_gateBaseHandle = -1;
	int m_pillarBaseHandle = -1;
	int m_pillarCollBaseHandle = -1;
};

