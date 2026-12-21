#include "UISetting.h"
#include <DxLib.h>
#include "../../../Application.h"
#include "../../../Manager/InputManager.h"
#include "../../../Manager/SoundManager.h"

namespace
{
	const int VOLUME_STEP = 5;
}

void UISetting::Init(void)
{
	active_ = false;
	closeRequested_ = false;
	volumeSelect_ = 0;
	step_ = 0.0f;
	isStickUpOld_ = false;
	isStickDownOld_ = false;
}

void UISetting::Open(void)
{
	active_ = true;
	closeRequested_ = false;
	volumeSelect_ = 0;
}

void UISetting::Close(void)
{
	active_ = false;
}

bool UISetting::ConsumeCloseRequested(void)
{
	const bool requested = closeRequested_;
	closeRequested_ = false;
	return requested;
}

void UISetting::Update(void)
{
	if (!active_) return;

	step_ += 1.0f;

	auto& ins = InputManager::GetInstance();
	auto* sound = SoundManager::GetInstance();

	const InputManager::JOYPAD_IN_STATE padState =
		ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);
	const VECTOR inputDir = ins.GetDirectionXZAKey(padState.AKeyLX, padState.AKeyLY);

	const bool isStickUpNow = (inputDir.z > 0.5f);
	const bool isStickDownNow = (inputDir.z < -0.5f);

	const bool isDown = ins.IsTrgDown(KEY_INPUT_DOWN) || ins.IsTrgDown(KEY_INPUT_S) ||
		(isStickDownNow && !isStickDownOld_);
	const bool isUp = ins.IsTrgDown(KEY_INPUT_UP) || ins.IsTrgDown(KEY_INPUT_W) ||
		(isStickUpNow && !isStickUpOld_);

	if (isDown)
	{
		if (sound) sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		volumeSelect_ = (volumeSelect_ + 1) % static_cast<int>(ITEM::MAX);
	}
	if (isUp)
	{
		if (sound) sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		volumeSelect_ = (volumeSelect_ + static_cast<int>(ITEM::MAX) - 1) % static_cast<int>(ITEM::MAX);
	}

	const bool isLeft = ins.IsTrgDown(KEY_INPUT_LEFT) || ins.IsTrgDown(KEY_INPUT_A);
	const bool isRight = ins.IsTrgDown(KEY_INPUT_RIGHT) || ins.IsTrgDown(KEY_INPUT_D);

	if (sound && (isLeft || isRight))
	{
		const int delta = isRight ? VOLUME_STEP : -VOLUME_STEP;
		if (volumeSelect_ == static_cast<int>(ITEM::BGM))
		{
			sound->AddBgmVolume(delta);
			sound->PlaySE(SoundID::SE_CARSOL_MOVE); // 変更時の音量確認
		}
		else if (volumeSelect_ == static_cast<int>(ITEM::SE))
		{
			sound->AddSeVolume(delta);
			sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		}
		else if (volumeSelect_ == static_cast<int>(ITEM::MASTER))
		{
			sound->AddMasterVolume(delta);
			sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		}
	}

	const bool isDecide = ins.IsActionTrgDown(InputManager::ACTION::PARRY);
	const bool isCancel = ins.IsTrgDown(KEY_INPUT_ESCAPE) ||
		ins.IsPadBtnTrgDown(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);

	if ((isDecide && volumeSelect_ == static_cast<int>(ITEM::BACK)) || isCancel)
	{
		if (sound) sound->PlaySE(SoundID::SE_CANCEL);
		active_ = false;
		closeRequested_ = true;
	}

	isStickUpOld_ = isStickUpNow;
	isStickDownOld_ = isStickDownNow;
}

void UISetting::Draw(void)
{
	if (!active_) return;

	auto* sound = SoundManager::GetInstance();
	const int bgmVol = sound ? sound->GetBgmVolume() : 0;
	const int seVol = sound ? sound->GetSeVolume() : 0;
	const int masVol = sound ? sound->GetMasterVolume() : 0;

	const int centerX = Application::SCREEN_SIZE_X / 2;
	const int left = centerX - 260;
	const int right = centerX + 260;
	const int top = 240;
	const int bottom = 560;

	DrawBox(left, top, right, bottom, GetColor(20, 20, 30), TRUE);
	DrawBox(left, top, right, bottom, GetColor(255, 255, 255), FALSE);

	const int activeColor = GetColor(255, 230, 80);
	const int normalColor = GetColor(255, 255, 255);

	DrawFormatString(left + 40, top + 30, normalColor, "SETTING");
	DrawFormatString(left + 40, top + 80,
		volumeSelect_ == 0 ? activeColor : normalColor,
		"BGM : %3d   (A/D or Left/Right)", bgmVol);
	DrawFormatString(left + 40, top + 130,
		volumeSelect_ == 1 ? activeColor : normalColor,
		"SE  : %3d   (A/D or Left/Right)", seVol);
	DrawFormatString(left + 40, top + 180,
		volumeSelect_ == 2 ? activeColor : normalColor,
		"マスターボリューム  : %3d   (A/D or Left/Right)", masVol);
	DrawFormatString(left + 40, top + 240,
		volumeSelect_ == 3 ? activeColor : normalColor,
		"BACK");
}

void UISetting::Release(void)
{
	active_ = false;
	closeRequested_ = false;
	step_ = 0.0f;
}