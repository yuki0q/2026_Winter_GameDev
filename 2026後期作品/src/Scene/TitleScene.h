#pragma once
#include "SceneBase.h"
#include "../Application.h"
#include "../Object/Common/Transform.h"
#include "../Object/Common/AnimationController.h"

class UISetting;

class TitleScene : public SceneBase
{

public:

	enum class ANIM_TYPE
	{
		RUN,
		MAX,
	};

	// コンストラクタ
	TitleScene(void);

	// デストラクタ
	~TitleScene(void) override;

	// 初期化
	void Init(void) override;

	// 更新
	void Update(void) override;

	// 描画
	void Draw(void) override;

	// 解放
	void Release(void) override;

private:

	static constexpr int IMG_TITLE_POS_Y = 260;
	static constexpr int IMG_TITLE_POS_X = 640;

	static constexpr int IMG_PUSH_SPACE_POS_Y = 410;
	static constexpr int IMG_PUSH_SPACE_POS_X = 640;

	static constexpr VECTOR SPHERE_PLANET_DEFAULT_POS = { -250.0f, -100.0f, -100.0f };

	static constexpr VECTOR SPHERE_PLANET_DEFAULT_SCALE = { 0.7f,0.7f,0.7f };

	static constexpr VECTOR SPHERE_PLANET_ROT = { 90.0f + DX_PI_F / 180.0f,0.0f,0.0f };

	static constexpr VECTOR BLUE_DEFAULT_POS = { -180.0f, -160.0f, -120.0f };
	static constexpr VECTOR RED_DEFAULT_POS = { 180.0f, -160.0f, -120.0f };

	static constexpr VECTOR PLAYER_DEFAULT_SCALE = { 1.2f,1.2f,1.2f };

	AnimationController* animController_;
	std::unique_ptr<UISetting> settingUI_;

	int imgTitle_;
	int imgPushSpace_;
	int imgTitleLogo_;
	int imgStartButton_;
	int imgSettingButton_;
	int imgExitButton_;

	// 選択枠の移動
	int select_;
	int count_;

	bool isStickUpOld;
	bool isStickDownOld;

	// 操作説明ウィンドウのフラグ
	bool introWindow_;
	bool window_;
};
