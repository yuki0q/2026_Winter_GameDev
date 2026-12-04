#pragma once
#include "SceneBase.h"
#include "../Application.h"
#include "../Object/Common/Transform.h"
#include "../Object/Common/AnimationController.h"

class GameOverScene : public SceneBase
{
public:

	enum class ANIM_TYPE
	{
		RUN,
		MAX,
	};

	// コンストラクタ
	GameOverScene(void);

	// デストラクタ
	~GameOverScene(void) override;

	// 初期化
	void Init(void) override;

	// 更新
	void Update(void) override;

	// 描画
	void Draw(void) override;

	// 解放
	void Release(void) override;

private:

	int imgGameOver_;
	int imgGameOverLogo_;
	int imgReTitleButton_;
	int imgRetryButton_;
	int imgExitButton_;

	// 選択枠の移動
	int select_;
	int count_;

	bool isStickUpOld;
	bool isStickDownOld;

};