#pragma once
#include "CharactorBase.h"
#include "PlayerDataTable.h"
#include "../Weapon/WeaponBase.h"
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <string>
#include <vector>
#include <functional>
#include <utility>

class ColliderCapsule;

class Player : public CharactorBase
{

public:

	// アニメーション
	enum class ANIM_TYPE
	{
		IDLE,			// 待機
		WALK,			// 歩く
		RUN,			// 走る
		WEAPON_RUN,		// 武器持ちダッシュ
		FAST_RUN,		// 走り始め
		JUMP,
		ATTACK_1,		// 攻撃１
		ATTACK_2,		// 攻撃２
		ATTACK_3,		// 攻撃３
		ATTACK_4,		// 攻撃４
		PREV_CHARGE,
		CHARGING,		// 大剣の溜め中
		CHARGE_ATTACK,	// 大剣の溜め斬り
		DASH_ATTACK,	// ダッシュ攻撃
		PREV_SLASH_ATTACK,	// 必殺技前
		SLASH_ATTACK,	// 必殺技
		AVOID,			// 回避
		PARRY,			// パリィ
		PARRYED,		// パリィ後
		PARRYATTACK,	// パリィ攻撃
		SHEATHING,		// 抜刀
		UNSHEATHED,		// 納刀
		DAMAGE,			//ダメージ
		DIE				// 死亡
		//MAX,
	};

	// プレイヤーの状態（ステート）
	enum class STATE
	{
		IDLE,
		WALK,
		RUN,
		AVOID,
		ATTACK,
		CHARGE,			// 大剣の溜め中
		CHARGE_ATTACK,	// 大剣の溜め斬り
		PARRY,
		PARRYED,
		PARRYATTACK,
		PREV_ULT_ATTACK,
		ULT_ATTACK,
		JUMP,
		DAMAGE,
		DIE,
		END,
	};

	Player(void);
	virtual ~Player(void);

	void Draw(void);
	void Release(void);

	void OnDamage(int damage, VECTOR attackedPos);
	void InDamage(int damage);
	void AddHP(int addDamage);

	void SetPosition(const VECTOR& pos);

	// 現在パリィ中（パリィステート）かどうかを返す
	bool IsParry(void) const { return currentState_ == STATE::PARRY; }

	// ダメージを受け付けない状態か（回避中・被ダメージ中・パリィ攻撃中・死亡）
	// 敵の飛び道具が、当たらずにすり抜けるかの判定に使う（OnDamage の無視条件と同じ）
	bool IsInvincible(void) const
	{
		return hp_ <= 0 || currentState_ == STATE::DAMAGE ||
			currentState_ == STATE::PARRYATTACK || currentState_ == STATE::AVOID;
	}

	void ClearParry(void);

	// 指定した座標のほうを向く関数
	void LookAt(const VECTOR& targetPos);

	// 敵の攻撃予備動作に対する警告を受けているか設定・取得
	void SetWarning(bool isWarning) { isWarning_ = isWarning; }
	bool IsWarning(void) const { return isWarning_; }

	// 現在のメイン武器
	WEAPON_TYPE GetMainWeaponType(void) const { return mainWeaponType_; }

	// 武器を持ち替えられる状態か（待機・歩き・走りの間だけ）
	bool CanChangeWeapon(void) const;

	// メイン武器を持ち替える（モデル・当たり判定・アニメーション・動きのパラメータ・攻撃力が切り替わる）
	// 持ち替えられなかった場合（同じ武器、持ち替えられない状態、モデルが読めない）は false
	bool ChangeMainWeapon(WEAPON_TYPE type);

	// 今有効な攻撃判定のコライダ（武器、または蹴りなどの体の部位）。判定が出ていなければ nullptr
	const ColliderBase* GetActiveAttackCollider(void) const;

	// 今有効な攻撃判定の基本ダメージ（武器の判定なら武器のダメージ、体の部位なら player_hit.csv の damage）
	int GetAttackBaseDamage(void) const;

	// 攻撃モーションの調整用の表示文字列（モーション名・経過フレーム・判定の有無）。攻撃中でなければ空
	std::string GetMotionDebugText(void) const;

	// 現在の攻撃モーション（コンボ段・ダッシュ攻撃・パリィ攻撃）に応じたダメージ倍率（player_attack.csv）
	float GetAttackDamageRate(void) const;
	// 武器の基本ダメージに、現在の攻撃モーションの倍率をかけた実際のダメージ量
	int CalcAttackDamage(int baseDamage) const;

	// 斬撃（飛び道具）を発射する時に呼ばれる処理を登録する（pos: 発射位置, dir: 発射方向）
	using FireSlashCallback = std::function<void(const VECTOR& pos, const VECTOR& dir)>;
	void SetOnFireSlash(FireSlashCallback callback) { onFireSlash_ = std::move(callback); }

	int GetUltMax(void)const { return maxUltGage_; }
	int GetUltGage(void)const { return ultGage_; }
	void AddUltGage(int ultGage);

	void SetEventLocked(bool isLocked) { isEventLocked_ = isLocked; }
	bool IsEventLocked(void) const { return isEventLocked_; }

	void SetCapsuleOverlapping(bool isOverlap) { isCapsuleOverlapping_ = isOverlap; }
	bool IsCapsuleOverlapping(void) const { return isCapsuleOverlapping_; }

private:

	static constexpr VECTOR PLAYER_DEFAULT_ROT_LOCAL = { 0.0f,180.0f * DX_PI_F / 180.0f,0.0f };

protected:

	// リソースロード
	void InitLoad(void) override;
	// 大きさ、回転、座標の初期化
	void InitTransform(void) override;
	// 衝突判定の初期化
	void InitCollider(void) override;
	// アニメーションの初期化
	void InitAnimation(void) override;
	// 初期化後の個別処理
	void InitPost(void) override;

	// 武器を生成して、weapon_param.csv の値でスロットに装備する
	void EquipFromTable(WEAPON_TYPE type, int modelHandle);

	// アニメーションの再生（装備中の武器の分の番号にずらして再生する）
	void PlayAnim(ANIM_TYPE type);
	void PlayAnim(ANIM_TYPE type, bool isLoop);

	// 武器ごとのアニメーション番号のずらし幅と、武器種別に対応するずらし量
	// （全武器のアニメを別の番号で先に登録しておき、持ち替えでは再生する番号を切り替えるだけにする）
	static constexpr int ANIM_ID_STRIDE = 100;
	static int GetAnimOffset(WEAPON_TYPE type);

	// 装備中の武器に対応するアニメーション番号のずらし量
	int animOffset_ = 0;

	// 今のアニメーションの番号（ずらし量を含む）と、再生を始めてからの経過フレーム
	// （AnimationController と同じく、1秒あたり「CSVの speed」フレームずつ進める）
	int currentAnimId_ = -1;
	float motionFrame_ = 0.0f;

	// アニメーション番号ごとの再生速度（player_anim.csv の speed）
	std::unordered_map<int, float> animSpeeds_;

	// アニメーションの登録（同じファイルを何度も読み込まないための管理）
	// ・registeredAnimIds_ : 実際に読み込んで登録したアニメ番号
	// ・animAlias_         : 同じファイル・同じ設定の別番号を、最初に登録した番号へ読み替える表
	// ・animFileToId_      : ファイル（と設定）から、登録した番号を引く表
	std::unordered_set<int> registeredAnimIds_;
	std::unordered_map<int, int> animAlias_;
	std::unordered_map<std::string, int> animFileToId_;

	// 登録済みの武器（武器専用のアニメは、その武器を装備する時に1回だけ登録する）
	std::unordered_set<int> registeredWeapons_;
	bool isCommonAnimRegistered_ = false;

	// アニメーション1件を登録する（同じファイル・設定のものが登録済みなら、読み込まずに読み替えだけ登録）
	void RegisterAnim(int id, const PlayerAnimData& anim);

	// 全武器共通のアニメーションを登録する（1回だけ）
	void RegisterCommonAnims(void);

	// 指定した武器専用のアニメーションを登録する（共通と同じ内容のものは登録しない。1回だけ）
	void RegisterWeaponAnims(WEAPON_TYPE type);

	// 再生するアニメーションの番号を決める（武器専用 → 読み替え → 共通 の順に探す）
	int ResolveAnimId(ANIM_TYPE type) const;

	// ルートモーション：アニメーションでルートボーン（ヒップなど）が移動した分だけ、キャラクターの座標も移動させる
	// アニメーション番号ごとの設定（0: なし  1: 水平方向(XZ)だけ  2: 上下も含めて(XYZ)）
	std::unordered_map<int, int> animRootMotion_;

	// PlayAnim を呼ぶたびに増える番号（アニメーションの再生開始を検出する）と、
	// ルートモーションの基準を取った時の番号
	int animPlaySerial_ = 0;
	int rootMotionSerial_ = -1;

	// ルートボーンの、再生開始時の位置と、前フレームの位置（どちらもモデル空間）
	VECTOR rootRef_ = { 0.0f, 0.0f, 0.0f };
	VECTOR rootPrev_ = { 0.0f, 0.0f, 0.0f };

	// ルートモーションの反映（アニメーションの更新後に、毎フレーム呼ぶ）
	void UpdateRootMotion(void);

	// 今の攻撃モーションの名前（ATTACK_1、DASH_ATTACK、PARRY_ATTACK、KICK など）。攻撃中でなければ空
	std::string GetCurrentMotionName(void) const;

	// 攻撃判定が出ているフレームかを調べて、武器の判定・体の部位の判定を切り替える（毎フレーム）
	void UpdateHitWindow(void);

	// 体の部位（蹴りなど）の判定を、モデルのフレーム（ボーン）の位置へ合わせる
	void UpdateBodyCollider(const PlayerHitData& hit, int windowIndex);

	// モデルのフレーム（ボーン）を、番号またはフレーム名から探す（見つからなければ -1）
	int ResolveModelFrame(const std::string& name);

	// 今のモーションの、判定が出ている区間（player_hit.csv）
	std::string hitMotion_;
	const std::vector<PlayerHitData>* hitWindowsPtr_ = nullptr;

	// 体の部位の攻撃判定
	std::unique_ptr<ColliderCapsule> bodyHitCollider_;
	Transform bodyHitTransform_;
	bool bodyAttackEnable_ = false;
	int bodyBaseDamage_ = 0;
	int bodyHitWindow_ = -1;

	// フレーム名 -> フレーム番号の検索結果
	std::unordered_map<std::string, int> frameCache_;

	void SyncShieldWithMainWeapon(void);

	void UpdateMoveSE(bool isWalk, bool isRun, float volumeScale = 1.0f);

	// 更新系
	void UpdateProcess(void) override;
	void UpdateProcessPost(void) override;

	// 各ステートの更新処理
	void UpdateIdle(void);
	void UpdateWalk(void);
	void UpdateRun(void);
	void UpdateAvoid(void);
	void UpdateAttack(void);
	void UpdateParry(void);
	void UpdateParryed(void);
	void UpdateParryAttack(void);
	void UpdatePrevUltAttack(void);
	void UpdateUltAttack(void);
	void UpdateDamage(void);
	void UpdateDie(void);
	void UpdateEnd(void);
	void UpdateCharge(void);
	void UpdateChargeAttack(void);

	// 大剣の溜め時間・溜め段階（0: 未溜め / 1～3: 溜め段階）
	float chargeTime_ = 0.0f;
	int chargeLevel_ = 0;

	void DelayRotate(void) override;

	// 移動入力と移動処理を行う共通関数
	VECTOR GetInputDirection(bool& outIsDash);
	void MoveDirection(const VECTOR& dir, float speed);

	// ステート遷移関数
	void ChangeState(STATE newState);

	// ダッシュ入力のリセット用
	bool isDashEnable_;

	// パリィ後の後退用スピード
	float parryedBackSpeed_;

	void DrawDegug(void);

	// 現在のステート
	STATE currentState_; 

	// コンボ用変数
	// 現在の攻撃段階
	int attackStep_; 
	// 攻撃中の先行入力フラグ
	bool hasComboInput_;

	bool isSlash_;

	int ultGage_;
	int maxUltGage_;

	// コンボ猶予（攻撃が途切れても、一定時間は続きの段から再開できる）
	// 猶予の残り時間（秒）。0 なら猶予なし
	float comboTimer_;
	// 猶予中に再開する時の基準になる、最後に出し切った攻撃段
	int lastAttackStep_;

	// 猶予時間を減らす（毎フレーム）
	void UpdateComboTimer(void);
	// 通常攻撃を始める時の段（猶予中なら続きの段、そうでなければ1段目）
	int GetStartAttackStep(void) const;
	// コンボと猶予を完全にリセットする
	void ResetCombo(void);

	bool isCapsuleOverlapping_ = false;
	bool CheckEnemyCapsuleOverlap(void) const;

	// 斬撃の発生処理
	void CreateSlash(void);

	// 斬撃の発射（Qキー）とクールタイムの更新
	void UpdateSlash(void);

	// 次に斬撃を撃てるまでの残り時間（秒）
	float slashCooldown_;

	// 斬撃を発射する時の通知先（GameScene などが登録する）
	FireSlashCallback onFireSlash_;

	// CSV(player_param.csv)から読み込んだ共通パラメータ
	PlayerParam param_;

	// メイン武器の種類に対応する動きのパラメータ(player_style.csv)
	PlayerStyle style_;

	// 右手(メイン)・左手(サブ)の武器種別とモデルハンドル
	WEAPON_TYPE mainWeaponType_;
	WEAPON_TYPE subWeaponType_;
	int mainHandle_;
	int subHandle_;
	
	int walkSeHandle_ = -1;
	int runSeHandle_ = -1;

	bool isParry_; 
	// 警告フラグ
	bool isWarning_;

	bool isEventLocked_ = false;
};

