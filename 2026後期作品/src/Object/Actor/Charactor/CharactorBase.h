#pragma once
#include "../ActorBase.h"
#include "../../../Object/Common/AnimationController.h"
#include <memory>

class WeaponManager;

class CharactorBase : public ActorBase
{

public:

	// 衝突判定種別
	enum class COLLIDER_TYPE
	{
		LINE,
		MODEL,
		CAPSULE,
		MAX,
		VIEW_RANGE,
	};

	// コンストラクタ
	CharactorBase(void);
	// デストラクタ
	virtual ~CharactorBase(void) override;

	// 更新
	virtual void Update(void) override;

	// 描画
	virtual void Draw(void) override;

	// 解放
	virtual void Release(void)override;

	std::shared_ptr<WeaponManager> weaponManager_;

	int GetHP(void) { return hp_; }
	int GetHPMax(void) { return hpMax_; }
	int GetDead(void) { return isDead_; }

protected:

	// 最大落下速度
	static constexpr float MAX_FALL_SPEED = -30.0f;

	// 衝突時の押し戻し試行回数
	static constexpr int CNT_TRY_COLLISION = 20;

	// 衝突時の押し戻し量
	static constexpr float COLLISION_BACK_DIS = 1.0f;

	std::shared_ptr<AnimationController> animController_;

	// 移動方向
	VECTOR moveDir_;

	// 移動スピード
	float moveSpeed_;

	// 移動量
	VECTOR movePow_;

	// 移動前の座標
	VECTOR prevPos_;

	// ジャンプ量
	VECTOR jumpPow_;

	// 落下判定
	bool isJump_;

	// アニメーション実行中
	bool isAnim_;

	// 丸影画像
	int imgShadow_;

	// ジャンプの入力受付時間
	float stepJump_;

	int hp_;
	int hpMax_;

	bool isDead_;

	bool isDebug_;

	// ノックバック用変数
	// ノックバックの速度/ベクトル
	VECTOR knockbackVel_;
	// ノックバック継続時間タイマー
	float knockbackTimer_;

	// リソースロード
	virtual void InitLoad(void) override;

	// 更新系
	virtual void UpdateProcess(void) = 0;

	virtual void UpdateProcessPost(void) = 0;

	// 移動方向に応じた遅延回転
	virtual void DelayRotate(void);

	// 重力計算
	void CalcGravityPow(void);

	// 衝突判定
	virtual void CollisionReserve(void) {}
	void Collision(void);
	void CollisionGravity(void);
	void CollisionCapsule(void);

	void FallDead(void);

	void KnockBack(const VECTOR& attackerPos, float power, float duration);
	void UpdateKnockBack(void);

	void UpdateDebug(void);

	// 丸影描画
	void DrawShadow(void);
};