#pragma once
#include "UIBase.h"

class UISetting : public UIBase
{
public:
	enum class ITEM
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
	//void SetVolumeStep(int step) { volumeStep_ = step; }

private:
	bool closeRequested_ = false;
	int volumeSelect_ = 0;

	bool isStickUpOld_ = false;
	bool isStickDownOld_ = false;
};

