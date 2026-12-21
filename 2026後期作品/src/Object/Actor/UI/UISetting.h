#pragma once
#include <optional>
#include "UIBase.h"
#include "../../../Manager/InputManager.h"

class UISetting : public UIBase
{
public:

	enum class TAB
	{
		SOUND = 0,
		KEY_CONFIG = 1,
		MAX = 2,
	};

	enum class SOUND_ITEM
	{
		BGM = 0,
		SE = 1,
		MASTER = 2,
		BACK = 3,
		MAX = 4,
	};

	UISetting(void) = default;
	~UISetting(void) override = default;

	void Init(void) override;
	void Update(void) override;
	void Draw(void) override;
	void Release(void) override;

	void Open(void);
	void Close(void);
	bool ConsumeCloseRequested(void);

private:

	void UpdateSoundTab(InputManager& ins, bool isUp, bool isDown);
	void UpdateKeyConfigTab(InputManager& ins, bool isUp, bool isDown);
	bool TryCaptureRebind(InputManager& ins, InputManager::ACTION action);

	bool closeRequested_ = false;
	TAB currentTab_ = TAB::SOUND;

	int volumeSelect_ = 0;
	int keySelect_ = 0; // 0..(ACTION::MAX - 1): アクション, ACTION::MAX: デフォルトに戻す, +1: BACK
	std::optional<InputManager::ACTION> waitingAction_;

	bool isStickUpOld_ = false;
	bool isStickDownOld_ = false;
};