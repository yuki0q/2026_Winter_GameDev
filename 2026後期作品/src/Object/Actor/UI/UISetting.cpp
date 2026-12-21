#include "UISetting.h"
#include <DxLib.h>
#include <array>
#include "../../../Application.h"
#include "../../../Manager/InputManager.h"
#include "../../../Manager/SoundManager.h"

namespace
{
	const int VOLUME_STEP = 5;

	constexpr std::array<int, 26> kCandidateKeys = {
		KEY_INPUT_SPACE, KEY_INPUT_RETURN, KEY_INPUT_N, KEY_INPUT_Z,
		KEY_INPUT_W, KEY_INPUT_A, KEY_INPUT_S, KEY_INPUT_D,
		KEY_INPUT_Q, KEY_INPUT_E, KEY_INPUT_F, KEY_INPUT_B,
		KEY_INPUT_UP, KEY_INPUT_DOWN, KEY_INPUT_LEFT, KEY_INPUT_RIGHT,
		KEY_INPUT_LSHIFT, KEY_INPUT_RSHIFT, KEY_INPUT_R, KEY_INPUT_LALT,
		KEY_INPUT_X, KEY_INPUT_C, KEY_INPUT_1, KEY_INPUT_NUMPAD1,
		KEY_INPUT_BACKSLASH, KEY_INPUT_ESCAPE
	};
}

void UISetting::Init(void)
{
	active_ = false;
	closeRequested_ = false;
	currentTab_ = TAB::SOUND;
	volumeSelect_ = 0;
	keySelect_ = 0;
	waitingAction_.reset();
	step_ = 0.0f;
	isStickUpOld_ = false;
	isStickDownOld_ = false;
}

void UISetting::Open(void)
{
	active_ = true;
	closeRequested_ = false;
	currentTab_ = TAB::SOUND;
	volumeSelect_ = 0;
	keySelect_ = 0;
	waitingAction_.reset();
}

void UISetting::Close(void)
{
	active_ = false;
	waitingAction_.reset();
}

bool UISetting::ConsumeCloseRequested(void)
{
	const bool requested = closeRequested_;
	closeRequested_ = false;
	return requested;
}

bool UISetting::TryCaptureRebind(InputManager& ins, InputManager::ACTION action)
{
	// ESC で再割り当てキャンセル
	if (ins.IsTrgDown(KEY_INPUT_ESCAPE))
	{
		waitingAction_.reset();
		return true;
	}

	InputManager::Binding nextBind = ins.GetBinding(action);
	bool updated = false;

	// キーボードキー検出
	for (int key : kCandidateKeys)
	{
		if (key == KEY_INPUT_ESCAPE) continue;
		if (ins.IsTrgDown(key))
		{
			nextBind.keyBoardKey = key;
			nextBind.mouseButton = -1;
			updated = true;
			break;
		}
	}

	// マウスボタン検出
	if (!updated)
	{
		if (ins.IsTrgMouseLeft())
		{
			nextBind.mouseButton = MOUSE_INPUT_LEFT;
			nextBind.keyBoardKey = -1;
			updated = true;
		}
		else if (ins.IsTrgMouseRight())
		{
			nextBind.mouseButton = MOUSE_INPUT_RIGHT;
			nextBind.keyBoardKey = -1;
			updated = true;
		}
	}

	// パッド単押しボタン検出（同時押し設定がある場合は維持したいなら分岐）
	if (!updated)
	{
		for (int i = 0; i < static_cast<int>(InputManager::JOYPAD_BTN::MAX); ++i)
		{
			auto btn = static_cast<InputManager::JOYPAD_BTN>(i);
			if (ins.IsPadBtnTrgDown(InputManager::JOYPAD_NO::PAD1, btn))
			{
				nextBind.padBtn1 = btn;
				nextBind.padBtn2 = InputManager::JOYPAD_BTN::MAX;
				updated = true;
				break;
			}
		}
	}

	if (updated)
	{
		ins.SetBinding(action, nextBind.keyBoardKey, nextBind.mouseButton,
			nextBind.padBtn1, nextBind.padBtn2);
		waitingAction_.reset();
	}

	return updated;
}

void UISetting::UpdateSoundTab(InputManager& ins, bool isUp, bool isDown)
{
	auto* sound = SoundManager::GetInstance();
	const int maxItem = static_cast<int>(SOUND_ITEM::MAX);

	if (isDown)
	{
		if (sound) sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		volumeSelect_ = (volumeSelect_ + 1) % maxItem;
	}
	if (isUp)
	{
		if (sound) sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		volumeSelect_ = (volumeSelect_ + maxItem - 1) % maxItem;
	}

	const bool isLeft = ins.IsTrgDown(KEY_INPUT_LEFT) || ins.IsTrgDown(KEY_INPUT_A);
	const bool isRight = ins.IsTrgDown(KEY_INPUT_RIGHT) || ins.IsTrgDown(KEY_INPUT_D);

	if (sound && (isLeft || isRight))
	{
		const int delta = isRight ? VOLUME_STEP : -VOLUME_STEP;
		if (volumeSelect_ == static_cast<int>(SOUND_ITEM::BGM))
		{
			sound->AddBgmVolume(delta);
			sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		}
		else if (volumeSelect_ == static_cast<int>(SOUND_ITEM::SE))
		{
			sound->AddSeVolume(delta);
			sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		}
		else if (volumeSelect_ == static_cast<int>(SOUND_ITEM::MASTER))
		{
			sound->AddMasterVolume(delta);
			sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		}
	}

	const bool isDecide = ins.IsTrgDown(KEY_INPUT_RETURN) ||
		ins.IsPadBtnTrgDown(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::RIGHT);
	const bool isCancel = ins.IsTrgDown(KEY_INPUT_ESCAPE) ||
		ins.IsPadBtnTrgDown(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);

	if ((isDecide && volumeSelect_ == static_cast<int>(SOUND_ITEM::BACK)) || isCancel)
	{
		if (sound) sound->PlaySE(SoundID::SE_CANCEL);
		active_ = false;
		closeRequested_ = true;
	}
}

void UISetting::UpdateKeyConfigTab(InputManager& ins, bool isUp, bool isDown)
{
	auto* sound = SoundManager::GetInstance();
	const int actionCount = static_cast<int>(InputManager::ACTION::MAX);
	const int resetIdx = actionCount;
	const int backIdx = actionCount + 1;
	const int totalItems = actionCount + 2;

	if (isDown)
	{
		if (sound) sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		keySelect_ = (keySelect_ + 1) % totalItems;
	}
	if (isUp)
	{
		if (sound) sound->PlaySE(SoundID::SE_CARSOL_MOVE);
		keySelect_ = (keySelect_ + totalItems - 1) % totalItems;
	}

	const bool isDecide = ins.IsTrgDown(KEY_INPUT_RETURN) ||
		ins.IsPadBtnTrgDown(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::RIGHT);
	const bool isCancel = ins.IsTrgDown(KEY_INPUT_ESCAPE) ||
		ins.IsPadBtnTrgDown(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);

	if (isDecide)
	{
		if (keySelect_ < actionCount)
		{
			waitingAction_ = static_cast<InputManager::ACTION>(keySelect_);
			if (sound) sound->PlaySE(SoundID::SE_BUTTON_PUSH);
		}
		else if (keySelect_ == resetIdx)
		{
			ins.ResetBindingsToDefault();
			if (sound) sound->PlaySE(SoundID::SE_BUTTON_PUSH);
		}
		else if (keySelect_ == backIdx)
		{
			if (sound) sound->PlaySE(SoundID::SE_CANCEL);
			active_ = false;
			closeRequested_ = true;
		}
	}
	else if (isCancel)
	{
		if (sound) sound->PlaySE(SoundID::SE_CANCEL);
		active_ = false;
		closeRequested_ = true;
	}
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

	// キー再割り当て待機中は入力キャプチャのみ行う
	if (waitingAction_.has_value())
	{
		if (TryCaptureRebind(ins, *waitingAction_) && sound)
		{
			sound->PlaySE(SoundID::SE_BUTTON_PUSH);
		}
		isStickUpOld_ = isStickUpNow;
		isStickDownOld_ = isStickDownNow;
		return;
	}

	// タブ切り替え（Q / E または LB / RB）
	if (ins.IsTrgDown(KEY_INPUT_Q) || ins.IsTrgDown(KEY_INPUT_E) ||
		ins.IsPadBtnTrgDown(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::LB) ||
		ins.IsPadBtnTrgDown(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::RB))
	{
		currentTab_ = (currentTab_ == TAB::SOUND) ? TAB::KEY_CONFIG : TAB::SOUND;
		if (sound) sound->PlaySE(SoundID::SE_CARSOL_MOVE);
	}

	const bool isDown = ins.IsTrgDown(KEY_INPUT_DOWN) || ins.IsTrgDown(KEY_INPUT_S) ||
		(isStickDownNow && !isStickDownOld_);
	const bool isUp = ins.IsTrgDown(KEY_INPUT_UP) || ins.IsTrgDown(KEY_INPUT_W) ||
		(isStickUpNow && !isStickUpOld_);

	if (currentTab_ == TAB::SOUND)
	{
		UpdateSoundTab(ins, isUp, isDown);
	}
	else
	{
		UpdateKeyConfigTab(ins, isUp, isDown);
	}

	isStickUpOld_ = isStickUpNow;
	isStickDownOld_ = isStickDownNow;
}

void UISetting::Draw(void)
{
	if (!active_) return;

	auto& ins = InputManager::GetInstance();
	auto* sound = SoundManager::GetInstance();

	const int centerX = Application::SCREEN_SIZE_X / 2;
	const int left = centerX - 360;
	const int right = centerX + 360;
	const int top = 140;
	const int bottom = 620;

	DrawBox(left, top, right, bottom, GetColor(20, 20, 30), TRUE);
	DrawBox(left, top, right, bottom, GetColor(255, 255, 255), FALSE);

	const int activeColor = GetColor(255, 230, 80);
	const int normalColor = GetColor(255, 255, 255);

	if (currentTab_ == TAB::SOUND)
	{
		const int bgmVol = sound ? sound->GetBgmVolume() : 0;
		const int seVol = sound ? sound->GetSeVolume() : 0;
		const int masVol = sound ? sound->GetMasterVolume() : 0;

		DrawFormatString(left + 40, top + 80,
			volumeSelect_ == 0 ? activeColor : normalColor,
			"BGM    : %3d   (A/D or Left/Right)", bgmVol);
		DrawFormatString(left + 40, top + 130,
			volumeSelect_ == 1 ? activeColor : normalColor,
			"SE     : %3d   (A/D or Left/Right)", seVol);
		DrawFormatString(left + 40, top + 180,
			volumeSelect_ == 2 ? activeColor : normalColor,
			"MASTER : %3d   (A/D or Left/Right)", masVol);
		DrawFormatString(left + 40, top + 240,
			volumeSelect_ == 3 ? activeColor : normalColor,
			"BACK");
	}
	else
	{
		const int actionCount = static_cast<int>(InputManager::ACTION::MAX);
		int y = top + 70;

		for (int i = 0; i < actionCount; ++i)
		{
			auto action = static_cast<InputManager::ACTION>(i);
			const auto& bind = ins.GetBinding(action);
			const char* primary = (bind.mouseButton != -1)
				? InputManager::MouseToName(bind.mouseButton)
				: InputManager::KeyToName(bind.keyBoardKey);

			const bool isWaiting = waitingAction_.has_value() && (*waitingAction_ == action);
			const int color = isWaiting ? GetColor(80, 255, 160)
				: (keySelect_ == i ? activeColor : normalColor);

			std::string padText = InputManager::PadBtnToName(bind.padBtn1);
			if (bind.padBtn2 != InputManager::JOYPAD_BTN::MAX)
			{
				padText += "+";
				padText += InputManager::PadBtnToName(bind.padBtn2);
			}

			DrawFormatString(left + 40, y, color,
				"%-14s : %-10s / %s%s",
				InputManager::ActionToName(action),
				primary,
				padText.c_str(),
				isWaiting ? "  <PRESS KEY/BTN, ESC=CANCEL>" : "");
			y += 34;
		}

		DrawFormatString(left + 40, y + 12,
			keySelect_ == actionCount ? activeColor : normalColor,
			"RESET TO DEFAULT");
		DrawFormatString(left + 40, y + 46,
			keySelect_ == actionCount + 1 ? activeColor : normalColor,
			"BACK");
	}
}

void UISetting::Release(void)
{
	active_ = false;
	closeRequested_ = false;
	waitingAction_.reset();
	step_ = 0.0f;
}