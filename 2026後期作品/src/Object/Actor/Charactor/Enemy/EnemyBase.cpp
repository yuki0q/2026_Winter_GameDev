#include <cmath>
#include "../../../../Utility/AsoUtility.h"
#include "../../../Collider/ColliderCapsule.h"
#include "../../../Collider/ColliderModel.h"
#include "../../../../Manager/SoundManager.h"
#include "../../../../Manager/SceneManager.h"
#include "../../Weapon/WeaponManager.h"
#include "../Player.h"
#include "EnemyBase.h"

namespace
{
    // 経路上の各ウェイポイントと対応ノードID（文字列）をまとめて取得するヘルパ
    bool BuildPathWithNodes(
        const WaypointGraph& graph,
        const VECTOR& startPos,
        const VECTOR& goalPos,
        std::vector<VECTOR>& outPoints,
        std::vector<std::string>& outNodeIds)
    {
        outPoints.clear();
        outNodeIds.clear();

        // WaypointGraph::FindPath は [通過ノード座標..., goalPos] を返す前提
        if (!graph.FindPath(startPos, goalPos, outPoints) || outPoints.empty())
        {
            return false;
        }

        const auto& nodes = graph.GetNodes();
        outNodeIds.resize(outPoints.size());

        for (size_t i = 0; i < outPoints.size(); ++i)
        {
            const VECTOR& pt = outPoints[i];

            if (i + 1 < outPoints.size())
            {
                for (const auto& pair : nodes)
                {
                    const WaypointNode& node = pair.second;
                    float dx = node.pos.x - pt.x;
                    float dy = node.pos.y - pt.y;
                    float dz = node.pos.z - pt.z;
                    if ((dx * dx + dy * dy + dz * dz) <= 0.001f)
                    {
                        outNodeIds[i] = node.id;
                        break;
                    }
                }
            }
            else
            {
                // 最終目標点（プレイヤー位置など）
                outNodeIds[i].clear();
            }
        }

        return !outPoints.empty();
    }
}

EnemyBase::EnemyBase(ENEMY_TYPE type)
    : 
    enemyType_(type),
	currentState_(),
    searchAngleTimer_(),
    baseQuaRot_(),
    currentSearchQuaRot_(),
    isInitBaseForward_(false),
    attackStartFrameIndex_(),
    attackEndFrameIndex_(),
    attackLocalPosTop_({}),
    attackLocalPosDown_({}),
    attackPattern_(0)
{
    // 敵種別に対応するパラメータをCSVから取得（Init()より前に確定させる）
    param_ = EnemyDataTable::GetParam(TypeToName(type));

    // 攻撃判定に使うボーンのフレーム番号
    attackStartFrameIndex_ = param_.attackStartFrame;
    attackEndFrameIndex_ = param_.attackEndFrame;
}

std::string EnemyBase::TypeToName(ENEMY_TYPE type)
{
    switch (type)
    {
    case ENEMY_TYPE::ALTER:  return "ALTER";
    case ENEMY_TYPE::WIZARD: return "WIZARD";
    case ENEMY_TYPE::OGRE:   return "OGRE";
    default:                 return "";
    }
}

bool EnemyBase::NameToType(const std::string& name, ENEMY_TYPE& outType)
{
    for (int i = 0; i < static_cast<int>(ENEMY_TYPE::MAX); i++)
    {
        ENEMY_TYPE type = static_cast<ENEMY_TYPE>(i);
        if (TypeToName(type) == name)
        {
            outType = type;
            return true;
        }
    }
    return false;
}

EnemyBase::~EnemyBase(void)
{
}

void EnemyBase::Draw(void)
{
    if (isDead_ || !isActive_) return;

    CharactorBase::Draw();

    // 武器を持つ敵は、武器も描画する
    if (weaponManager_)
    {
        weaponManager_->Draw();
    }

    if (!isDebug_)return;
    DrawDebug();
}

void EnemyBase::Release(void)
{
    if (weaponManager_)
    {
        weaponManager_->Release();
    }

    if (auto* sound = SoundManager::GetInstance())
    {
        sound->DeleteSEHandle(walkSeHandle_);
        sound->DeleteSEHandle(runSeHandle_);
    }

	CharactorBase::Release();
}

void EnemyBase::UpdateProcess(void)
{
    if (isDead_ || !isActive_) return;

	movePow_ = AsoUtility::VECTOR_ZERO;
	moveSpeed_ = 0.0f;

	// 現在のステートに応じた更新処理を実行
	switch (currentState_)
	{
	case STATE::IDLE:
		UpdateIdle();
		break;
	case STATE::ROAR:
        UpdateRoar();
		break;
	case STATE::DISCOVERY:
        UpdateDiscovery();
		break;
	case STATE::DAMAGE:
		UpdateDamage();
		break;
	case STATE::WALK:
		UpdateWalk();
		break;
	case STATE::RUN:
		UpdateRun();
		break;
	case STATE::PREV_ATTACK:
		UpdatePrevAttack();
        break;
	case STATE::ATTACK:
        SetAttackColliderEnable(true);
		UpdateAttack();
		break;
	case STATE::DIE:
		UpdateDie();
		break;
	case STATE::END:
		UpdateEnd();
		break;
	}

    // 攻撃ステート以外では攻撃判定を自動的にOFFにするなどの制御もここで可能
    if (currentState_ != STATE::ATTACK)
    {
        isAttackColliderEnable_ = false;
    }
}

void EnemyBase::UpdateProcessPost(void)
{
    if (isDead_ || !isActive_) return;

    auto speedIt = animSpeeds_.find(currentAnimId_);
    if (speedIt != animSpeeds_.end())
    {
        motionFrame_ += scnMng_.GetDeltaTime() * speedIt->second;
    }

    UpdateRootMotion();

    // アニメーション更新後に、武器をボーン(フレーム)の位置へ追従させる
    if (weaponManager_)
    {
        weaponManager_->Update();
    }

    // 敵側の UpdateProcessPost() 末尾での呼び出し例
    if (isDead_)
    {
        UpdateMoveSE(false, false, 0.0f);
        return;
    }

    const bool isWalk = (currentState_ == STATE::WALK);
    const bool isRun = (currentState_ == STATE::RUN);

    if (player_)
    {
        const float volScale = CalcDistanceVolumeScale(transform_.pos, player_->GetTransform().pos);
        UpdateMoveSE(isWalk, isRun, volScale);
    }
    else
    {
        UpdateMoveSE(false, false, 0.0f);
    }
}

void EnemyBase::UpdateAttackCollider(void)
{
    // 攻撃判定が無効、またはフレームが未設定なら処理しない
    if (!isAttackColliderEnable_ || attackStartFrameIndex_ == -1 || attackEndFrameIndex_ == -1) return;

    if (!attackCollider_) return;

    // 1つ目のフレームのワールド行列を取得して位置を計算
    MATRIX startMat = MV1GetFrameLocalWorldMatrix(transform_.modelId, attackStartFrameIndex_);
    VECTOR startPos = VGet(startMat.m[3][0], startMat.m[3][1], startMat.m[3][2]);

    // 2つ目のフレームのワールド行列を取得して位置を計算
    MATRIX endMat = MV1GetFrameLocalWorldMatrix(transform_.modelId, attackEndFrameIndex_);
    VECTOR endPos = VGet(endMat.m[3][0], endMat.m[3][1], endMat.m[3][2]);

    // ColliderCapsule をキャストして、Top と Down のワールド座標（またはローカル座標）を直接更新する
    ColliderCapsule* capsuleCol = dynamic_cast<ColliderCapsule*>(attackCollider_.get());
    if (capsuleCol)
    {
        // ※ColliderCapsule側にワールド座標を直接セットする機能、あるいは
        //   Transformを原点にしてTop/Downをワールド座標で設定できるようにすると便利です。
        // ここでは例として、attackTransform_ を原点(0,0,0)にして、
        // Top と Down にそれぞれ取得したボーンのワールド座標を設定するアプローチをとります。

        attackTransform_.pos = AsoUtility::VECTOR_ZERO;
        attackTransform_.quaRot = Quaternion::Identity();
        attackTransform_.scl = AsoUtility::VECTOR_ONE;
        attackTransform_.Update();

        capsuleCol->SetLocalPosTop(startPos);
        capsuleCol->SetLocalPosDown(endPos);
    }
}

float EnemyBase::GetAttackDamageRate(void) const
{
    // 攻撃中以外は等倍
    if (currentState_ != STATE::ATTACK)
    {
        return 1.0f;
    }

    return EnemyDataTable::GetAttackRate(TypeToName(enemyType_), attackMotion_);
}

int EnemyBase::CalcAttackDamage(void) const
{
    int damage = static_cast<int>(std::lround(
        static_cast<float>(GetAttackDamage()) * GetAttackDamageRate()));

    // 倍率を小さくしすぎても、ヒットした攻撃のダメージが0にならないようにする
    return damage < 1 ? 1 : damage;
}

void EnemyBase::OnDamage(int damage, VECTOR attackedPos)
{
    if (isDead_ || !isActive_ || (currentState_ == STATE::DAMAGE)) return;

    hp_ -= damage;
    if (hp_ <= 0)
    {
        hp_ = 0;
        ChangeState(STATE::DIE);
    }
    else
    {
        if ((currentState_ == STATE::PREV_ATTACK)) return;
        // ダメージを受けたときにDAMAGEステートに移行する
        ChangeState(STATE::DAMAGE);

        KnockBack(attackedPos, param_.knockbackPower, param_.knockbackTime);
    }
}

void EnemyBase::DrawDebug(void)
{
    if (!isActive_) return;

    // 攻撃判定が有効な場合、攻撃用コライダのデバッグ描画を行う
    if (isAttackColliderEnable_ && attackCollider_)
    {
        // ColliderBase側にDraw()がある前提
        attackCollider_->Draw();
    }

    // 所有しているコライダの描画
    for (const auto& own : ownColliders_)
    {
        own.second->Draw();
    }

    VECTOR pos = transform_.pos;

   // 索敵サークルの底面円を描画 (DxLibのDrawCircle3Dを使用)
    // 引数: 中心位置, 半径, 分割数, 色, 塗りつぶすか
    DrawSphere3D(pos, param_.searchRadius, 32, GetColor(0, 255, 0), GetColor(0, 255, 0), FALSE);

    VECTOR searchForward = currentSearchQuaRot_.PosAxis(AsoUtility::DIR_F);
    searchForward.y = 0.0f;
    searchForward = AsoUtility::VNormalize(searchForward);

    float halfAngleRad = AsoUtility::Deg2RadD(param_.searchViewAngle * 0.5f);

    // 左右の視界限界方向ベクトルを計算
    MATRIX rotLeftMat = MGetRotY(-halfAngleRad);
    MATRIX rotRightMat = MGetRotY(halfAngleRad);
    VECTOR leftDir = VTransform(searchForward, rotLeftMat);
    VECTOR rightDir = VTransform(searchForward, rotRightMat);

    // 視界の線を引く（中心から左右の端まで）
    VECTOR leftEnd = VAdd(pos, VScale(leftDir, param_.searchRadius));
    VECTOR rightEnd = VAdd(pos, VScale(rightDir, param_.searchRadius));

    // 高さを少し地面から浮かす（見やすさのため +10.0f）
    VECTOR drawPos = VAdd(pos, VGet(0.0f, 10.0f, 0.0f));
    VECTOR drawLeftEnd = VAdd(leftEnd, VGet(0.0f, 10.0f, 0.0f));
    VECTOR drawRightEnd = VAdd(rightEnd, VGet(0.0f, 10.0f, 0.0f));

    DrawLine3D(drawPos, drawLeftEnd, GetColor(255, 255, 0));
    DrawLine3D(drawPos, drawRightEnd, GetColor(255, 255, 0));

    // EnemyBase::DrawDebug() 内の末尾などに追加する例
    if (followPathIndex_ < followPath_.size())
    {
        VECTOR prev = VAdd(transform_.pos, VGet(0.0f, 15.0f, 0.0f));
        for (size_t i = followPathIndex_; i < followPath_.size(); ++i)
        {
            VECTOR cur = VAdd(followPath_[i], VGet(0.0f, 15.0f, 0.0f));
            DrawLine3D(prev, cur, GetColor(255, 100, 255));
            prev = cur;
        }
    }
}

void EnemyBase::SetPosition(VECTOR spawnPos)
{
    transform_.pos = spawnPos;
    transform_.Update();
}

void EnemyBase::SetSpawnRotY(float deg)
{
    spawnRotYDeg_ = deg;
    hasSpawnRotY_ = true;
}

void EnemyBase::ClearSpawnRotY(void)
{
    hasSpawnRotY_ = false;
    spawnRotYDeg_ = 0.0f;
}

void EnemyBase::SetQuaRot(const Quaternion& quaRot)
{
    transform_.quaRot = quaRot;

    VECTOR forward = transform_.quaRot.PosAxis(AsoUtility::DIR_F);
    forward.y = 0.0f;
    if (VSize(forward) > 0.001f)
    {
        moveDir_ = AsoUtility::VNormalize(forward);
    }

    baseQuaRot_ = transform_.quaRot;
    currentSearchQuaRot_ = transform_.quaRot;

    transform_.Update();
}

bool EnemyBase::HasLineOfSight(const VECTOR& targetPos) const
{
    // 足元同士だと地面ポリゴンに接触するため、目線・胸元の高さにオフセットする
    // （モデルのスケールに合わせて調整してください）
    const float eyeHeight = 100.0f;
    const VECTOR startPos = VAdd(transform_.pos, VGet(0.0f, eyeHeight, 0.0f));
    const VECTOR endPos = VAdd(targetPos, VGet(0.0f, eyeHeight, 0.0f));

    for (const auto& hitCol : hitColliders_)
    {
        if (hitCol == nullptr)
        {
            continue;
        }
        if (hitCol->GetTag() != ColliderBase::TAG::STAGE ||
            hitCol->GetShape() != ColliderBase::SHAPE::MODEL)
        {
            continue;
        }

        const auto* colliderModel = dynamic_cast<const ColliderModel*>(hitCol);
        if (colliderModel == nullptr || colliderModel->GetFollow() == nullptr)
        {
            continue;
        }

        const int modelHandle = colliderModel->GetFollow()->modelId;
        if (modelHandle == -1)
        {
            continue;
        }

        // ステージの衝突用モデルと線分判定を行う
        MV1_COLL_RESULT_POLY hitResult = MV1CollCheck_Line(modelHandle, -1, startPos, endPos);
        if (hitResult.HitFlag != 0)
        {
            // 壁や柱に遮られている
            return false;
        }
    }

    return true;
}

bool EnemyBase::SearchCircle(const VECTOR& playerPos) const
{
    // 敵とプレイヤーの距離を計算
    VECTOR diff = VSub(playerPos, transform_.pos);
    float distSq = VDot(diff, diff); // 2点間の距離の二乗

    // 半径の二乗と比較して効率化
    float radiusSq = param_.searchRadius * param_.searchRadius;
    if (distSq <= radiusSq)
    {
        return true; // 一定距離内に入っている
    }

    return false;
}


bool EnemyBase::SearchPlayer(const VECTOR& playerPos) const
{
    // 距離内に入っている
    if (!SearchCircle(playerPos))
    {
        return false;
    }

    VECTOR searchForward = currentSearchQuaRot_.PosAxis(AsoUtility::DIR_F);
    searchForward.y = 0.0f;
    searchForward = AsoUtility::VNormalize(searchForward);

    // 敵からプレイヤーへの方向ベクトルを計算
    VECTOR dirToPlayer = VSub(playerPos, transform_.pos);
    dirToPlayer.y = 0.0f;
    if (VSize(dirToPlayer) <= 0.001f)
    {
        return HasLineOfSight(playerPos);
    }
    dirToPlayer = AsoUtility::VNormalize(dirToPlayer);

    // 内積から角度（コサイン値）を求める
    float dot = VDot(searchForward, dirToPlayer);

    // 視野角をラジアンに変換して、許容されるコサイン値と比較
    float halfAngleRad = AsoUtility::Deg2RadD(param_.searchViewAngle * 0.5f);
    float thresholdCos = cosf(halfAngleRad);

    if (dot < thresholdCos)
    {
        return false;
    }

    // 壁などのステージ障害物に遮られていないか
    if (!HasLineOfSight(playerPos))
    {
        return false;
    }

    return true;
}

void EnemyBase::SerachOscillation(void)
{
    // 初回、またはIDLE移行時に基準の正面方向を保存しておく
    if (!isInitBaseForward_)
    {
        baseQuaRot_ = transform_.quaRot;
        currentSearchQuaRot_ = baseQuaRot_;
        isInitBaseForward_ = true;
    }

    // 走査の処理
    // 時間経過でタイマーを進める
    searchAngleTimer_ += 0.02f;

    // sin波を使って左右90度ずつの範囲で角度を往復させる
    float maxSwingDeg = 90.0f;
    float swingAngleRad = AsoUtility::Deg2RadF(maxSwingDeg) * sinf(searchAngleTimer_);

    Quaternion swingRot = Quaternion::AngleAxis(swingAngleRad, AsoUtility::AXIS_Y);

    // 基準の回転に、首振りのY軸回転を掛け合わせる（合成する）
    currentSearchQuaRot_ = baseQuaRot_.Mult(swingRot);
}

void EnemyBase::AfterChase(VECTOR pos)
{
    // 見失った瞬間のプレイヤーの方向を向かせる
    VECTOR lookDir = VSub(pos, transform_.pos);
    lookDir.y = 0.0f;
    if (VSize(lookDir) > 0.001f)
    {
        lookDir = AsoUtility::VNormalize(lookDir);

        // 方向ベクトルからY軸の回転角度（ラジアン）を求め、クォータニオンに変換
        float angle = atan2f(lookDir.x, lookDir.z);
        transform_.quaRot = Quaternion::AngleAxis(angle, AsoUtility::AXIS_Y);

        // 行列を更新してモデルに反映
        transform_.Update();
    }
}

void EnemyBase::InitFacing(void)
{
    // 向く方向は、プレイヤーのいる方向（水平方向のみ）
    VECTOR dir = AsoUtility::VECTOR_ZERO;
    
    if (hasSpawnRotY_)
    {
        const float rad = AsoUtility::Deg2RadF(spawnRotYDeg_);
        dir = VGet(sinf(rad), 0.0f, cosf(rad));
    }
    else if (player_)
    {
        // 向く方向は、プレイヤーのいる方向（水平方向のみ）
        dir = VSub(player_->GetTransform().pos, transform_.pos);
        dir.y = 0.0f;
    }

    // プレイヤーが未設定、または真上・真下などで方向が決まらない場合は +Z 方向
    if (VSize(dir) < 0.001f)
    {
        dir = AsoUtility::DIR_B;
    }
    dir = AsoUtility::VNormalize(dir);

    // moveDir_ も同じ向きにしておく
    // （DelayRotate は毎フレーム moveDir_ の向きへ回転を補間するため、
    //   初期値のゼロベクトルのままだと、設定した向きが別の向きへ回されてしまう）
    moveDir_ = dir;

    // quaRot は「ワールドでの向き」。モデル自体の向きの補正は quaRotLocal 側で行う
    transform_.quaRot = Quaternion::LookRotation(dir);

    // 索敵の基準方向も同じ向きにそろえておく
    baseQuaRot_ = transform_.quaRot;
    currentSearchQuaRot_ = transform_.quaRot;
}

void EnemyBase::InitPost(void)
{
    SoundManager::GetInstance()->LoadSceneSound(LoadScene::GAME);

    hp_ = hpMax_ = param_.hp;
    ChangeState(STATE::IDLE);
}

void EnemyBase::UpdateMoveSE(bool isWalk, bool isRun, float volumeScale)
{
    auto* sound = SoundManager::GetInstance();
    if (!sound) return;

    if (isWalk && volumeScale > 0.01f)
    {
        sound->StopLoopSEHandle(runSeHandle_);
        sound->PlayLoopSEHandle(walkSeHandle_, volumeScale);
    }
    else if (isRun && volumeScale > 0.01f)
    {
        sound->StopLoopSEHandle(walkSeHandle_);
        sound->PlayLoopSEHandle(runSeHandle_, volumeScale);
    }
    else
    {
        sound->StopLoopSEHandle(walkSeHandle_);
        sound->StopLoopSEHandle(runSeHandle_);
    }
}

float EnemyBase::CalcDistanceVolumeScale(const VECTOR& selfPos, const VECTOR& playerPos, float maxDist)
{
    if (maxDist <= 0.0f) return 1.0f;

    VECTOR diff = VSub(playerPos, selfPos);
    float dist = VSize(diff);
    if (dist >= maxDist) return 0.0f;

    float rate = 1.0f - (dist / maxDist);
    return rate * rate;
}

void EnemyBase::UpdatePathFollow(const VECTOR& targetPos, float speed,
    float repathInterval, float arrivalMarginRadius)
{
    if (speed <= 0.0f)
    {
        moveDir_ = AsoUtility::VECTOR_ZERO;
        movePow_ = AsoUtility::VECTOR_ZERO;
        return;
    }

    const VECTOR currentPos = transform_.pos;

    VECTOR goalDiff = VSub(targetPos, lastPathGoal_);
    goalDiff.y = 0.0f;
    const float goalMoveDistSq = VDot(goalDiff, goalDiff);
    const float repathDistThresholdSq = 150.0f * 150.0f; // 頻繁な再探索を防ぐため少し広めに設定

    repathTimer_ -= 1.0f; // deltaTime 運用の場合は scnMng_.GetDeltaTime() に変更

    const bool needRepath =
        followPath_.empty() ||
        followPathIndex_ >= followPath_.size() ||
        repathTimer_ <= 0.0f ||
        goalMoveDistSq >= repathDistThresholdSq;

    if (needRepath)
    {
        bool gotPath = false;
        if (waypointGraph_ != nullptr)
        {
            std::vector<VECTOR> newPoints;
            std::vector<std::string> newNodeIds;
            if (BuildPathWithNodes(*waypointGraph_, currentPos, targetPos, newPoints, newNodeIds) && !newPoints.empty())
            {
                followPath_ = std::move(newPoints);
                followPathNodeIds_ = std::move(newNodeIds);
                followPathIndex_ = 0;

                if (followPath_.size() >= 2)
                {
                    VECTOR toFirst = VSub(followPath_[0], currentPos);
                    toFirst.y = 0.0f;
                    VECTOR firstToSecond = VSub(followPath_[1], followPath_[0]);
                    firstToSecond.y = 0.0f;

                    if (VDot(toFirst, firstToSecond) < 0.0f)
                    {
                        followPathIndex_ = 1;
                    }
                }
                lastPathGoal_ = targetPos;
                gotPath = true;
            }
        }

        if (!gotPath)
        {
            followPath_.clear();
            followPathNodeIds_.clear();
            followPath_.push_back(targetPos);
            followPathNodeIds_.emplace_back();
            followPathIndex_ = 0;
            lastPathGoal_ = targetPos;
        }

        const float safeInterval = (repathInterval > 0.0f) ? repathInterval : 15.0f;
        repathTimer_ = safeInterval;
    }

    // 現在のウェイポイント到達判定
    const float fallbackArriveDist = (arrivalMarginRadius > 0.0f) ? arrivalMarginRadius : 60.0f;
    const float fallbackArriveDistSq = fallbackArriveDist * fallbackArriveDist;

    while (followPathIndex_ < followPath_.size())
    {
        const VECTOR& wpPos = followPath_[followPathIndex_];
        const std::string nodeId = (followPathIndex_ < followPathNodeIds_.size())
            ? followPathNodeIds_[followPathIndex_]
            : std::string();

        bool arrived = false;
        if (waypointGraph_ != nullptr && !nodeId.empty())
        {
            arrived = waypointGraph_->IsHitNodeCircleXZ(nodeId, currentPos, arrivalMarginRadius);
        }
        else
        {
            VECTOR toWp = VSub(wpPos, currentPos);
            toWp.y = 0.0f;
            arrived = (VDot(toWp, toWp) <= fallbackArriveDistSq);
        }

        if (arrived)
        {
            ++followPathIndex_;
        }
        else
        {
            break;
        }
    }

    // 全ての経路点に到達済みなら停止（目標付近での往復を防止）
    if (followPathIndex_ >= followPath_.size())
    {
        moveDir_ = AsoUtility::VECTOR_ZERO;
        movePow_ = AsoUtility::VECTOR_ZERO;
        return;
    }

    // 次の移動先を決定
    const VECTOR& nextWaypoint = followPath_[followPathIndex_];
    VECTOR dir = VSub(nextWaypoint, currentPos);
    dir.y = 0.0f;
    float dist = VSize(dir);

    if (dist > 0.001f)
    {
        moveDir_ = VScale(dir, 1.0f / dist);
        transform_.rot = moveDir_;

        // 1フレームの移動量が残り距離を超えないように制限
        float step = (dist < speed) ? dist : speed;
        movePow_ = VScale(moveDir_, step);
    }
    else
    {
        moveDir_ = AsoUtility::VECTOR_ZERO;
        movePow_ = AsoUtility::VECTOR_ZERO;
    }
}

void EnemyBase::ClearFollowPath(void)
{
    followPath_.clear();
    followPathNodeIds_.clear();
    followPathIndex_ = 0;
    repathTimer_ = 0.0f;
}

int EnemyBase::ParseRootMotion(const std::string& str)
{
    std::string upper = str;
    for (auto& c : upper)
    {
        if (c >= 'a' && c <= 'z')
        {
            c = static_cast<char>(c - 'a' + 'A');
        }
    }

    if (upper == "XZ") { return 1; }
    if (upper == "XYZ") { return 2; }
    return 0;
}

int EnemyBase::ResolveEnemyRootFrame(void) const
{
    if (transform_.modelId == -1)
    {
        return -1;
    }

    // 敵モデル側のルートボーン名（Mixamoなら Hips 等）に合わせて必要なら調整
    // EnemyParam.csv の rootBone が指定されていれば優先解決（数字ならフレーム番号、文字列ならフレーム名）
    if (!param_.rootBone.empty())
    {
        bool isNumber = true;
        for (char c : param_.rootBone)
        {
            if (!std::isdigit(static_cast<unsigned char>(c)))
            {
                isNumber = false;
                break;
            }
        }

        int idx = isNumber
            ? std::atoi(param_.rootBone.c_str())
            : MV1SearchFrame(transform_.modelId, param_.rootBone.c_str());

        if (idx >= 0 && idx < MV1GetFrameNum(transform_.modelId))
        {
            return idx;
        }
    }

    // 指定が無い・見つからない場合のフォールバック候補
    static const char* kCandidates[] = { "mixamorig:Hips", "Hips", "Root", "root" };
    for (const char* name : kCandidates)
    {
        int idx = MV1SearchFrame(transform_.modelId, name);
        if (idx >= 0)
        {
            return idx;
        }
    }

    return (MV1GetFrameNum(transform_.modelId) > 1) ? 1 : 0;
}

void EnemyBase::UpdateRootMotion(void)
{
    if (!animController_ || transform_.modelId == -1)
    {
        return;
    }

    // 今のアニメーションのルートモーション設定
    auto it = animRootMotion_.find(currentAnimId_);
    const int mode = (it != animRootMotion_.end()) ? it->second : 0;

    // ルートモーションを使わないアニメーションでは何もしない
    if (mode == 0)
    {
        rootMotionSerial_ = -1;
        return;
    }

    const int rootFrame = ResolveEnemyRootFrame();
    if (rootFrame < 0)
    {
        return;
    }

    // Transform::Update で設定済みの、モデルの行列（移動・回転・拡大だけ。アニメーションは含まない）
    const MATRIX modelMat = MV1GetMatrix(transform_.modelId);

    // ルートボーンの現在位置を、モデル空間（キャラクターの座標や向きを除いた空間）で求める
    const VECTOR rootNow = VTransform(
        MV1GetFramePosition(transform_.modelId, rootFrame), MInverse(modelMat));

    // アニメーションを再生し始めた最初のフレームは、基準の位置を記録するだけ
    if (rootMotionSerial_ != animPlaySerial_)
    {
        rootMotionSerial_ = animPlaySerial_;
        rootRef_ = rootNow;
        rootPrev_ = rootNow;
        //transform_.Update();
        return;
    }

    // 前フレームからの移動量と、再生開始からの移動量（どちらもモデル空間）
    VECTOR delta = VSub(rootNow, rootPrev_);
    VECTOR offset = VSub(rootNow, rootRef_);
    rootPrev_ = rootNow;

    // XZ だけの場合は、上下の動きは座標に反映せず、アニメーションの見た目のままにする
    if (mode == 1)
    {
        delta.y = 0.0f;
        offset.y = 0.0f;
    }

    // キャラクターの座標を、ルートボーンが動いた分だけ移動する
    transform_.pos = VAdd(transform_.pos, VTransformSR(delta, modelMat));
    transform_.Update();

    // 見た目のモデルは、ルートボーンが動いた分だけ元へ戻す
    MV1SetMatrix(transform_.modelId,
        MMult(MGetTranslate(VScale(offset, -1.0f)), MV1GetMatrix(transform_.modelId)));
}

void EnemyBase::PlayAnim(ANIM_TYPE type)
{
    if (!animController_)
    {
        return;
    }

    currentAnimId_ = static_cast<int>(type);
    motionFrame_ = 0.0f;
    rootMotionSerial_ = -1;
    ++animPlaySerial_;
   // transform_.Update();
    animController_->Play(currentAnimId_);
}

void EnemyBase::PlayAnim(ANIM_TYPE type, bool isLoop)
{
    if (!animController_)
    {
        return;
    }

    currentAnimId_ = static_cast<int>(type);
    motionFrame_ = 0.0f;
    rootMotionSerial_ = -1;
    ++animPlaySerial_;
    //transform_.Update();
    animController_->Play(currentAnimId_, isLoop);
}