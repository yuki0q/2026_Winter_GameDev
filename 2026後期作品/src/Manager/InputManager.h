#pragma once
#include <map>
#include <Dxlib.h>
#include "../Common/Vector2.h"

class InputManager
{

public:

	// アナログキーの最大値
	static constexpr float AKEY_VAL_MAX = 1000.0f;

	// アナログキーの入力受付しきい値(0.0～1.0)
	static constexpr float THRESHOLD = 0.35f;

	// ゲームコントローラーの認識番号
	// DxLib定数、DX_INPUT_PAD1等に対応
	enum class JOYPAD_NO
	{
		KEY_PAD1,			// キー入力とパッド１入力
		PAD1,				// パッド１入力
		PAD2,				// パッド２入力
		PAD3,				// パッド３入力
		PAD4,				// パッド４入力
		INPUT_KEY = 4096	// キー入力
	};

	// ゲームコントローラータイプ
	// DxLib定数、DX_OTHER等に対応
	enum class JOYPAD_TYPE
	{
		OTHER = 0,
		XBOX_360,
		XBOX_ONE,
		DUAL_SHOCK_4,
		DUAL_SENSE,
		SWITCH_JOY_CON_L,
		SWITCH_JOY_CON_R,
		SWITCH_PRO_CTRL,
		MAX
	};

	// ゲームコントローラーボタン
	enum class JOYPAD_BTN
	{
		LEFT = 0,
		RIGHT,
		TOP,
		DOWN,
		RB,
		LB,
		BACK,
		START,
		R_TRIGGER,
		L_TRIGGER,
		MAX
	};

	// ゲームコントローラーの入力情報
	struct JOYPAD_IN_STATE
	{
		unsigned char ButtonsOld[static_cast<int>(JOYPAD_BTN::MAX)];
		unsigned char ButtonsNew[static_cast<int>(JOYPAD_BTN::MAX)];
		bool IsOld[static_cast<int>(JOYPAD_BTN::MAX)];
		bool IsNew[static_cast<int>(JOYPAD_BTN::MAX)];
		bool IsTrgDown[static_cast<int>(JOYPAD_BTN::MAX)];
		bool IsTrgUp[static_cast<int>(JOYPAD_BTN::MAX)];
		int AKeyLX;
		int AKeyLY;
		int AKeyRX;
		int AKeyRY;
	};

	// ゲーム内で使用する抽象的なアクションの種類
	enum class ACTION
	{
		ATTACK,
		PARRY,
		AVOID_DASH,
		PICK_UP,
		OPEN_BAG,
		SKILL,
		ULTIMET,
		PAUSE,
		MAX
	};

	// キー割り当て構造体
	struct Binding
	{
		int keyBoardKey;    // 例: KEY_INPUT_SPACE (使わない場合は -1)
		int mouseButton;    // 例: MOUSE_INPUT_LEFT (使わない場合は -1)
		JOYPAD_BTN padBtn1;  // 例: JOYPAD_BTN::LEFT (使わない場合は JOYPAD_BTN::MAX)
		JOYPAD_BTN padBtn2; // 同時押し用のサブボタン（使わない場合は MAX）
	};

	// インスタンスを明示的に生成
	static void CreateInstance(void);

	// インスタンスの取得
	static InputManager& GetInstance(void);

	// 初期化
	void Init(void);

	// 更新
	void Update(void);

	// リソースの破棄
	void Destroy(void);

	// 判定を行うキーを追加
	void Add(int key);

	// 判定を行うキーをクリア
	void Clear(void);

	// キーの押下判定
	bool IsNew(int key) const;

	// キーの押下判定(押しっぱなしはNG)
	bool IsTrgDown(int key) const;

	// キーを離した時の判定
	bool IsTrgUp(int key) const;

	// マウス座標の取得
	Vector2 GetMousePos(void) const;

	// マウスのクリック状態を取得(MOUSE_INPUT_LEFT、RIGHT)
	int GetMouse(void) const;

	// マウスが左クリックされたか
	bool IsClickMouseLeft(void) const;

	// マウスが右クリックされたか
	bool IsClickMouseRight(void) const;

	// マウスが左クリックされたか(押しっぱなしはNG)
	bool IsTrgMouseLeft(void) const;

	// マウスが右クリックされたか(押しっぱなしはNG)
	bool IsTrgMouseRight(void) const;

	// マウスホイールの回転量を取得
	int GetMouseWheel(void) const;

	// コントローラの入力情報を取得する
	JOYPAD_IN_STATE GetJPadInputState(JOYPAD_NO no);

	// ボタンが押された
	bool IsPadBtnNew(JOYPAD_NO no, JOYPAD_BTN btn) const;
	bool IsPadBtnTrgDown(JOYPAD_NO no, JOYPAD_BTN btn) const;
	bool IsPadBtnTrgUp(JOYPAD_NO no, JOYPAD_BTN btn) const;

	// アナログキーの入力値から方向を取得
	VECTOR GetDirectionXZAKey(int aKeyX, int aKeyY);

	// アクション単位の入力判定
	bool IsActionNew(ACTION action) const;
	bool IsActionTrgDown(ACTION action) const;
	bool IsActionTrgUp(ACTION action) const;

	// キーコンフィグ変更用（特定の?ngアクションに新しいキー/ボタンを割り当てる）
	void SetBinding(ACTION action, int kbKey, int mouseBtn, JOYPAD_BTN padBtn1,
		JOYPAD_BTN padBtn2 = JOYPAD_BTN::MAX);
	const Binding& GetBinding(ACTION action) const;

	void ResetBindingsToDefault(void);
	static const char* ActionToName(ACTION action);
	static const char* KeyToName(int key);
	static const char* MouseToName(int mouseBtn);
	static const char* PadBtnToName(JOYPAD_BTN btn);

private:

	// キー情報
	struct Info
	{
		int key;			// キーID
		bool keyOld;		// 1フレーム前の押下状態
		bool keyNew;		// 現フレームの押下状態
		bool keyTrgDown;	// 現フレームでボタンが押されたか
		bool keyTrgUp;		// 現フレームでボタンが離されたか
	};

	// マウス
	struct MouseInfo
	{
		int key;			// キーID
		bool keyOld;		// 1フレーム前の押下状態
		bool keyNew;		// 現フレームの押下状態
		bool keyTrgDown;	// 現フレームでボタンが押されたか
		bool keyTrgUp;		// 現フレームでボタンが離されたか
	};

	// アクションごとの割り当てマップ
	std::map<ACTION, Binding> bindings_;

	//// 内部で物理キー/ボタンが押されているかをチェックするヘルパー
	//bool IsKeyOrBtnPressed(const Binding& bind, 
	//	bool (InputManager::* checkFunc)(int) const, 
	//	bool (InputManager::* checkPadFunc)(JOYPAD_NO, JOYPAD_BTN) const) const;

	// コントローラ情報
	DINPUT_JOYSTATE joyDInState_;

	// コントローラ情報(XBOX)
	XINPUT_STATE joyXInState_;

	// シングルトン用インスタンス
	static InputManager* instance_;

	// キー情報
	std::map<int, InputManager::Info> keyInfos_;
	InputManager::Info infoEmpty_;

	// マウス情報
	std::map<int, InputManager::MouseInfo> mouseInfos_;
	InputManager::MouseInfo mouseInfoEmpty_;

	// マウスカーソルの位置
	Vector2 mousePos_;
	Vector2 mouseDelta_;
	
	// マウスボタンの入力状態
	int mouseInput_;

	// マウスホイール
	int mouseWheel_;

	// パッド情報
	JOYPAD_IN_STATE padInfos_[5];

	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	InputManager(void);

	// コピーコンストラクタも同様
	InputManager(const InputManager& instance) = default;

	// デストラクタも同様
	~InputManager(void) = default;

	// 配列の中からキー情報を取得する
	const InputManager::Info& Find(int key) const;

	// 配列の中からマウス情報を取得する
	const InputManager::MouseInfo& FindMouse(int key) const;

	// 接続されたコントローラの種別を取得する
	JOYPAD_TYPE GetJPadType(JOYPAD_NO no);

	// コントローラの入力情報を取得する
	DINPUT_JOYSTATE GetJPadDInputState(JOYPAD_NO no);

	// コントローラ(XBOX)の入力情報を取得する
	XINPUT_STATE GetJPadXInputState(JOYPAD_NO no);

	// コントローラの入力情報を更新する
	void SetJPadInState(JOYPAD_NO jpNo);

};