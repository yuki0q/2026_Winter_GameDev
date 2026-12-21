#include <DxLib.h>
#include <EffekseerForDXLib.h>
#include "../Manager/SceneManager.h"
#include "../Manager/InputManager.h"
#include "../Manager/Camera.h"
#include "../Manager/ResourceManager.h"
#include "../Manager/SoundManager.h"
#include "../Manager/Resource.h"
#include "../Object/Actor/Stage.h"
#include "../Object/Collider/ColliderBase.h"
#include "../Object/Collider/ColliderCapsule.h"
#include "../Object/Actor/Charactor/Player.h"
#include "../Object/Actor/Charactor/Enemy/EnemyManager.h"
#include "../Object/Actor/Charactor/Enemy/EnemyAlter.h"
#include "../Object/Actor/Charactor/Enemy/EnemyOgre.h"
#include "../Object/Actor/Charactor/Enemy/EnemyDataTable.h"
#include "../Object/Actor/Weapon/WeaponManager.h"
#include "../Object/Actor/Item/ItemManager.h"
#include "../Object/Actor/Item/ItemHpPotion.h"
#include "../Object/Actor/UI/UIGame.h"
#include "../Object/Actor/UI/UISetting.h"
#include "../Object/Actor/Projectile/ProjectileManager.h"
#include "../Application.h"
#include "../Effect/EffekseerEffect.h"
#include "../Utility/MemoryProbe.h"
#include "GameScene.h"

namespace
{
	// 敵の攻撃範囲
	const float NEAREST_ENEMY_RANGE = 200.0f;

	const int   HITSTOP_FRAME = 10;

	// パリィ成功時の画面揺れ
	const float SHAKE_POWER_MAX = 0.008f;

	// プレイヤーを中心とした範囲の広さ
	const float SHADOWMAP_RANGE = 800.0f;

	// 2つのカプセルコライダがヒットしたおおよその位置を求める
	VECTOR CalcCapsuleHitPos(const ColliderCapsule* attackerCol, const ColliderCapsule* defenderCol)
	{
		if (attackerCol && defenderCol)
		{
			VECTOR a = attackerCol->GetCenter();
			VECTOR b = defenderCol->GetCenter();
			return VScale(VAdd(a, b), 0.5f);
		}
		if (defenderCol)
		{
			return defenderCol->GetCenter();
		}
		if (attackerCol)
		{
			return attackerCol->GetCenter();
		}
		return { 0.0f, 0.0f, 0.0f };
	}
}

GameScene::GameScene(void)
	:
	stageShadowMapHandle_(0),
	dynamicShadowMapHandle_(0),
	SceneBase(),
	image3(0),
	image2(0),
	image1(0),
	imgBack_(0),
	imgWin_(0),
	hitStopTimer_(0),
	prevAttackHit_(false),
	hasEnemy_(false),
	isGoldSpawned_(false)
{
}

GameScene::~GameScene(void)
{
	player_ = nullptr;
	stage_ = nullptr;
	enemyManager_ = nullptr;
	itemManager_ = nullptr;
}

void GameScene::Init(void)
{
	EffekseerEffect::CreateInstance();
	if (auto* eff = EffekseerEffect::GetInstance())
	{
		eff->Init();
	}

	// ゲーム開始時に全敵リソースを事前読み込み
	PreloadAllEnemyResources();

	player_ = std::make_shared<Player>();
	player_->Init();

	// 斬撃（飛び道具）
	projectileManager_ = std::make_shared<ProjectileManager>();
	projectileManager_->Init();
	player_->SetOnFireSlash([this](const VECTOR& pos, const VECTOR& dir)
		{
			sceMng_.GetCamera()->EndFrontView();

			projectileManager_->SpawnSlash(pos, dir);

			// 斬撃を飛ばした時のイベントカメラ
			sceMng_.GetCamera()->StartEventShot(Camera::EVENT_SHOT::SLASH);
		});

	enemyManager_ = std::make_shared<EnemyManager>();
	enemyManager_->Init();

	enemyManager_->SpawnFromCsv(player_);

	// 魔法を撃つ敵（Wizard）が発射した時に、飛び道具を生成する
	enemyManager_->SetOnEnemyFireMagic(
		[this](const VECTOR& pos, const VECTOR& dir, int damage, const EnemyMagicParam& param)
		{
			projectileManager_->SpawnMagic(pos, dir, damage, param);
		});

	// EnemyAlter を倒すたびに回復薬をドロップ
	enemyManager_->SetOnEnemyDead(
		[this](EnemyBase::ENEMY_TYPE type, const VECTOR& pos)
		{
			if (!itemManager_) return;
			itemManager_->DropFromEnemy(EnemyBase::TypeToName(type), pos);
		});

	// 条件を満たして途中から出現する敵（Ogre など）を、プレイヤーの衝突対象にも登録する
	enemyManager_->SetOnEnemyAppear(
		[this](const std::shared_ptr<EnemyBase>& enemy)
		{
			player_->AddHitCollider(enemy->GetOwnCollider(
				static_cast<int>(CharactorBase::COLLIDER_TYPE::CAPSULE)));
		});

	hasEnemy_ = !enemyManager_->GetEnemies().empty();
	isGoldSpawned_ = false;

	itemManager_ = std::make_shared<ItemManager>();
	itemManager_->Init();

	itemManager_->SpawnFromCsv("START");

	stage_ = std::make_unique<Stage>();
	stage_->Init();

	const ColliderBase* stageCollider =
		stage_->GetOwnCollider(static_cast<int>(Stage::COLLIDER_TYPE::MODEL));

	// ステージモデルのコライダーをプレイヤーに登録
	player_->AddHitCollider(stageCollider);
	enemyManager_->AddHitCollider(stageCollider);

	// エネミーのコライダーをプレイヤーに登録
	for (auto& enemy : enemyManager_->GetEnemies())
	{
		player_->
			AddHitCollider(enemy->GetOwnCollider(static_cast<int>
				(CharactorBase::COLLIDER_TYPE::CAPSULE)));
	}

	// プレイヤーのコライダーをエネミーに登録
	enemyManager_->
		AddHitCollider(player_->GetOwnCollider(static_cast<int>
			(CharactorBase::COLLIDER_TYPE::CAPSULE)));


	for (auto& enemy : enemyManager_->GetEnemies())
	{
		// 例：stage（Stage*）と enemy（std::shared_ptr<EnemyBase> または EnemyBase*）がある場合
		if (stage_ != nullptr && enemy != nullptr)
		{
			enemy->SetWaypointGraph(&stage_->GetWaypointGraph());
		}
	}

	// 追従カメラモードに変更
	Camera* camera = sceMng_.GetCamera();
	camera->SetFollow(&player_->GetTransform());
	camera->ChangeMode(Camera::MODE::FOLLOW);
	camera->AddHitCollider(stageCollider);

	// シャドウマップハンドルの作成
	stageShadowMapHandle_ = MakeShadowMap(2048, 2048);
	SetShadowMapLightDirection(stageShadowMapHandle_, SceneManager::LIGHT_DIRECTION);

	SetShadowMapDrawArea(stageShadowMapHandle_,
		VGet(-8000.0f, -500.0f, -8000.0f),
		VGet(8000.0f, 2000.0f, 8000.0f));

	if (stage_ != nullptr)
	{
		ShadowMap_DrawSetup(stageShadowMapHandle_);
		stage_->Draw();
		ShadowMap_DrawEnd();
	}

	// 動的キャラ用シャドウマップ（プレイヤー周辺に追従）
	dynamicShadowMapHandle_ = MakeShadowMap(1024, 1024);
	SetShadowMapLightDirection(dynamicShadowMapHandle_, SceneManager::LIGHT_DIRECTION);
	SetShadowMapDrawArea(dynamicShadowMapHandle_,
		VGet(-SHADOWMAP_RANGE, -200.0f, -SHADOWMAP_RANGE),
		VGet(SHADOWMAP_RANGE, 1000.0f, SHADOWMAP_RANGE));

	// 必要なサウンドをロード
	SoundManager::GetInstance()->LoadSceneSound(LoadScene::GAME);

	// BGMを再生（自動でループ再生されます）
	SoundManager::GetInstance()->PlayBGM(SoundID::BGM_GAME);
	SoundManager::GetInstance()->SetBgmVolume(160); 

	gameUI_ = std::make_unique<UIGame>(player_, enemyManager_);
	gameUI_->Init();

	/*MEM_LOG("after DxLib_Init");
	MEM_LOG("after Stage");
	MEM_LOG("after Player");
	MEM_LOG("after Enemies");*/
}

void GameScene::Update(void)
{
	stage_->Update();

	// バッグ操作。開いている間はゲーム内の更新を止める
	if (itemManager_)
	{
		const bool wasBagOpen = itemManager_->IsBagOpen();
		itemManager_->UpdateBag(player_);

		// 開いている間、および開閉したフレームは、以降の更新（ポーズ判定を含む）を行わない
		if (wasBagOpen || itemManager_->IsBagOpen())
		{
			return;
		}
	}

	if (hitStopTimer_ > 0)
	{
		// ヒットストップ中はタイマーを減らすのみで、
		// プレイヤーや敵の Update、および Collision は実行しない
		hitStopTimer_--;

		// 残りフレームに比例して減衰させる(0になれば揺れも止まる)
		float rate = static_cast<float>(hitStopTimer_) / HITSTOP_FRAME;
		//sceMng_.SetShakePower(SHAKE_POWER_MAX * rate);
	}
	else
	{
		//sceMng_.SetShakePower(0.0f);

		bool isEnemyPreAttacking = false;

		// 一定範囲（例: 300.0f 以内）に攻撃前の敵がいるか走査
		for (auto& enemy : enemyManager_->GetEnemies())
		{
			if (!enemy || enemy->IsDead()) continue;

			if (enemy->GetCurrentState() != EnemyBase::STATE::PREV_ATTACK)continue;
			
			// プレイヤーとの距離が近ければ警告対象とする
			VECTOR diff = VSub(enemy->GetTransform().pos, player_->GetTransform().pos);
			if (VDot(diff, diff) < (NEAREST_ENEMY_RANGE * NEAREST_ENEMY_RANGE))
			{
				isEnemyPreAttacking = true;
				break;
			}
		}

		// プレイヤーに警告状態を伝える
		player_->SetWarning(isEnemyPreAttacking);

		const bool isRoaring = enemyManager_ ? enemyManager_->IsAnyOgreRoaring() : false;
		if (player_)
		{
			player_->SetEventLocked(isRoaring);
		}

		// 通常時の更新処理
		player_->Update();
		enemyManager_->Update();
		itemManager_->Update();
		projectileManager_->Update();

		Collision();
	}

	if (gameUI_)
	{
		gameUI_->Update();
	}

	if (enemyManager_)
	{
		bool isOgreBattle = false;
		for (const auto& enemy : enemyManager_->GetEnemies())
		{
			if (!enemy) continue;

			const auto* ogre = dynamic_cast<const EnemyOgre*>(enemy.get());
			if (ogre && ogre->IsBattleActive())
			{
				isOgreBattle = true;
				break;
			}
		}

		auto* sound = SoundManager::GetInstance();
		if (sound)
		{
			sound->PlayBGM(isOgreBattle ? SoundID::BGM_BATTLE : SoundID::BGM_GAME);
			sound->SetBgmVolume(160);
		}
	}

	if (player_ && player_->GetDead())
	{
		sceMng_.ChangeScene(SceneManager::SCENE_ID::GAMEOVER);
		return;
	}

	// すべての敵を倒したら ItemGold を出現させる（1回だけ）
	if (hasEnemy_ && !isGoldSpawned_ &&
		enemyManager_ && enemyManager_->IsAllEnemyDead())
	{
		itemManager_->SpawnFromCsv("CLEAR");
		isGoldSpawned_ = true;
	}

	// ItemGold を取得したらクリアシーンへ切り替え
	if (itemManager_ && itemManager_->IsGoldCollected())
	{
		sceMng_.ChangeScene(SceneManager::SCENE_ID::CLEAR);
		return;
	}

	// シーン遷移
	auto& ins = InputManager::GetInstance();

	/*if (ins.IsTrgDown(KEY_INPUT_Q))
	{
		player_->AddUltGage(1000);
	}*/

	bool IsPause = ins.IsActionTrgDown(InputManager::ACTION::PAUSE);
	if (!IsPause)
	{
		return;
	}

	SoundManager::GetInstance()->PlaySE(SoundID::SE_WINDOW);
	sceMng_.ChangeScene(SceneManager::SCENE_ID::PAUSE);
}

void GameScene::Draw(void)
{
	// デバッグ用
	DrawFormatString(10, 10, 0xffffff, "ゲームシーン");
	
	if (player_)
	{
		VECTOR playerPos = player_->GetTransform().pos;

		VECTOR minPos = VGet(playerPos.x - SHADOWMAP_RANGE, playerPos.y - 200.0f, playerPos.z - SHADOWMAP_RANGE);
		VECTOR maxPos = VGet(playerPos.x + SHADOWMAP_RANGE, playerPos.y + 1000.0f, playerPos.z + SHADOWMAP_RANGE);

		// シャドウマップへの描画の準備
		// 動くオブジェクトのシャドウマップのみ毎フレーム更新
		SetShadowMapDrawArea(dynamicShadowMapHandle_, minPos, maxPos);

		ShadowMap_DrawSetup(dynamicShadowMapHandle_);
		player_->Draw();
		if (enemyManager_) enemyManager_->DrawInRange(playerPos, SHADOWMAP_RANGE);
		if (itemManager_) itemManager_->DrawInRange(playerPos, SHADOWMAP_RANGE);
		// シャドウマップへの描画を終了
		ShadowMap_DrawEnd();
	}

	//// シャドウマップへの描画の準備
	//// 動くオブジェクトのシャドウマップのみ毎フレーム更新
	//ShadowMap_DrawSetup(dynamicShadowMapHandle_);
	//if (player_) player_->Draw();
	//if (enemyManager_) enemyManager_->Draw();
	//if (itemManager_) itemManager_->Draw();
	//// シャドウマップへの描画を終了
	//ShadowMap_DrawEnd();
	
	// 複数スロットにシャドウマップをセットして全体に影を付ける
	SetUseShadowMap(0, stageShadowMapHandle_);
	SetUseShadowMap(1, dynamicShadowMapHandle_);

	if (stage_) stage_->Draw();
	if (player_) player_->Draw();
	if (enemyManager_) enemyManager_->Draw();
	if (projectileManager_) projectileManager_->Draw();
	if (itemManager_) itemManager_->Draw();

	// シャドウマップの設定を解除
	SetUseShadowMap(0, -1);
	SetUseShadowMap(1, -1);

	// 3Dの奥行き判定を一時的に無効化する
	SetUseZBuffer3D(FALSE);
	SetWriteZBuffer3D(FALSE);

	// 終わったら3D用に設定を戻す
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(TRUE);

	// 3D描画が終わったあとの2D描画フェーズでUIを描画する
	if (gameUI_)
	{
		gameUI_->Draw();
	}

	// バッグ画面（UIの上に重ねる）
	if (itemManager_)
	{
		itemManager_->DrawPickupPrompt();
		itemManager_->DrawPickupMessages();
		itemManager_->DrawBag();
	}
	//TestDrawShadowMap(shadowMapHandle_, 0, 0, 300, 300);
}

void GameScene::Release(void)
{
	if (gameUI_)
	{
		gameUI_->Release();
		gameUI_.reset();
	}

	if (stageShadowMapHandle_ != -1)
	{
		DeleteShadowMap(stageShadowMapHandle_);
		stageShadowMapHandle_ = -1;
	}

	if (dynamicShadowMapHandle_ != -1)
	{
		DeleteShadowMap(dynamicShadowMapHandle_);
		dynamicShadowMapHandle_ = -1;
	}

	stage_->Release();
	player_->Release();
	enemyManager_->Release();
	itemManager_->Release();

	if (projectileManager_) { projectileManager_->Release(); }

	SoundManager::GetInstance()->StopBGM();
	SoundManager::GetInstance()->DeleteSceneSound(LoadScene::GAME);

	if (auto* eff = EffekseerEffect::GetInstance())
	{
		eff->Release();
	}
	EffekseerEffect::DeleteInstance();
}

void GameScene::Collision(void)
{
	CollisionPlayerAndEnemy();
	CollisionEnemyAndEnemy();
	CollisionWeaponToEnemy();
	CollisionEnemyToPlayer();
	CollisionParry();

	projectileManager_->CollisionToEnemies(enemyManager_->GetEnemies());

	if (itemManager_)
	{
		itemManager_->CheckCollection(player_);
	}

	// 敵の魔法とプレイヤーの当たり判定
	for (const auto& hit : projectileManager_->CollisionToPlayer(player_))
	{
		if (hit.isParried)
		{
			EffekseerEffect::GetInstance()->FireLightEffect(
				hit.pos, { 7.0f, 7.0f, 7.0f }, { 0.0f, 0.0f, 0.0f });
			hitStopTimer_ = HITSTOP_FRAME;
			SoundManager::GetInstance()->PlaySE(SoundID::SE_PARY);
		}
		else
		{
			// 近接攻撃と同じく、受けたダメージ分だけ必殺技ゲージを増やす
			player_->AddUltGage(hit.damage);
		}
	}
}

void GameScene::CollisionWeaponToEnemy(void)
{
	// 今有効な攻撃判定（武器、または蹴りなどの体の部位）
	// 判定が出ていない間は、ヒットの履歴を消して何もしない
	const ColliderBase* attackCollider = player_->GetActiveAttackCollider();

	if (!attackCollider)
	{
		prevHit_.clear();
		return;
	}

	if (prevHit_.empty())
	{
		// 半径以内にいる最も近い敵を探す
		auto nearestEnemy = GetNearestEnemy(NEAREST_ENEMY_RANGE);
		if (nearestEnemy)
		{
			player_->LookAt(nearestEnemy->GetTransform().pos);
		}
	}

	const ColliderCapsule* weaponCapsule =
		dynamic_cast<const ColliderCapsule*>(attackCollider);

	if (!weaponCapsule)
	{
		return;
	}

	// 今フレームで武器と接触している敵を一時的に記録する
	std::set<const void*> currentHitEnemies;

	for (auto& enemy : enemyManager_->GetEnemies())
	{
		if (!enemy || enemy->IsDead() || !enemy->IsActive())continue;

		// 敵のポインタをキーとして、今回の攻撃ですでにヒットしているかチェック
		const void* enemyPtr = static_cast<const void*>(enemy.get());

		// 敵のカプセルコライダを取得
		const ColliderCapsule* enemyCapsule =
			dynamic_cast<const ColliderCapsule*>(
				enemy->GetOwnCollider(static_cast<int>(CharactorBase::COLLIDER_TYPE::CAPSULE)));

		// 武器コライダと敵コライダが衝突しているか判定
		if (!enemyCapsule || !weaponCapsule->IsHit(enemyCapsule)) continue;

		// 今フレームで当たっているリストに追加
		currentHitEnemies.insert(enemyPtr);

		// 「前フレームのリストに入っていなかった」場合のみダメージを与える
		if (prevHit_.find(enemyPtr) != prevHit_.end()) continue;

		// 武器の判定なら武器のダメージ、体の部位（蹴りなど）なら player_hit.csv のダメージ
		const int damage = player_->CalcAttackDamage(player_->GetAttackBaseDamage());

		enemy->OnDamage(damage, player_->GetTransform().pos);
		player_->AddUltGage(damage);

		const VECTOR hitPos = CalcCapsuleHitPos(weaponCapsule, enemyCapsule);
		enemy->OnDamage(damage, player_->GetTransform().pos);
		player_->AddUltGage(damage);

		if (auto* eff = EffekseerEffect::GetInstance())
		{
			eff->HitEffect(hitPos, { 15.0f, 15.0f, 15.0f }, { 0.0f, 0.0f, 0.0f });
		}

	}
	// 次のフレームのために、今フレームの接触状態を「前フレームの履歴」として保存する
	prevHit_ = currentHitEnemies;
}

void GameScene::CollisionEnemyToPlayer(void)
{
	if (player_->IsParry()) return;

	bool isAnyEnemyHittingNow = false;

	for (auto& enemy : enemyManager_->GetEnemies())
	{
		if (!enemy || enemy->IsDead() || !enemy->IsActive() || !enemy->IsAttackColliderEnable())continue;
		
			const ColliderBase* enemyAttackCol = enemy->GetAttackCollider();
			if (!enemyAttackCol) continue;

			const ColliderCapsule* enemyAttackCapsule = dynamic_cast<const ColliderCapsule*>(enemyAttackCol);
			if (!enemyAttackCapsule) continue;

			// プレイヤーのカプセルコライダを取得
			const ColliderCapsule* playerCapsule = dynamic_cast<const ColliderCapsule*>(
				player_->GetOwnCollider(static_cast<int>(CharactorBase::COLLIDER_TYPE::CAPSULE))
				);

			if (!enemyAttackCapsule || !playerCapsule || !enemyAttackCapsule->IsHit(playerCapsule)) continue;
				isAnyEnemyHittingNow = true;

			// 「前フレームのリストに入っていなかった」場合のみダメージを与える
			if (!isAnyEnemyHittingNow || prevAttackHit_) continue;
			player_->OnDamage(enemy->CalcAttackDamage(), enemy->GetTransform().pos);

			player_->AddUltGage(enemy->CalcAttackDamage());

			const VECTOR hitPos = CalcCapsuleHitPos(enemyAttackCapsule, playerCapsule);
			player_->OnDamage(enemy->CalcAttackDamage(), enemy->GetTransform().pos);
			player_->AddUltGage(enemy->CalcAttackDamage());

			if (auto* eff = EffekseerEffect::GetInstance())
			{
				eff->HitEffect(hitPos, { 15.0f, 15.0f, 15.0f }, { 0.0f, 0.0f, 0.0f });
			}
		
	}
	// 状態を更新
	prevAttackHit_ = isAnyEnemyHittingNow;
}

void GameScene::CollisionPlayerAndEnemy(void)
{
	// プレイヤーのカプセルコライダを取得
	const ColliderCapsule* playerCapsule = dynamic_cast<const ColliderCapsule*>(
		player_->GetOwnCollider(static_cast<int>(CharactorBase::COLLIDER_TYPE::CAPSULE))
		);

	if (!playerCapsule) return;

	VECTOR playerPos = player_->GetTransform().pos;

	for (auto& enemy : enemyManager_->GetEnemies())
	{
		if (!enemy || enemy->IsDead() || !enemy->IsActive()) continue;

		// 敵のカプセルコライダを取得
		const ColliderCapsule* enemyCapsule = dynamic_cast<const ColliderCapsule*>(
			enemy->GetOwnCollider(static_cast<int>(CharactorBase::COLLIDER_TYPE::CAPSULE))
			);

		if (!enemyCapsule) continue;

		// カプセル同士が衝突（接触）しているか判定
		if (!playerCapsule->IsHit(enemyCapsule))
		{
			continue;
		}

		// 簡易かつ安定したカプセル間のめり込み防止（XZ平面での中心間距離ベースの押し戻し）
		VECTOR playerCenter = playerCapsule->GetCenter();
		VECTOR enemyCenter = enemyCapsule->GetCenter();

		// 2者間の高低差を無視して水平方向（XZ）のベクトルを計算
		VECTOR diff = VSub(playerCenter, enemyCenter);
		diff.y = 0.0f;
		float dist = VSize(diff);

		// お互いの半径の合計
		float minDistance = playerCapsule->GetRadius() + enemyCapsule->GetRadius();

		// 実際にめり込んでいる距離
		float overlap = minDistance - dist;

		if (overlap > 0.0f && dist > 0.0001f)
		{
			// 押し戻し方向の正規化ベクトル
			VECTOR pushDir = VScale(diff, 1.0f / dist);

			// お互いに半分ずつ押し戻す（またはプレイヤー側・敵側の移動量に応じて配分）
			float halfOverlap = overlap * 0.5f;

			// プレイヤーの位置を押し戻す
			playerPos = VAdd(playerPos, VScale(pushDir, halfOverlap));
			player_->SetPosition(playerPos);

			// 敵の位置を反対方向に押し戻す
			VECTOR enemyPos = enemy->GetTransform().pos;
			enemyPos = VSub(enemyPos, VScale(pushDir, halfOverlap));
			enemy->SetPosition(enemyPos);
		}
	}
}

void GameScene::CollisionEnemyAndEnemy(void)
{
	auto& enemies = enemyManager_->GetEnemies();
	size_t size = enemies.size();

	// すべての敵の組み合わせをチェック
	for (size_t i = 0; i < size; ++i)
	{
		auto& enemyA = enemies[i];
		if (!enemyA || enemyA->IsDead() || !enemyA->IsActive()) continue;

		const ColliderCapsule* capsuleA = dynamic_cast<const ColliderCapsule*>(
			enemyA->GetOwnCollider(static_cast<int>(CharactorBase::COLLIDER_TYPE::CAPSULE))
			);
		if (!capsuleA) continue;

		for (size_t j = i + 1; j < size; ++j)
		{
			auto& enemyB = enemies[j];
			if (!enemyB || enemyB->IsDead() || !enemyB->IsActive()) continue;

			const ColliderCapsule* capsuleB = dynamic_cast<const ColliderCapsule*>(
				enemyB->GetOwnCollider(static_cast<int>(CharactorBase::COLLIDER_TYPE::CAPSULE))
				);
			if (!capsuleB) continue;

			// 敵同士のカプセルがヒットしているか判定
			if (!capsuleA->IsHit(capsuleB)) continue;

			// 座標は毎回 Transform から取得する
			// （同じフレームで前の組み合わせにより押し戻された結果を反映するため）
			VECTOR posA = enemyA->GetTransform().pos;
			VECTOR posB = enemyB->GetTransform().pos;

			// 高低差を無視して水平方向（XZ）の距離で判定
			VECTOR diff = VSub(posA, posB);
			diff.y = 0.0f;
			float dist = VSize(diff);

			// お互いの半径の合計と、実際にめり込んでいる距離
			float minDistance = capsuleA->GetRadius() + capsuleB->GetRadius();
			float overlap = minDistance - dist;
			if (overlap <= 0.0f) continue;

			// 押し戻し方向（B→A）。座標が完全に一致している場合は固定方向に逃がす
			VECTOR pushDir = { 1.0f, 0.0f, 0.0f };
			if (dist > 0.0001f)
			{
				pushDir = VScale(diff, 1.0f / dist);
			}

			float halfOverlap = overlap * 0.5f;

			// 敵Aは B から遠ざかる方向へ
			enemyA->SetPosition(VAdd(posA, VScale(pushDir, halfOverlap)));

			// 敵Bは反対方向（A から遠ざかる方向）へ
			enemyB->SetPosition(VSub(posB, VScale(pushDir, halfOverlap)));
		}
	}
}

void GameScene::CollisionParry(void)
{
	// プレイヤーがパリィ中でなければ何もしない
	if (!player_->IsParry()) return;

	VECTOR effectPos = player_->GetTransform().pos; // デフォルト（プレイヤーの位置）

	VECTOR effectRot = { 0.0f, 0.0f, 0.0f }; // 必要に応じた角度（ラジアン）

	// 半径以内にいる最も近い敵を探す
	auto nearestEnemy = GetNearestEnemy(NEAREST_ENEMY_RANGE);
	if (nearestEnemy)
	{
		player_->LookAt(nearestEnemy->GetTransform().pos);
	}

	for (auto& enemy : enemyManager_->GetEnemies())
	{
		// 敵の攻撃判定があるのかを判定
		if (!enemy || enemy->IsDead() || !enemy->IsActive() || !enemy->IsAttackColliderEnable()) continue;

			const ColliderBase* enemyAttackCol = enemy->GetAttackCollider();
			if (!enemyAttackCol) continue;

			const ColliderCapsule* enemyAttackCapsule = dynamic_cast<const ColliderCapsule*>(enemyAttackCol);
			if (!enemyAttackCapsule) continue;

			// プレイヤーのカプセルコライダ（またはパリィ専用コライダ）を取得
			const ColliderCapsule* playerCapsule = dynamic_cast<const ColliderCapsule*>(
				player_->GetOwnCollider(static_cast<int>(CharactorBase::COLLIDER_TYPE::CAPSULE))
				);

			// 敵の攻撃コライダとプレイヤーが接触しているか判定
			if (!enemyAttackCapsule || !playerCapsule || !enemyAttackCapsule->IsHit(playerCapsule)) continue;

			// 敵の攻撃判定を即座にオフにする
			enemy->SetAttackColliderEnable(false);

			// 敵をひるませる
			enemy->OnDamage(0, player_->GetTransform().pos);

			player_->ClearParry();

			// 左手の武器（盾）のコライダから座標を取得する
			auto leftWeapon = player_->weaponManager_->GetWeapon(WEAPON_SLOT::LEFT_HAND);
			if (leftWeapon)
			{
				const ColliderBase* leftCol = leftWeapon->GetCollider();
				if (!leftCol) continue;

				const ColliderCapsule* leftCapsule = dynamic_cast<const ColliderCapsule*>(leftCol);
				if (leftCapsule)
				{
					// 左手武器（盾）のカプセルコライダの中心座標を取得
					effectPos = leftCapsule->GetCenter();
				}
			}

			// 敵の攻撃コライダ（または敵の中心）の座標を取得
			VECTOR enemyPos = enemyAttackCapsule->GetCenter();

			// 盾から敵へ向かう方向ベクトルを計算
			VECTOR dir = VSub(enemyPos, effectPos);

			// 方向ベクトルからY軸（水平）とX軸（上下）の回転角（ラジアン）を算出
			float rotY = atan2f(dir.x, dir.z);
			float distXZ = sqrtf(dir.x * dir.x + dir.z * dir.z);
			float rotX = -atan2f(dir.y, distXZ);

			VECTOR effectScl = { 7.0f, 7.0f, 7.0f };
			VECTOR effectRot = { rotX, rotY, 0.0f };

			// 取得した座標にエフェクトを発生させる
			EffekseerEffect::GetInstance()->FireLightEffect(effectPos, effectScl, effectRot);
			SoundManager::GetInstance()->PlaySE(SoundID::SE_PARY);

			// パリィ成功時に画面を揺らす
			//sceMng_.SetShakePower(SHAKE_POWER_MAX);

			// ヒットストップ
			hitStopTimer_ = HITSTOP_FRAME;

			// パリィ成功のイベントカメラ
			sceMng_.GetCamera()->StartEventShot(Camera::EVENT_SHOT::PARRY);

			break; // 1回のフレームで1つの敵の攻撃をパリィしたらループを抜ける
	}
}

std::shared_ptr<EnemyBase> GameScene::GetNearestEnemy(float maxDistance)
{
	std::shared_ptr<EnemyBase> nearestEnemy = nullptr;
	float minDistSq = maxDistance * maxDistance; // 判定距離の二乗
	VECTOR playerPos = player_->GetTransform().pos;

	for (auto& enemy : enemyManager_->GetEnemies())
	{
		if (!enemy || enemy->IsDead() || !enemy->IsActive()) continue;

		VECTOR diff = VSub(enemy->GetTransform().pos, playerPos);
		diff.y = 0.0f;
		float distSq = VDot(diff, diff);

		if (distSq < minDistSq)
		{
			minDistSq = distSq;
			nearestEnemy = enemy;
		}
	}
	return nearestEnemy;
}

void GameScene::PreloadAllEnemyResources(void)
{
	EnemyDataTable::Load();

	auto& resMng = ResourceManager::GetInstance();
	std::set<std::string> targetTypes;

	// 実際にスポーン予定がある敵種別だけを収集
	for (const auto& spawn : EnemyDataTable::GetSpawns())
	{
		if (!spawn.type.empty())
		{
			targetTypes.insert(spawn.type);
		}
	}

	for (const auto& typeName : targetTypes)
	{
		if (typeName != "OGRE")
		{
			continue;
		}

		resMng.Load(ResourceManager::SRC::MDL_OGRE);
		resMng.Load(ResourceManager::SRC::MDL_AXE);

		// 該当する敵種別のアニメーションFBXだけを事前ロード
		for (const auto& anim : EnemyDataTable::GetAnims(typeName))
		{
			if (!anim.path.empty())
			{
				resMng.PreloadAnimationModel(Application::PATH_MODEL + anim.path);
			}
		}
	}
}
