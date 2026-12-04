#pragma once
#include "SceneBase.h"
#include <string>
#include <vector>
#include <map>
#include <functional>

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

	// 選択枠の移動
	int select_;
	int count_;
	bool isStickUpOld;
	bool isStickDownOld;

	bool introWindow_;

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

	int fontHandle_;
};

