#include <DxLib.h>
#include "../Utility/AsoUtility.h"
#include "../Manager/InputManager.h"
#include "../Manager/SceneManager.h"
#include "../Manager/Camera.h"
#include "../Manager/ResourceManager.h"
#include "../Manager/Resource.h"
#include "../Manager/SoundManager.h"
#include "../Object/Actor/UI/UISetting.h"
#include "TitleScene.h"

namespace
{
	// デフォルトの選択位置
	const int SELECT_TOP_MAX = 530;
	const int SELECT_DOWN_MAX = 670;

	// ボタンの移動量
	const int SELECT_MOVE = 70;
	const int COUNT_MAX = 2;

	const VECTOR BG_POS = { -30.0f,0.0f,0.0f };
	const VECTOR LOGO_POS = { 0.0f,130.0f,0.0f };
	const VECTOR START_BUTTON_POS = { 0.0f,-150.0f,-50.0f };
	const VECTOR SETTING_BUTTON_POS = { 0.0f,-250.0f,-50.0f };
	const VECTOR EXIT_BUTTON_POS = { 0.0f,-350.0f,-50.0f };

	const float IMG_BG_CX = 0.5f;
	const float IMG_BG_CY = 0.5f;
	const float IMG_BG_SIZE = 1200.0f;
	const float IMG_BUTTON_SIZE = 0.4f;
	const float IMG_LOGO_SIZE = 450.0f;

	const int centerX = Application::SCREEN_SIZE_X / 2;
	const int selectedBright = 130;
	const int BrightColor = 255;
}

TitleScene::TitleScene(void)
	:
	imgTitle_(-1),
	imgPushSpace_(-1),
	animController_(nullptr),
	select_(0),
	count_(0),
	introWindow_(false),
	window_(false),
	isStickUpOld(false),
	isStickDownOld(false),
	imgTitleLogo_(),
	imgStartButton_(),
	imgSettingButton_(),
	imgExitButton_(),
	SceneBase()
{
}

TitleScene::~TitleScene(void)
{
}

void TitleScene::Init(void)
{
	// 画像読み込み
	imgTitle_ = resMng_.Load(ResourceManager::SRC::IMG_TITLE).handleId_;
	imgTitleLogo_ = resMng_.Load(ResourceManager::SRC::IMG_TITLE_LOGO).handleId_;
	imgStartButton_ = resMng_.Load(ResourceManager::SRC::IMG_START_BUTTON).handleId_;
	imgSettingButton_ = resMng_.Load(ResourceManager::SRC::IMG_SETTING_BUTTON).handleId_;
	imgExitButton_ = resMng_.Load(ResourceManager::SRC::IMG_EXIT_BUTTON).handleId_;

	// 定点カメラ
	sceMng_.GetCamera()->ChangeMode(Camera::MODE::FIXED_POINT);


	// タイトル画面に必要なサウンドをロード
	SoundManager::GetInstance()->LoadSceneSound(LoadScene::TITLE);

	// タイトルBGMを再生（自動でループ再生されます）
	SoundManager::GetInstance()->PlayBGM(SoundID::BGM_TITLE);
	SoundManager::GetInstance()->SetBgmVolume(160);

	select_ = SELECT_TOP_MAX;

	settingUI_ = std::make_unique<UISetting>();
	settingUI_->Init();
}

void TitleScene::Update(void)
{
	// シーン遷移
	auto& ins = InputManager::GetInstance();
	bool IsPause = ins.IsActionTrgDown(InputManager::ACTION::PAUSE);
	bool IsScene = ins.IsActionTrgDown(InputManager::ACTION::PARRY);

	// 接続されているゲームパッド１の情報を取得
	InputManager::JOYPAD_IN_STATE padState =
		ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);

	VECTOR inputDir = ins.GetDirectionXZAKey(padState.AKeyLX, padState.AKeyLY);

	if (settingUI_ && settingUI_->IsActive())
	{
		settingUI_->Update();
		return;
	}

	// スティックが上/下に一定以上倒されているかの判定フラグ
	// (inputDir.z > 0.5f が「上」、inputDir.z < -0.5f が「下」になります)
	bool isStickUpNow = (inputDir.z > 0.5f);
	bool isStickDownNow = (inputDir.z < -0.5f);

	//if (!window_)
	//{

	if (ins.IsTrgDown(KEY_INPUT_DOWN) ||
		ins.IsTrgDown(KEY_INPUT_S) || (isStickDownNow && !isStickDownOld)) 
	{	
		SoundManager::GetInstance()->PlaySE(SoundID::SE_CARSOL_MOVE);
		if (select_ < SELECT_DOWN_MAX)
		{
			select_ += SELECT_MOVE;
			count_++;
		}
		else
		{
			select_ = SELECT_TOP_MAX;
			count_ = 0;
		}
	}

	if (ins.IsTrgDown(KEY_INPUT_UP) ||
		ins.IsTrgDown(KEY_INPUT_W) || (isStickUpNow && !isStickUpOld)) 
	{
		SoundManager::GetInstance()->PlaySE(SoundID::SE_CARSOL_MOVE);

		if (select_ > SELECT_TOP_MAX)
		{
			select_ -= SELECT_MOVE;
			count_--;
		}
		else
		{
			select_ = SELECT_DOWN_MAX;
			count_ = COUNT_MAX;
		}
	}

	isStickUpOld = isStickUpNow;
	isStickDownOld = isStickDownNow;

	//	count_ = (select_ - DEFAULT_SELECT) / SELECT_MOVE;

	if (IsScene
		&& !introWindow_)
	{
		SoundManager::GetInstance()->PlaySE(SoundID::SE_BUTTON_PUSH);
		switch (count_) {
		case 0:
			//window_ = true;
			// ゲームシーンへ遷移
			SoundManager::GetInstance()->StopBGM();
			SoundManager::GetInstance()->DeleteSceneSound(LoadScene::TITLE);
			sceMng_.ChangeScene(SceneManager::SCENE_ID::GAME);
			break;
		case 1:
			if (settingUI_) settingUI_->Open();
			break;
		case 2:
			Application::GetInstance().Shutdown();
			break;
		}
	}
	else if ((ins.IsTrgDown(KEY_INPUT_SPACE) || ins.IsTrgDown(KEY_INPUT_ESCAPE) ||
		ins.IsPadBtnTrgDown(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN))
		&& introWindow_)
	{
		SoundManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
		introWindow_ = false;
	}
}

void TitleScene::Draw(void)
{
	DrawBillboard3D(BG_POS, IMG_BG_CX, IMG_BG_CY, IMG_BG_SIZE, 0.0f, imgTitle_, false);
	DrawBillboard3D(LOGO_POS, IMG_BG_CX, IMG_BG_CY, IMG_LOGO_SIZE, 0.0f, imgTitleLogo_, true);

	// スタートボタン（count_ == 0）
	if (count_ == 0) { SetDrawBright(selectedBright, selectedBright, selectedBright); }
	DrawRotaGraph(centerX, SELECT_TOP_MAX, IMG_BUTTON_SIZE, 0.0f, imgStartButton_, true);
	SetDrawBright(BrightColor, BrightColor, BrightColor);

	// セッティングボタン（count_ == 1）
	if (count_ == 1) { SetDrawBright(selectedBright, selectedBright, selectedBright); }
	DrawRotaGraph(centerX, SELECT_TOP_MAX + SELECT_MOVE, IMG_BUTTON_SIZE, 0.0f, imgSettingButton_, true);
	SetDrawBright(BrightColor, BrightColor, BrightColor);

	// 終了ボタン（count_ == 2）
	if (count_ == 2) { SetDrawBright(selectedBright, selectedBright, selectedBright); }
	DrawRotaGraph(centerX, SELECT_DOWN_MAX, IMG_BUTTON_SIZE, 0.0f, imgExitButton_, true);
	SetDrawBright(BrightColor, BrightColor, BrightColor);

	if (settingUI_ && settingUI_->IsActive())
	{
		settingUI_->Draw();
	}
}

void TitleScene::Release(void)
{
	if (imgTitleLogo_)
	{
		DeleteGraph(imgTitleLogo_);
		imgTitleLogo_ = -1;
	}
	if (imgTitle_)
	{
		DeleteGraph(imgTitle_);
		imgTitle_ = -1;
	}
	if (imgStartButton_)
	{
		DeleteGraph(imgStartButton_);
		imgStartButton_ = -1;
	}
	if (imgExitButton_)
	{
		DeleteGraph(imgExitButton_);
		imgExitButton_ = -1;
	}

	if (settingUI_ && settingUI_->IsActive())
	{
		settingUI_->Release();
		settingUI_.reset();
	}
}
