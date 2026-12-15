#include "Input.h"
#include "Dxlib.h"

namespace
{
	struct KeyConfHeader
	{
		//シグネチャ4バイト
		char signature[4];
		//バージョン番号4バイト
		float version;
		//データ数4バイト
		int dataNum;
		//12バイト
	};
	constexpr char kConfigfilename[] = "keyconf.kcnf";

	constexpr float kOn = 0.7f;
	constexpr float kOff = 0.3f;
	//トリガーを押したとみなす深さ(0～255)//半分くらい引いたら押した扱いにする
	constexpr unsigned char kTriggerOn = 128;
}

Input& Input::Instance()
{
	static Input input;
	return input;
}

void Input::InitializeInputTable()
{
	m_inputTable["ok"] = { { PeripheralType::keyboard,KEY_INPUT_RETURN},
					  { PeripheralType::pad1,PAD_INPUT_A } };	// PADのAボタン
	m_inputTable["cancel"] = { { PeripheralType::keyboard,KEY_INPUT_BACK},
						{ PeripheralType::pad1,PAD_INPUT_2 } };	// PADのBボタン
	//XboxコントローラーではPAD_INPUT_7がビュー、8がメニュー(≡)、9が左スティック押し込み、10が右スティック押し込み
	//PAD_INPUT_STARTは9番目と同じ値で、Xboxでは左スティック押し込みになるので使わない
	m_inputTable["pause"] ={ { PeripheralType::keyboard,KEY_INPUT_P},
					   { PeripheralType::pad1,PAD_INPUT_8 } };	// PADのメニュー(≡)ボタン

	m_inputTable["Punch"] = { { PeripheralType::keyboard,KEY_INPUT_Z},
						  { PeripheralType::pad1,PAD_INPUT_3 } };	// PADのXボタン
	m_inputTable["Kick"] = {{PeripheralType::keyboard,KEY_INPUT_X},
							{ PeripheralType::pad1,PAD_INPUT_4 } };	// PADのYボタン

	m_inputTable["Jump"] = { { PeripheralType::keyboard,KEY_INPUT_LSHIFT},
						  { PeripheralType::pad1,PAD_INPUT_A } };	// PADのAボタン
	m_inputTable["Dodge"] = { { PeripheralType::keyboard,KEY_INPUT_C},
						{ PeripheralType::pad1,PAD_INPUT_2 } };	// PADのBボタン

	m_inputTable["up"] = { { PeripheralType::keyboard,KEY_INPUT_UP},
						{ PeripheralType::pad1,PAD_INPUT_UP } };
	m_inputTable["down"] = { { PeripheralType::keyboard,KEY_INPUT_DOWN},
						  { PeripheralType::pad1,PAD_INPUT_DOWN } };
	m_inputTable["left"] = { { PeripheralType::keyboard,KEY_INPUT_LEFT},
						  { PeripheralType::pad1,PAD_INPUT_LEFT } };
	m_inputTable["right"] = { { PeripheralType::keyboard,KEY_INPUT_RIGHT},
						  { PeripheralType::pad1,PAD_INPUT_RIGHT } };
	m_inputTable["target"] = { { PeripheralType::keyboard,KEY_INPUT_SPACE},
							{ PeripheralType::pad1,PAD_INPUT_5 } };	// PADのLBボタン
	//ロックオン対象の切り替え
	m_inputTable["targetRight"] = { {PeripheralType::keyboard,KEY_INPUT_E} };
	m_inputTable["targetLeft"] = { {PeripheralType::keyboard,KEY_INPUT_Q} };
	//チュートリアルのステップを飛ばす(TutorialSceneが長押しを数える)
	//キーボードはN、パッドはLTとRTの同時押し
	//トリガーはボタンのビットにないのでUpdateでXInputから読んで足す
	//ほかの操作に使っていない組み合わせにして、うっかり飛ばさないようにする
	m_inputTable["skip"] = { { PeripheralType::keyboard,KEY_INPUT_N } };
	//カメラを背中側へ戻す
	m_inputTable["cameraReset"] = { { PeripheralType::keyboard,KEY_INPUT_R},
								{ PeripheralType::pad1,PAD_INPUT_10 } };	// PADの右スティック押し込み
}

Input::Input() : m_inputData{}, m_lastInputData{}, m_inputTable{}
{
	InitializeInputTable();
	//全イベントを false で初期化しておく存在しないキーでatを呼ばないようにするため
	for (const auto& kv : m_inputTable) {
		m_inputData[kv.first] = false;
		m_lastInputData[kv.first] = false;
		//最初はどのボタンも押されていない
		m_lastTriggeredFrame[kv.first] = std::nullopt;
	}
	Load();

}

void Input::Update(int nowFrame)
{
	m_nowFrame = nowFrame;
	GetJoypadDirectInputState(DX_INPUT_PAD1, &m_padState);
	GetJoypadAnalogInputRight(&m_rightStickX, &m_rightStickY, DX_INPUT_PAD1);

	//まず現在の入力情報を取得
	char keyState[256];
	//生のキーボード情報
	GetHitKeyStateAll(keyState);
	//生のPad1を情報
	int padState = GetJoypadInputState(DX_INPUT_PAD1);
	//直前のフレームを更新(更新される前のフレーム情報をコピー)
	m_lastInputData = m_inputData;
	//全ての入力イベントをチェックする
	//ここでm_inputDataが更新される
	//m_inputTable回して各イベントの入力をチェックする
	for (const auto& inputInfo : m_inputTable)
	{
		auto& input = m_inputData[inputInfo.first];// inputInfo.firstには"ok"等が入ってる
		//inputを書き換えると、inputData_のそのイベントが押されてるかどうかを着かえることになる
		//InputStateのvectorを回す
		for (const auto& state : inputInfo.second)
		{
			//InputState配列のループなので、まず入力の種類を確認する
			switch (state.type)
			{
			case PeripheralType::keyboard://キーボードだったら
				//GetHitKeyStateAllで取ってきた配列の中身を見て入力されているかどうかチェック
				input = keyState[state.id];
				break;
			case PeripheralType::pad1://PADだったら
				//GetJoypadStateで取ってきたビット情報を見て登録されているビット情報と&を取り、そのビットが立っているかどうかをチェック
				input = (padState & state.id);
				break;
			}
			if (input)//必須！
			{
				//ここでbreakしないと、最後のチェックで押されてないとfalseになる
				break;
			}
		}
	}
	//右スティックの横倒し具合
	float rx = GetStickRX();
	bool wasOn = m_lastInputData["targetRight"];
	bool stickOn;
	if (wasOn)
	{
		//もうONなら0.3より倒している間はONにする
		stickOn = (rx > kOff);
	}
	else
	{
		//まだOFFなら0.7より倒したらONにする
		stickOn = (rx > kOn);
	}
	m_inputData["targetRight"] = m_inputData["targetRight"] || stickOn;

	//左
	bool wasOnL = m_lastInputData["targetLeft"];
	bool stickOnL;
	if (wasOnL)
	{
		stickOnL = (rx < -kOff);
	}
	else
	{
		stickOnL = (rx < -kOn);
	}
	m_inputData["targetLeft"] = m_inputData["targetLeft"] || stickOnL;

	//LTとRTの同時押し
	//DirectInputでは左右のトリガーが1本の軸を分け合っていて、両方押すと打ち消し合って0になる
	//XInputなら左右を別々に読めるので、XInputのパッドのときだけ見る(違うパッドは-1が返る)
	XINPUT_STATE xinput{};
	if (GetJoypadXInputState(DX_INPUT_PAD1, &xinput) == 0)
	{
		const bool isBothTriggers = xinput.LeftTrigger >= kTriggerOn && xinput.RightTrigger >= kTriggerOn;
		m_inputData["skip"] = m_inputData["skip"] || isBothTriggers;
	}
	//全ボタンの状態が確定してから、押された瞬間のボタンのフレーム番号を記録する
	//押していないボタンは前の記録のまま
	for (auto& [name, frame] : m_lastTriggeredFrame)
	{
		if (IsTriggered(name.c_str()))
		{
			frame = m_nowFrame;
		}
	}
}

bool Input::IsPressed(const char* name)const
{
	//登録されていないイベントが送られるとクラッシュする
	return m_inputData.at(name);//const関数内部なので[]ではなくatを使用してる
}

bool Input::IsTriggered(const char* name) const
{
	return m_inputData.at(name) && !m_lastInputData.at(name);
}

void Input::Load()
{
	//未実装:設定ファイル読み込みは行わない
}

float Input::GetStickLX()const
{
	float value = m_padState.X / 1000.0f;

	if (fabs(value) < 0.2f)
	{
		value = 0.0f;
	}

	return value;
}

float Input::GetStickLY()const
{
	//判定
	float value = -m_padState.Y / 1000.0f;

	if (fabs(value) < 0.2f)
	{
		value = 0.0f;
	}

	return value;
}

float Input::GetStickRX()const
{
	float value = m_rightStickX / 1000.0f;

	if (fabs(value) < 0.2f)
	{
		value = 0.0f;
	}

	return value;
}

float Input::GetStickRY()const
{
	//DxLibは下がプラスなので、左スティックと同じく上をプラスにする
	float value = -m_rightStickY / 1000.0f;

	if (fabs(value) < 0.2f)
	{
		value = 0.0f;
	}

	return value;
}

bool Input::IsBuffered(const char* name, int frame) const
{
	return GetBufferedFrame(name, frame).has_value();
}

std::optional<int> Input::GetBufferedFrame(const char* name, int frame) const
{
	//最後に押されたフレーム番号を取得する
	const auto& lastFrame = m_lastTriggeredFrame.at(name);
	if (!lastFrame.has_value())
	{
		//一度も押されていない、または使用済み
		return std::nullopt;
	}
	//押されてからの経過フレーム数が指定されたフレーム数を過ぎていたら無効
	if (m_nowFrame - lastFrame.value() > frame)
	{
		return std::nullopt;
	}
	return lastFrame;
}

void Input::ConsumeBuffer(const char* name)
{
	auto& lastFrame = m_lastTriggeredFrame.at(name);
#ifdef _DEBUG
	//押されていない(または使用済み)なら記録しない
	if (lastFrame.has_value())
	{
		int age = m_nowFrame - lastFrame.value();
		//同じフレームに複数消費されたら、新しく押された方(実際に使われた方)を残す
		if (m_debugUsedInput.frame != m_nowFrame || age < m_debugUsedInput.age)
		{
			m_debugUsedInput.name = name;
			m_debugUsedInput.age = age;
			m_debugUsedInput.frame = m_nowFrame;
		}
	}
#endif
	//同じ入力で2回反応しないように、最後に押されたフレーム番号をリセットする
	lastFrame = std::nullopt;
}

bool Input::IsRightStickActive() const
{
	return GetStickRX() != 0.0f || GetStickRY() != 0.0f;
}

