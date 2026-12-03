#pragma once
#include <optional>
#include "../../Math/Vector3.h"
#include <string>
#include "../../System/Animation.h"

class CharacterViewer
{
public:
	CharacterViewer();
	~CharacterViewer();

	//コピー禁止
	CharacterViewer(const CharacterViewer&) = delete;
	CharacterViewer& operator=(const CharacterViewer&) = delete;
	
	//渡したハンドルはこのクラスが解放するから他で解放しないこと
	void Init(const int modelhandle, const std::string& animname,const Vector3&pos,const Vector3& scale);
	void Update();
	void Draw();

	void ChangeAnimation(const std::string& name,bool loop = true);
	void SetPosition(const Vector3& pos) { m_pos = pos; }
	void SetRotation(float angley) { m_angleY = angley; }
	void SetScale(const Vector3& scale) { m_scale = scale; }

	//直線的な動きをする
	void StartLinearMove(const Vector3& startPos,const Vector3& endPos,float speed,float angle,bool faceDirection = false,std::optional<Vector3>faceTarget = std::nullopt);
	bool IsMoveFinished()const { return m_isMoveFinished; }
private:
	void UpdateLinearMove();
private:
	int m_modelHandle = -1;
	Vector3 m_pos = Vector3(0.0f,0.0f,0.0f);
	float m_angleY = 0.0f;
	Animation m_animation;
	Vector3 m_scale = Vector3(1.0f,1.0f,1.0f);

	//直線的な移動用
	bool m_isMoving = false;
	bool m_isMoveFinished = false;
	Vector3 m_moveStartPos = Vector3(0.0f,0.0f,0.0f);
	Vector3 m_moveEndPos = Vector3(0.0f,0.0f,0.0f);
	float m_moveSpeed = 0.0f;
};

