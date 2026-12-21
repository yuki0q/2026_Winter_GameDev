#pragma once
#include "SceneBase.h"
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <memory>

class UISetting;

class PauseScene :public SceneBase
{

public:

	// コンストラクタ
	PauseScene(void);
	// デストラクタ
	~PauseScene(void)override;

	void Init(void)override;
	void Update(void)override;
	void Draw(void)override;
	void Release(void)override;

private:

	std::unique_ptr<UISetting> settingUI_;

	// 選択枠の移動
	int select_;
	int count_;
	bool isStickUpOld;
	bool isStickDownOld;

	// 描画用
	int button_;
	int pushedButton_;
	int returnGame_;
	int returnTitle_;
	int returnSelect_;
	int gameEnd_;
	int selectNow_;

	int buttonReturnGame_;
	int buttonReturnTitle_;
	int buttonConfig_;
	int imgConfigPad_;
	int imgConfigKey_;
	int buttonSetting_;

	int fontHandle_;
};

