#include <DxLib.h>
#include "UIGame.h"
#include "../Charactor/Player.h"
#include "../Charactor/Enemy/EnemyManager.h"
#include "../Charactor/Enemy/EnemyOgre.h"
#include "../../../Manager/InputManager.h"
#include "../../../Manager/ResourceManager.h"

namespace
{
	// フレーム画像全体に対する「ゲージ満タン領域」の比率
	// （元の 2172 x 724 のレイアウト基準。トリミングした場合はその画像に合わせて調整）
	constexpr float BAR_LEFT_RATIO = 416.0f / 2172.0f;
	constexpr float BAR_RIGHT_RATIO = 2005.0f / 2172.0f;
	constexpr float BAR_TOP_RATIO = 317.0f / 724.0f;
	constexpr float BAR_BOT_RATIO = 383.0f / 724.0f;
}

UIGame::UIGame(std::shared_ptr<Player> player, std::shared_ptr<EnemyManager> enemyManager)
	: 
	player_(player), 
	enemyManager_(enemyManager),
	imgHpBar_(),
	imgEnemyHpBar_(),
	imgHpFrame_(),
	imgHpBarSrc_(),
	imgEnemyHpBarSrc_(),
	imgSpBar_(),
	imgSpFrame_(),
	imgSpBarSrc_(),
	frameW_(),
	frameH_(),
	bossActive_(false)
{
}

UIGame::~UIGame(void)
{
}

void UIGame::Init(void)
{
	// UIで使用する画像やフォントのロードなどがあればここに記述
	imgHpBarSrc_ = resMng_.Load(ResourceManager::SRC::IMG_HP).handleId_;
	imgEnemyHpBarSrc_ = resMng_.Load(ResourceManager::SRC::IMG_ENEMY_HP).handleId_;
	imgHpFrame_ = resMng_.Load(ResourceManager::SRC::IMG_HP_FRAME).handleId_;

	imgSpBarSrc_ = resMng_.Load(ResourceManager::SRC::IMG_SP).handleId_;
	imgSpFrame_ = resMng_.Load(ResourceManager::SRC::IMG_SP_FRAME).handleId_;

	if (imgHpFrame_ != -1)
	{
		GetGraphSize(imgHpFrame_, &frameW_, &frameH_);
	}

	if (imgHpBarSrc_ != -1)
	{
		// 2172 x 724 の全体画像から、実際に緑バーが描かれている領域だけを切り出す
		imgHpBar_ = DerivationGraph(415, 319, 1178, 62, imgHpBarSrc_);
	}

	if (imgEnemyHpBarSrc_ != -1)
	{
		// 2172 x 724 の全体画像から、実際に緑バーが描かれている領域だけを切り出す
		imgEnemyHpBar_ = DerivationGraph(415, 319, 1178, 62, imgEnemyHpBarSrc_);
	}

	if (imgSpFrame_ != -1)
	{
		GetGraphSize(imgSpFrame_, &frameW_, &frameH_);
	}

	if (imgSpBarSrc_ != -1)
	{
		// 2172 x 724 の全体画像から、実際に緑バーが描かれている領域だけを切り出す
		imgSpBar_ = DerivationGraph(415, 319, 1178, 62, imgSpBarSrc_);
	}
}

void UIGame::Update(void)
{
	// UI側で毎フレーム監視・アニメーションさせる処理があればここに記述
	if (enemyManager_)
	{
		bossActive_ = false;
		for (const auto& enemy : enemyManager_->GetEnemies())
		{
			if (!enemy) continue;

			const auto* ogre = dynamic_cast<const EnemyOgre*>(enemy.get());
			if (ogre && ogre->IsBattleActive())
			{
				bossActive_ = true;
				break;
			}
		}
	}
}

void UIGame::Draw(void)
{
	// プレイヤーの体力を描画
	if (!player_)return;

	int playerHp = player_->GetHP();
	int playerHpMax = player_->GetHPMax();

	DrawHpGauge(10, -10, 420, playerHp, playerHpMax, false);

	// 簡易的なHPゲージの描画例
	//DrawBox(30, 60, 30 + playerHp * 2, 80, 0x00ff00, TRUE);
	//DrawBox(30, 60, 30 + playerHpMax * 2, 80, 0xffffff, FALSE); // 枠線

	int ultGage = player_->GetUltGage();
	int ultGageMax = player_->GetUltMax();

	DrawSpGauge(50, 40, 300, ultGage, ultGageMax);

	//DrawBox(25, 80, 25 + ultGage * 2, 90, 0xffff00, TRUE);
	//DrawBox(25, 80, 25 + ultGageMax * 2, 90, 0xffffff, FALSE); // 枠線

	VECTOR playerPos = player_->GetTransform().pos;
	//DrawFormatString(10, 120, 0xffffff, " %.1f %.1f %.1f", playerPos.x, playerPos.y, playerPos.z);

	// 敵の体力や数などを描画する場合
	if (!enemyManager_)return;

	for (const auto& enemy : enemyManager_->GetEnemies())
	{
		if (!enemy || enemy->IsDead() || !enemy->IsActive()) continue;

		if (bossActive_)
		{
			// 画面幅を取得して右上に配置（例：バー幅 420px、右端から 20px 余白、上端から 10px）
			int screenW = 0, screenH = 0;
			GetDrawScreenSize(&screenW, &screenH);

			const int bossBarWidth = 630;
			const int bossBarX = screenW - bossBarWidth - 20;
			const int bossBarY = -30;

			DrawHpGauge(bossBarX, bossBarY, bossBarWidth, enemy->GetHP(), enemy->GetHPMax(), true);
			break; // Ogreが1体の前提ならここで抜ける（複数体対応なら Y をずらす）
		}
	}

	int enemyCount = 0;
	for (const auto& enemy : enemyManager_->GetEnemies())
	{
		if (!enemy || enemy->IsDead() || !enemy->IsActive()) continue;

		enemyCount++;

		// Ogreは画面右上に専用HPバーを出すため、頭上ビルボードは描画しない
		if (enemy->GetEnemyType() == EnemyBase::ENEMY_TYPE::OGRE) continue;

		VECTOR enemyPos = enemy->GetTransform().pos;
		VECTOR headPos = VAdd(enemyPos, VGet(0.0f, 220.0f, 0.0f));

		DrawEnemyHpBillboard3D(headPos, 150.0f, enemy->GetHP(), enemy->GetHPMax());
	}

	//DrawFormatString(30, 100, 0xffffff, "残りの敵数 : %d", enemyCount);

	auto& ins = InputManager::GetInstance();

	/*if (GetJoypadNum() == 0)
	{
		DrawFormatString(900, 520, 0xffffff, "		ダッシュ : LShift");
		DrawFormatString(900, 540, 0xffffff, "			攻撃 : 右クリック");
		DrawFormatString(900, 560, 0xffffff, "		  パリィ : SPACE");
		DrawFormatString(900, 580, 0xffffff, "アイテムの取得 : F");
		DrawFormatString(900, 600, 0xffffff, "  メニュー画面 : ESC");
		DrawFormatString(900, 620, 0xffffff, "  アイテム画面 : B");
		DrawFormatString(900, 640, 0xffffff, "		　必殺技 : Q");
	}
	else
	{
		DrawFormatString(900, 520, 0xffffff, "		ダッシュ : RB");
		DrawFormatString(900, 540, 0xffffff, "			攻撃 : Y");
		DrawFormatString(900, 560, 0xffffff, "		  パリィ : B");
		DrawFormatString(900, 580, 0xffffff, "アイテムの取得 : X");
		DrawFormatString(900, 600, 0xffffff, "  メニュー画面 : START");
		DrawFormatString(900, 620, 0xffffff, "  アイテム画面 : LB + X");
		DrawFormatString(900, 640, 0xffffff, "		　必殺技 : LB + RB");
	}*/
}

void UIGame::DrawHpGauge(int x, int y, int drawWidth, int hp, int hpMax ,bool isBoss) const
{
	if (imgHpFrame_ == -1 || imgHpBar_ == -1 || imgEnemyHpBar_ == -1) return;

	// 元画像の比率（2172 x 724 = 3 : 1）に合わせて高さを算出
	const float srcW = 2172.0f;
	const float srcH = 724.0f;
	const float scale = static_cast<float>(drawWidth) / srcW;
	const int drawHeight = static_cast<int>(srcH * scale);

	// 枠＋黒背景を描画
	DrawExtendGraph(x, y, x + drawWidth, y + drawHeight, imgHpFrame_, TRUE);

	// HP割合（0.0f ～ 1.0f）を計算
	float rate = (hpMax > 0) ? (static_cast<float>(hp) / static_cast<float>(hpMax)) : 0.0f;
	rate = std::clamp(rate, 0.0f, 1.0f);

	if (rate > 0.0f)
	{
		// 元画像（2172 x 724）内でのゲージ満タン領域（x: 416～2005, y: 317～382）
		const int barLeft = x + static_cast<int>(416.0f * scale);
		const int barTop = y + static_cast<int>(317.0f * scale);
		const int barBottom = y + static_cast<int>(383.0f * scale);
		const int fullBarW = static_cast<int>((2005.0f - 416.0f) * scale);
		const int curBarW = static_cast<int>(fullBarW * rate);

		if (curBarW <= 0)return;
		if(isBoss)
		{
			DrawExtendGraph(barLeft, barTop, barLeft + curBarW, barBottom, imgEnemyHpBar_, TRUE);
		}
		else {
			DrawExtendGraph(barLeft, barTop, barLeft + curBarW, barBottom, imgHpBar_, TRUE);
		}
	}
}

void UIGame::DrawEnemyHpBillboard3D(const VECTOR& headPos, float worldWidth, int hp, int hpMax) const
{
	if (imgHpFrame_ == -1 || imgEnemyHpBar_ == -1 || frameW_ <= 0 || frameH_ <= 0) return;

	// 壁などのステージオブジェクトの奥に隠れるようにZバッファ判定を有効化
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);

	// フレーム画像をビルボード描画（中心基準 cx=0.5, cy=0.5）
	DrawBillboard3D(headPos, 0.5f, 0.5f, worldWidth, 0.0f, imgHpFrame_, TRUE);

	// HP割合（0.0f ～ 1.0f）に応じてゲージ中身を描画
	float rate = (hpMax > 0) ? (static_cast<float>(hp) / static_cast<float>(hpMax)) : 0.0f;
	rate = std::clamp(rate, 0.0f, 1.0f);

	if (rate > 0.0f)
	{
		// カメラのスクリーン上の「右方向」「上方向」「手前方向」を確実に取得
		VECTOR camRight = GetCameraRightVector();
		VECTOR camUp = GetCameraUpVector();
		VECTOR toCam = VSub(GetCameraPosition(), headPos);
		toCam = (VSize(toCam) > 0.001f) ? VNorm(toCam) : VGet(0.0f, 0.0f, -1.0f);

		// フレーム全体（worldWidth × worldHeight）内でのゲージ描画位置とサイズを計算
		const float worldHeight = worldWidth * (static_cast<float>(frameH_) / static_cast<float>(frameW_));
		const float barLeftOffsetX = (BAR_LEFT_RATIO - 0.5f) * worldWidth;
		const float fullBarWorldW = (BAR_RIGHT_RATIO - BAR_LEFT_RATIO) * worldWidth;
		const float curBarWorldW = fullBarWorldW * rate;
		const float barCenterYRatio = (BAR_TOP_RATIO + BAR_BOT_RATIO) * 0.5f;
		const float barOffsetY = (0.5f - barCenterYRatio) * worldHeight;
		const float barWorldH = (BAR_BOT_RATIO - BAR_TOP_RATIO) * worldHeight;

		// 左端位置を求め、Zファイティング防止のためカメラ手前側へ 1.5f だけ浮かせる
		VECTOR leftCenter = headPos;
		leftCenter = VAdd(leftCenter, VScale(camRight, barLeftOffsetX));
		leftCenter = VAdd(leftCenter, VScale(camUp, barOffsetY));
		leftCenter = VAdd(leftCenter, VScale(toCam, 1.5f));

		// 中身画像の中心位置を基準に、現在HP分の幅（curBarWorldW）でビルボード描画
		VECTOR barCenter = VAdd(leftCenter, VScale(camRight, curBarWorldW * 0.5f));
		const float halfW = curBarWorldW * 0.5f;
		const float halfH = barWorldH * 0.5f;

		DrawModiBillboard3D(
			barCenter,
			-halfW, halfH,
			halfW, halfH,
			halfW, -halfH,
			-halfW, -halfH,
			imgEnemyHpBar_,
			TRUE
		);
	}

	SetUseZBuffer3D(FALSE);
}

void UIGame::DrawSpGauge(int x, int y, int drawWidth, int sp, int spMax) const
{
	if (imgSpFrame_ == -1 || imgSpBar_ == -1) return;

	const float srcW = 2172.0f;
	const float srcH = 724.0f;
	const float scale = static_cast<float>(drawWidth) / srcW;
	const int drawHeight = static_cast<int>(srcH * scale);

	DrawExtendGraph(x, y, x + drawWidth, y + drawHeight, imgSpFrame_, TRUE);

	float rate = (spMax > 0) ? (static_cast<float>(sp) / static_cast<float>(spMax)) : 0.0f;
	rate = std::clamp(rate, 0.0f, 1.0f);

	if (rate > 0.0f)
	{
		// 元画像（2172 x 724）内でのゲージ満タン領域
		const int barLeft = x + static_cast<int>(416.0f * scale);
		const int barTop = y + static_cast<int>(317.0f * scale);
		const int barBottom = y + static_cast<int>(400.0f * scale);
		const int fullBarW = static_cast<int>((2005.0f - 316.0f) * scale);
		const int curBarW = static_cast<int>(fullBarW * rate);

		if (curBarW <= 0)return;
	
		DrawExtendGraph(barLeft, barTop, barLeft + curBarW, barBottom, imgSpBar_, TRUE);
		
	}
}

void UIGame::Release(void)
{
	// ロードした画像の削除など
	if (imgHpBar_ != -1) 
	{
		DeleteGraph(imgHpBar_);
		imgHpBar_ = -1;
	}

	if (imgHpBarSrc_ != -1) 
	{
		DeleteGraph(imgHpBarSrc_);
		imgHpBarSrc_ = -1;
	}

	if (imgEnemyHpBar_ != -1)
	{
		DeleteGraph(imgEnemyHpBar_);
		imgEnemyHpBar_ = -1;
	}

	if (imgEnemyHpBarSrc_ != -1) 
	{
		DeleteGraph(imgEnemyHpBarSrc_);
		imgEnemyHpBarSrc_ = -1;
	}

	if (imgHpFrame_ != -1)
	{
		DeleteGraph(imgHpFrame_);
		imgHpFrame_ = -1;
	}

	if (imgSpBar_ != -1)
	{
		DeleteGraph(imgSpBar_);
		imgSpBar_ = -1;
	}

	if (imgSpBarSrc_ != -1)
	{
		DeleteGraph(imgSpBarSrc_);
		imgSpBarSrc_ = -1;
	}

	if (imgSpFrame_ != -1)
	{
		DeleteGraph(imgSpFrame_);
		imgSpFrame_ = -1;
	}
}