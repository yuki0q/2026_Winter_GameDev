#pragma once
#include "../CharactorBase.h"
#include "../../../Common/Transform.h"
#include "../../../../Manager/WaypointGraph.h"
#include "EnemyDataTable.h"
#include <memory>
#include <functional>
#include <utility>
#include <vector>

class Player;
class ColliderCapsule;

//using CalcPathCallback = std::function<bool(const VECTOR& start, const VECTOR& goal, std::vector<VECTOR>& outPath)>;

class EnemyBase : public CharactorBase
{
public:

    enum class ENEMY_TYPE
    {
        ALTER,
        WIZARD,
        OGRE,
        MAX
    };

    enum class ANIM_TYPE
    {
        IDLE,			// 待機
        ROAR,
        WALK,			// 歩く
        RUN,			// 走る
        FAST_RUN,		// 走り始め
        PREV_ATTACK_01,	// 攻撃前
        PREV_ATTACK_02,	// 攻撃前
        PREV_ATTACK_03,	// 攻撃前
        ATTACK_1,		// 攻撃１
        ATTACK_2,		// 攻撃２
        ATTACK_3,		// 攻撃３
        ATTACK_4,		// 攻撃４
        DASHATTACK,		// ダッシュ攻撃
        AVOID,			// 回避
        DISCOVERY,		// 追跡対象の発見
        LOSS,			// 追跡対象の喪失
        DAMAGE_SMALL,	// 少量のダメージ
        DIE				// 死亡
        //MAX,
    };

    // 状態
    enum class STATE
    {
        IDLE,
        ROAR,
        WALK,
        RUN,
        PREV_ATTACK,
        ATTACK,
        JUMP,
        DISCOVERY,
        DAMAGE,
        DIE,
        END,
    };

    EnemyBase(ENEMY_TYPE type);
    virtual ~EnemyBase(void) override;

    virtual void Draw(void) override;
    virtual void Release(void) override;

    // 生存判定
    bool IsDead(void) const { return isDead_; }

    // ダメージ処理（派生クラスでオーバーライド可能）
    virtual void OnDamage(int damage, VECTOR attackedPos);

    // プレイヤーの参照をセットする関数
    void SetPlayer(std::shared_ptr<Player> player) { player_ = player; }

    // 魔法などの飛び道具を発射する時に呼ばれる処理を登録する
    // （pos: 発射位置, dir: 発射方向, damage: ダメージ量, param: 飛び道具のパラメータ）
    using FireMagicCallback = std::function<void(const VECTOR& pos, const VECTOR& dir,
        int damage, const EnemyMagicParam& param)>;
    void SetOnFireMagic(FireMagicCallback callback) { onFireMagic_ = std::move(callback); }

    const ENEMY_TYPE& GetEnemyType(void) const { return enemyType_; }

    // 敵種別 <-> CSV上の名前
    static std::string TypeToName(ENEMY_TYPE type);
    static bool NameToType(const std::string& name, ENEMY_TYPE& outType);

    void DrawDebug(void);

    // 攻撃判定の有効・無効を設定・取得
    void SetAttackColliderEnable(bool isEnable) { isAttackColliderEnable_ = isEnable; }
    bool IsAttackColliderEnable(void) const { return isAttackColliderEnable_; }

    // 攻撃用コライダの取得
    // 武器で攻撃する敵は、武器のコライダを返すように override する
    virtual const ColliderBase* GetAttackCollider(void) const { return attackCollider_.get(); }

    // 攻撃のダメージ量（武器で攻撃する敵は、武器のダメージを返すように override する）
    virtual int GetAttackDamage(void) const { return 10; }

    // 現在の攻撃モーションに応じたダメージ倍率（EnemyAttack.csv）
    virtual float GetAttackDamageRate(void) const;

    // 基本ダメージ(GetAttackDamage)に、現在の攻撃モーションの倍率をかけた実際のダメージ量
    int CalcAttackDamage(void) const;

    void SetPosition(VECTOR spawnPos);

    STATE GetCurrentState() const { return currentState_; }

    // 出現（アクティブ）状態の設定・取得
    void SetActive(bool isActive) { isActive_ = isActive; }
    bool IsActive(void) const { return isActive_; }

    //void SetCalcPathCallback(CalcPathCallback callback) { calcPathCallback_ = std::move(callback); }

    // ステージ等で生成・ロード済みの WaypointGraph をセットする
    void SetWaypointGraph(const WaypointGraph* graph) { waypointGraph_ = graph; }
    const WaypointGraph* GetWaypointGraph(void) const { return waypointGraph_; }

    void SetSpawnRotY(float deg);
    void ClearSpawnRotY(void);
    void SetQuaRot(const Quaternion& quaRot);

protected:

    // CSV(enemy_param.csv)から読み込んだパラメータ
    // 索敵半径・視野角・HP・移動速度などはここから参照する
    EnemyParam param_;

    // 索敵関連の定数やパラメータ
    // 一定距離（SearchCircleの半径）
    static constexpr float SEARCH_RADIUS = 1000.0f;
    // 視界の視野角（度）
    static constexpr float SEARCH_VIEW_ANGLE = 45.0f;

    // 一定距離内に入ったか判定する（SearchCircle）
    bool SearchCircle(const VECTOR& playerPos) const;

    // 視界にプレイヤーが入ったか判別する（SearchPlayer）
    bool SearchPlayer(const VECTOR& playerPos) const;

    // 首振り
    void SerachOscillation(void);

    // 追跡後の処理
    void AfterChase(VECTOR pos);

    // 初期の向きを、スポーン位置からプレイヤーへの方向（水平）に合わせる
   // 各敵の InitTransform の中で、transform_.Update() の前に呼ぶ
    void InitFacing(void);
    void InitPost(void)override;

    void UpdateMoveSE(bool isWalk, bool isRun, float volumeScale = 1.0f);
    float CalcDistanceVolumeScale(const VECTOR& selfPos, const VECTOR& playerPos, float maxDist = 1800.0f);

    ENEMY_TYPE enemyType_;

    // 更新系
    void UpdateProcess(void) override;
    virtual void UpdateProcessPost(void) override;

    virtual void UpdateIdle(void) = 0;
    virtual void UpdateRoar(void) = 0;
    virtual void UpdateDiscovery(void) = 0;
    virtual void UpdateDamage(void) = 0;
    virtual void UpdateWalk(void) = 0;
    virtual void UpdateRun(void) = 0;
    virtual void UpdatePrevAttack(void) = 0;
    virtual void UpdateAttack(void) = 0;
    virtual void UpdateDie(void) = 0;
    virtual void UpdateEnd(void) = 0;

    // ステート遷移関数
    virtual void ChangeState(STATE newState) = 0;

    bool HasLineOfSight(const VECTOR& targetPos) const;

    //CalcPathCallback calcPathCallback_;

    // WaypointGraph から経路を取得し、現在地から次のウェイポイントへ向かう移動量（moveDir_, movePow_）を更新する
    // arrivalMarginRadius: キャラ側の追加半径（0.0f ならノード自身の hitRadius だけで判定）
    void UpdatePathFollow(const VECTOR& targetPos, float speed, float repathInterval = 0.25f, float arrivalMarginRadius = 0.0f);

    // 経路情報をリセットする
    void ClearFollowPath(void);

    // 経路探索に使う WaypointGraph（外部所有・参照）
    const WaypointGraph* waypointGraph_ = nullptr;

    // 取得したウェイポイント座標列（先頭から順に辿る）
    std::vector<VECTOR> followPath_;
    // 経路上の各点に対応するノードID（最終目標の goalPos は -1 とする）
    std::vector<std::string> followPathNodeIds_;
    size_t followPathIndex_ = 0;

    VECTOR lastPathGoal_ = { 0.0f, 0.0f, 0.0f };
    float repathTimer_ = 0.0f;

    // デフォルトは有効（最初から出す敵用）
    bool isActive_ = true; 

    // 敵の攻撃用コライダ（例としてカプセルコライダ）
    std::unique_ptr<ColliderBase> attackCollider_;
    bool isAttackColliderEnable_ = false;

    // 追従させるボーンのフレームインデックス
    int attackStartFrameIndex_ = -1;
    int attackEndFrameIndex_ = -1;

    VECTOR attackLocalPosTop_;
    VECTOR attackLocalPosDown_;

    Transform attackTransform_;

    // 攻撃用コライダの更新関数
    void UpdateAttackCollider(void);

    // アニメーション再生の切り替わり検出と、ルートボーン基準位置
    int lastObservedAnimType_ = -1;
    int animPlaySerial_ = 0;
    int rootMotionSerial_ = -1;
    VECTOR rootRef_ = { 0.0f, 0.0f, 0.0f };
    VECTOR rootPrev_ = { 0.0f, 0.0f, 0.0f };

    // anim.rootMotion 文字列を 0 / 1 / 2 に変換
    static int ParseRootMotion(const std::string& str);

    // 敵モデルのルートボーン（ヒップ等）のフレーム番号を解決
    int ResolveEnemyRootFrame(void) const;

    // アニメーション更新後にルートボーン移動量を transform_.pos へ反映
    void UpdateRootMotion(void);

    // アニメーション再生（Player::PlayAnim と同じインターフェース）
    void PlayAnim(ANIM_TYPE type);
    void PlayAnim(ANIM_TYPE type, bool isLoop);

    int currentAnimId_ = -1;
    float motionFrame_ = 0.0f;
    std::unordered_map<int, float> animSpeeds_;
    // アニメーション番号ごとのルートモーション設定（0: なし, 1: XZのみ, 2: XYZ）
    std::unordered_map<int, int> animRootMotion_;
   
    // 現在の攻撃モーション名（EnemyAttack.csv の motion 列と同じ名前）
    // 攻撃が複数ある敵は、ChangeState(ATTACK) でどの攻撃を出すか決める時にここへ設定する
    std::string attackMotion_ = "ATTACK_1";

    // 現在のステート
    STATE currentState_;

    std::shared_ptr<Player> player_;

    // 魔法を発射する時の通知先（GameScene などが EnemyManager 経由で登録する）
    FireMagicCallback onFireMagic_;

    // 首振り用のタイマー
    float searchAngleTimer_;
    // 基準となる正面方向
    Quaternion baseQuaRot_;
    // 首振り中の視界の回転
    Quaternion currentSearchQuaRot_;
    // 基準方向の初期化フラグ
    bool isInitBaseForward_;

    // 選択された攻撃パターン
    int attackPattern_;

    int walkSeHandle_ = -1;
    int runSeHandle_ = -1;

    float spawnRotYDeg_ = 0.0f;
    bool hasSpawnRotY_ = false;
};