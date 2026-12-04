#include <DxLib.h>
#include "../Utility/AsoUtility.h"
#include "../Manager/InputManager.h"
#include "../Manager/SceneManager.h"
#include "../Manager/Camera.h"
#include "../Manager/ResourceManager.h"
#include "../Manager/Resource.h"
#include "../Manager/SoundManager.h"
#include "GameOverScene.h"

namespace
{
	const int margin_size = 50;	// 端からのサイズ
	const int expand_interval = 30;	// 30フレーム

	// デフォルトの選択位置
	const int SELECT_TOP_MAX = 480;
	const int SELECT_DOWN_MAX = 640;
	const float IMG_BUTTON_SIZE = 0.4f;

	// ボタンの移動量
	const int SELECT_MOVE = 80;
	const int COUNT_MAX = 2;

	const VECTOR BG_POS = { -30.0f,0.0f,0.0f };
	const VECTOR LOGO_POS = { 0.0f,130.0f,0.0f };

	const float IMG_BG_CX = 0.5f;
	const float IMG_BG_CY = 0.5f;
	const float IMG_BG_SIZE = 1200.0f;
	const float IMG_LOGO_SIZE = 600.0f;

	const int centerX = Application::SCREEN_SIZE_X / 2;
	const int selectedBright = 130;
	const int BrightColor = 255;
}

GameOverScene::GameOverScene(void)
	:
	imgGameOver_(),
	imgGameOverLogo_(),
	imgReTitleButton_(),
	imgRetryButton_(),
	imgExitButton_(),
	select_(),
	count_(),
	isStickUpOld(),
	isStickDownOld()
{
}

GameOverScene::~GameOverScene(void)
{
}

void GameOverScene::Init(void)
{
	// 画像読み込み
	imgGameOver_ = resMng_.Load(ResourceManager::SRC::IMG_GAMEOVER).handleId_;
	imgGameOverLogo_ = resMng_.Load(ResourceManager::SRC::IMG_GAMEOVER_LOGO).handleId_;
	imgReTitleButton_ = resMng_.Load(ResourceManager::SRC::IMG_RE_TITLE_BUTTON).handleId_;
	imgRetryButton_ = resMng_.Load(ResourceManager::SRC::IMG_RETRY_BUTTON).handleId_;
	imgExitButton_ = resMng_.Load(ResourceManager::SRC::IMG_EXIT_BUTTON).handleId_;

	// 定点カメラ
	sceMng_.GetCamera()->ChangeMode(Camera::MODE::FIXED_POINT);

	select_ = SELECT_TOP_MAX;

	// タイトル画面に必要なサウンドをロード
	SoundManager::GetInstance()->LoadSceneSound(LoadScene::GAMEOVER);

	// タイトルBGMを再生（自動でループ再生されます）
	SoundManager::GetInstance()->PlayBGM(SoundID::BGM_GAMEOVER);
	SoundManager::GetInstance()->SetBgmVolume(160);
}

void GameOverScene::Update(void)
{
	// シーン遷移
	auto& ins = InputManager::GetInstance();
	bool IsPause = ins.IsActionTrgDown(InputManager::ACTION::PAUSE);
	bool IsScene = ins.IsActionTrgDown(InputManager::ACTION::PARRY);
	// 接続されているゲームパッド１の情報を取得
	InputManager::JOYPAD_IN_STATE padState =
		ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);

	if (IsPause)
	{
		Application::GetInstance().Shutdown();
	}

	VECTOR inputDir = ins.GetDirectionXZAKey(padState.AKeyLX, padState.AKeyLY);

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

	if (IsScene)
	{
		switch (count_) {
		case 0:
			SoundManager::GetInstance()->PlaySE(SoundID::SE_BUTTON_PUSH);
			sceMng_.ChangeScene(SceneManager::SCENE_ID::GAME);
			break;
		case 1:
			SoundManager::GetInstance()->StopBGM();
			SoundManager::GetInstance()->DeleteSceneSound(LoadScene::GAME);
			sceMng_.ChangeScene(SceneManager::SCENE_ID::TITLE);
			break;
		case 2:
			Application::GetInstance().Shutdown();
			break;
		}
	}
}

void GameOverScene::Draw(void)
{
	DrawBillboard3D(BG_POS, IMG_BG_CX, IMG_BG_CY, IMG_BG_SIZE, 0.0f, imgGameOver_, false);
	DrawBillboard3D(LOGO_POS, IMG_BG_CX, IMG_BG_CY, IMG_LOGO_SIZE, 0.0f, imgGameOverLogo_, true);

	DrawFormatString(10, 10, 0xffffff, "ゲームクリアシーン");

	if (count_ == 0) { SetDrawBright(selectedBright, selectedBright, selectedBright); }
	DrawRotaGraph(centerX, SELECT_TOP_MAX, IMG_BUTTON_SIZE, 0.0f, imgRetryButton_, true);
	SetDrawBright(BrightColor, BrightColor, BrightColor);

	if (count_ == 1) { SetDrawBright(selectedBright, selectedBright, selectedBright); }
	DrawRotaGraph(centerX, SELECT_TOP_MAX + SELECT_MOVE, IMG_BUTTON_SIZE, 0.0f, imgReTitleButton_, true);
	SetDrawBright(BrightColor, BrightColor, BrightColor);

	if (count_ == 2) { SetDrawBright(selectedBright, selectedBright, selectedBright); }
	DrawRotaGraph(centerX, SELECT_DOWN_MAX, IMG_BUTTON_SIZE, 0.0f, imgExitButton_, true);
	SetDrawBright(BrightColor, BrightColor, BrightColor);
}

void GameOverScene::Release(void)
{
	if (imgGameOver_)
	{
		DeleteGraph(imgGameOver_);
		imgGameOver_ = -1;
	}
	if (imgGameOverLogo_)
	{
		DeleteGraph(imgGameOverLogo_);
		imgGameOverLogo_ = -1;
	}
	if (imgRetryButton_)
	{
		DeleteGraph(imgRetryButton_);
		imgRetryButton_ = -1;
	}
	if (imgReTitleButton_)
	{
		DeleteGraph(imgReTitleButton_);
		imgReTitleButton_ = -1;
	}
	if (imgExitButton_)
	{
		DeleteGraph(imgExitButton_);
		imgExitButton_ = -1;
	}

	SoundManager::GetInstance()->StopBGM();
	SoundManager::GetInstance()->DeleteSceneSound(LoadScene::GAMEOVER);
}
