#pragma once
#include "UIBase.h"
#include "../Charactor/Player.h"
#include "../Charactor/Enemy/EnemyManager.h"
#include <memory>

class UIGame : public UIBase
{
public:

	UIGame(std::shared_ptr<Player> player, std::shared_ptr<EnemyManager> enemyManager);
	~UIGame(void) override;

	void Init(void) override;
	void Update(void) override;
	void Draw(void) override;
	void Release(void) override;

private:

	std::shared_ptr<Player> player_;
	std::shared_ptr<EnemyManager> enemyManager_;

	bool bossActive_;
	int imgHpBar_;
	int imgEnemyHpBar_;
	int imgHpFrame_;
	int imgHpBarSrc_;
	int imgEnemyHpBarSrc_;

	int imgSpBar_;
	int imgSpFrame_;
	int imgSpBarSrc_;

	int frameW_;      // フレーム画像の元幅
	int frameH_;      // フレーム画像の元高さ

	// 指定位置・指定幅でHPバーを描画する共通ヘルパ
	void DrawHpGauge(int x, int y, int drawWidth, int hp, int hpMax, bool isBoss) const;

	// 敵頭上のHPバーを3Dビルボードで描画（壁などの奥ではZバッファにより隠れる）
	void DrawEnemyHpBillboard3D(const VECTOR& headPos, float worldWidth, int hp, int hpMax) const;

	void DrawSpGauge(int x, int y, int drawWidth, int sp, int spMax) const;
};