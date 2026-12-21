#include "PauseScene.h"
#include<DxLib.h>
#include "../Manager/SceneManager.h"
#include "../Manager/InputManager.h"
#include "../Manager/ResourceManager.h"
#include "../Manager/Resource.h"
#include "../Manager/SoundManager.h"
#include "../Object/Actor/UI/UISetting.h"
#include "../Application.h"
#include "TitleScene.h"

namespace
{
	const int margin_size = 50;	// 端からのサイズ
	const int expand_interval = 30;	// 30フレーム

	// デフォルトの選択位置
	const int SELECT_TOP_MAX = 320;
	const int SELECT_DOWN_MAX = 480;

	// ボタンの移動量
	const int SELECT_MOVE = 80;
	const int COUNT_MAX = 2;

	const float IMG_BUTTON_SIZE = 0.4f;
	const int centerX = Application::SCREEN_SIZE_X / 2;
	const int selectedBright = 130;
	const int BrightColor = 255;
}

PauseScene::PauseScene(void)
	:
	SceneBase(),
	button_(0),
	pushedButton_(0),
	select_(0),
	count_(0),
	returnGame_(0),
	returnTitle_(0),
	returnSelect_(0),
	gameEnd_(0),
	selectNow_(0),
	isStickUpOld(false),
	isStickDownOld(false),
	buttonReturnGame_(),
	buttonConfig_(),
	buttonReturnTitle_(),
	imgConfigPad_(),
	imgConfigKey_(),
	buttonSetting_(),
	fontHandle_()
{
}

PauseScene::~PauseScene(void)
{
}

void PauseScene::Init(void)
{
	fontHandle_ = resMng_.Load(ResourceManager::SRC::FONT_LIGHT_NOVEL_POP).handleId_;
	buttonReturnGame_ = resMng_.Load(ResourceManager::SRC::IMG_RE_GAME_BUTTON).handleId_;
	buttonConfig_ = resMng_.Load(ResourceManager::SRC::IMG_KEYCON_BUTTON).handleId_;
	buttonReturnTitle_ = resMng_.Load(ResourceManager::SRC::IMG_RE_TITLE_BUTTON).handleId_;
	imgConfigPad_ = resMng_.Load(ResourceManager::SRC::IMG_KEY_CONFIG_PAD).handleId_;
	imgConfigKey_ = resMng_.Load(ResourceManager::SRC::IMG_KEY_CONFIG_KEYBORD).handleId_;
	buttonSetting_ = resMng_.Load(ResourceManager::SRC::IMG_SETTING_BUTTON).handleId_;

	isStickUpOld = false;
	isStickDownOld = false;
	select_ = SELECT_TOP_MAX;
	count_ = 0;

	settingUI_ = std::make_unique<UISetting>();
	settingUI_->Init();
}

void PauseScene::Update(void)
{
	// シーン遷移
	auto& ins = InputManager::GetInstance();
	bool IsPause = ins.IsActionTrgDown(InputManager::ACTION::PAUSE);
	bool IsScene = ins.IsActionTrgDown(InputManager::ACTION::PARRY);

	if (IsPause)
	{
		SoundManager::GetInstance()->PlaySE(SoundID::SE_CANCEL);
		sceMng_.ChangeScene(SceneManager::SCENE_ID::GAME);
	}

	if (ins.IsTrgDown(KEY_INPUT_RETURN))
	{
		SoundManager::GetInstance()->StopBGM();
		SoundManager::GetInstance()->DeleteSceneSound(LoadScene::GAME);
		sceMng_.ChangeScene(SceneManager::SCENE_ID::TITLE);
	}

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
	}
	
	isStickUpOld = isStickUpNow;
	isStickDownOld = isStickDownNow;

	if (IsScene)
	{
		switch (count_) {
		case 0:
			SoundManager::GetInstance()->PlaySE(SoundID::SE_BUTTON_PUSH);
			sceMng_.ChangeScene(SceneManager::SCENE_ID::GAME);
			break;
		case 1:
			SoundManager::GetInstance()->PlaySE(SoundID::SE_BUTTON_PUSH);
			if (settingUI_) settingUI_->Open();
			break;
		case 2:
			SoundManager::GetInstance()->StopBGM();
			SoundManager::GetInstance()->DeleteSceneSound(LoadScene::GAME);
			sceMng_.ChangeScene(SceneManager::SCENE_ID::TITLE);
			break;
		}
	}
}

void PauseScene::Draw(void)
{
	// 画面全体を薄暗くする（アルファ値 120 / 255）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 120);
	DrawBox(0, 0, 1280, 720, GetColor(0, 0, 0), TRUE); // サイズはApplicationに合わせて調整してください
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 「PAUSE」などの文字やUIを描画
	DrawStringToHandle(600, 60, "ポーズ中", GetColor(255, 255, 255), fontHandle_);

	if (count_ == 0) { SetDrawBright(selectedBright, selectedBright, selectedBright); }
	DrawRotaGraph(centerX, SELECT_TOP_MAX, IMG_BUTTON_SIZE, 0.0f, buttonReturnGame_, true);
	SetDrawBright(BrightColor, BrightColor, BrightColor);

	if (count_ == 1) { SetDrawBright(selectedBright, selectedBright, selectedBright); }
	DrawRotaGraph(centerX, SELECT_TOP_MAX + SELECT_MOVE, IMG_BUTTON_SIZE, 0.0f, buttonSetting_, true);
	SetDrawBright(BrightColor, BrightColor, BrightColor);

	if (count_ == 2) { SetDrawBright(selectedBright, selectedBright, selectedBright); }
	DrawRotaGraph(centerX, SELECT_DOWN_MAX, IMG_BUTTON_SIZE, 0.0f, buttonReturnTitle_, true);
	SetDrawBright(BrightColor, BrightColor, BrightColor);

	if (settingUI_ && settingUI_->IsActive())
	{
		settingUI_->Draw();
	}
}

void PauseScene::Release(void)
{
	if (fontHandle_)
	{
		DeleteGraph(fontHandle_);
		fontHandle_ = -1;
	}

	if (buttonReturnGame_)
	{
		DeleteGraph(buttonReturnGame_);
		buttonReturnGame_ = -1;
	}

	if (buttonConfig_)
	{
		DeleteGraph(buttonConfig_);
		buttonConfig_ = -1;
	}

	if (buttonReturnTitle_)
	{
		DeleteGraph(buttonReturnTitle_);
		buttonReturnTitle_ = -1;
	}
	if (imgConfigPad_)
	{
		DeleteGraph(imgConfigPad_);
		imgConfigPad_ = -1;
	}
	if (imgConfigKey_)
	{
		DeleteGraph(imgConfigKey_);
		imgConfigKey_ = -1;
	}

	if (settingUI_ && settingUI_->IsActive())
	{
		settingUI_->Release();
		settingUI_.reset();
	}

	DeleteGraph(button_);
	DeleteGraph(pushedButton_);
	DeleteGraph(returnGame_);
	DeleteGraph(returnTitle_);
	DeleteGraph(returnSelect_);
	DeleteGraph(gameEnd_);
	DeleteGraph(selectNow_);
}