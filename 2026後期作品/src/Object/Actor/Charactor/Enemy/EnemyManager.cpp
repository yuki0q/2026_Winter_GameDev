#include <Windows.h>
#include "../../../../Utility/AsoUtility.h"
#include "../../../../Common/Quaternion.h"
#include "EnemyManager.h"
#include "EnemyAlter.h"
#include "EnemyOgre.h" 
#include "EnemyWizard.h" 

EnemyManager::EnemyManager(void)
{
}

EnemyManager::~EnemyManager(void)
{
}

void EnemyManager::Init(void)
{
    Release();
}

void EnemyManager::Update(void)
{
    // 各敵の更新処理
    for (auto& enemy : enemies_)
    {
        if (!enemy) continue;
        if (!enemy->IsActive()) continue;
        enemy->Update();
    }

    // 死亡した敵を自動的にリストから除外・解放（std::remove_if）
    enemies_.erase(
        std::remove_if(enemies_.begin(), enemies_.end(),
            [this](const std::shared_ptr<EnemyBase>& enemy) {
                if (enemy && enemy->IsDead())
                {
                    // 解放する前に、倒された敵の種類と位置を通知する（ドロップ処理など）
                    if (onEnemyDead_)
                    {
                        onEnemyDead_(enemy->GetEnemyType(), enemy->GetTransform().pos);
                    }

                    enemy->Release();
                    return true;
                }
                return false;
            }),
        enemies_.end()
    );

    // 倒された敵を除外した後に、出現条件を満たした敵を出現させる
    UpdatePendingSpawns();
}

void EnemyManager::Draw(void)
{
    for (const auto& enemy : enemies_)
    {
        if (enemy && !enemy->IsDead())
        {
            enemy->Draw();
        }
    }
}

void EnemyManager::Release(void)
{
    for (auto& enemy : enemies_)
    {
        if (enemy)
        {
            enemy->Release();
        }
    }
    enemies_.clear();

    pendingSpawns_.clear();
    hitColliders_.clear();
    player_ = nullptr;
}

void EnemyManager::AddHitCollider(const ColliderBase* hitCollider)
{
    // 後から出現する敵にも同じ設定を行えるように、登録内容を覚えておく
    hitColliders_.push_back(hitCollider);

    // 敵にコライダーを設定
    for (auto& enemy : enemies_)
    {
        if (enemy)
        {
            enemy->AddHitCollider(hitCollider);
        }
    }
}

void EnemyManager::SetOnEnemyFireMagic(EnemyBase::FireMagicCallback callback)
{
    onFireMagic_ = std::move(callback);

    // すでに出現している敵（出現待ちを含む）にも設定する
    for (auto& enemy : enemies_)
    {
        if (enemy)
        {
            enemy->SetOnFireMagic(onFireMagic_);
        }
    }
}

void EnemyManager::DrawInRange(const VECTOR& center, float range) const
{
    const float rangeSq = range * range;
    for (const auto& enemy : enemies_)
    {
        if (!enemy || enemy->IsDead() || !enemy->IsActive()) continue;

        VECTOR diff = VSub(enemy->GetTransform().pos, center);
        if (VDot(diff, diff) <= rangeSq)
        {
            enemy->Draw();
        }
    }
}

bool EnemyManager::HasActiveEnemyInRange(const VECTOR& center, float range) const
{
    const float rangeSq = range * range;
    for (const auto& enemy : enemies_)
    {
        if (!enemy || enemy->IsDead() || !enemy->IsActive()) continue;

        VECTOR diff = VSub(enemy->GetTransform().pos, center);
        if (VDot(diff, diff) <= rangeSq)
        {
            return true;
        }
    }
    return false;
}

bool EnemyManager::IsAnyOgreRoaring(void) const
{
    for (const auto& enemy : enemies_)
    {
        if (!enemy || enemy->IsDead() || !enemy->IsActive()) continue;

        const auto* ogre = dynamic_cast<const EnemyOgre*>(enemy.get());
        if (ogre && ogre->IsEvent())
        {
            return true;
        }
    }
    return false;
}

bool EnemyManager::IsAllEnemyDead(void) const
{
    // 出現条件待ちの敵がいる間は、全滅とは見なさない
    if (!pendingSpawns_.empty())
    {
        return false;
    }

    if (enemies_.empty())
    {
        return true; // または true（ステージの仕様に合わせて調整）
    }

    for (const auto& enemy : enemies_)
    {
        if (enemy)
        {
            if (enemy && !enemy->IsDead())
            {
                // 生きている敵が1体でもいれば false
                return false;
            }
        }
    }

    // すべての敵が死亡している
    return true;
}

void EnemyManager::SpawnFromCsv(std::shared_ptr<Player> player)
{
    // 条件付きの出現で使うため、プレイヤーを覚えておく
    player_ = player;
    pendingSpawns_.clear();

    const std::string AFTER_PREFIX = "AFTER_";

    for (const auto& spawn : EnemyDataTable::GetSpawns())
    {
        EnemyBase::ENEMY_TYPE type;
        if (!EnemyBase::NameToType(spawn.type, type))
        {
            continue;
        }

        const float* rotPtr = spawn.hasSpawnRotY ? &spawn.spawnRotYDeg : nullptr;

        if (spawn.condition.empty() || spawn.condition == "START")
        {
            SpawnEnemy(type, player, spawn.pos, true);
            continue;
        }

        EnemyBase::ENEMY_TYPE waitType;
        if (spawn.condition.compare(0, AFTER_PREFIX.size(), AFTER_PREFIX) == 0 &&
            EnemyBase::NameToType(spawn.condition.substr(AFTER_PREFIX.size()), waitType))
        {
            // ロード中にモデル複製・アニメ登録を済ませておき、出現時のフリーズを防ぐ
            auto standbyEnemy = SpawnEnemy(type, player, spawn.pos, false, rotPtr);
            pendingSpawns_.push_back({
                type, waitType, spawn.pos,
                spawn.spawnRotYDeg, spawn.hasSpawnRotY,
                standbyEnemy
                });
            continue;
        }

        OutputDebugStringA(("[EnemyManager] EnemySpawn.csv の出現条件を解釈できません: "
            + spawn.condition + "\n").c_str());
    }
}

std::shared_ptr<EnemyBase> EnemyManager::SpawnEnemy(EnemyBase::ENEMY_TYPE type,
    std::shared_ptr<Player> player, const VECTOR& spawnPos, bool isActive,
    const float* spawnRotYDeg)  
{
    std::shared_ptr<EnemyBase> newEnemy = nullptr;

    switch (type)
    {
    case EnemyBase::ENEMY_TYPE::ALTER:
    {
        auto alter = std::make_shared<EnemyAlter>();
        alter->SetPlayer(player);
        newEnemy = alter;
        break;
    }
    case EnemyBase::ENEMY_TYPE::OGRE:
    {
        auto ogre = std::make_shared<EnemyOgre>();
        ogre->SetPlayer(player);
        newEnemy = ogre;
        break;
    }
    case EnemyBase::ENEMY_TYPE::WIZARD:
    {
        auto wizard = std::make_shared<EnemyWizard>();
        wizard->SetPlayer(player);
        newEnemy = wizard;
        break;
    }
    default:
        break;
    }

    if (newEnemy)
    {
        if (spawnRotYDeg != nullptr)
        {
            newEnemy->SetSpawnRotY(*spawnRotYDeg);
        }
        else
        {
            newEnemy->ClearSpawnRotY();
        }

        newEnemy->SetPosition(spawnPos);
        newEnemy->SetOnFireMagic(onFireMagic_);
        newEnemy->Init();
        newEnemy->SetActive(isActive);

        for (const auto* hitCollider : hitColliders_)
        {
            newEnemy->AddHitCollider(hitCollider);
        }

        enemies_.push_back(newEnemy);
    }

    return newEnemy;
}

void EnemyManager::UpdatePendingSpawns(void)
{
    if (pendingSpawns_.empty() || !player_) return;

    for (auto it = pendingSpawns_.begin(); it != pendingSpawns_.end();)
    {
        if (!IsTypeAllDead(it->waitType))
        {
            ++it;
            continue;
        }

        std::shared_ptr<EnemyBase> spawned = it->preloadedEnemy;
        if (spawned)
        {
            if (it->hasSpawnRotY)
            {
                spawned->SetSpawnRotY(it->spawnRotYDeg);
                const float rad = AsoUtility::Deg2RadF(it->spawnRotYDeg);
                VECTOR dir = AsoUtility::VNormalize(VGet(sinf(rad), 0.0f, cosf(rad)));
                spawned->SetQuaRot(Quaternion::LookRotation(dir));
            }

            spawned->SetPosition(it->spawnPos);
            spawned->SetActive(true);
            spawned->Update();
            if (onEnemyAppear_)
            {
                onEnemyAppear_(spawned);
            }
        }

        it = pendingSpawns_.erase(it);
    }
}

bool EnemyManager::IsTypeAllDead(EnemyBase::ENEMY_TYPE type) const
{
    // まだ生きている敵がいる
    for (const auto& enemy : enemies_)
    {
        if (enemy && !enemy->IsDead() && enemy->IsActive() && enemy->GetEnemyType() == type)
        {
            return false;
        }
    }

    // その種類自身が出現待ちの場合も、全滅とは見なさない
    for (const auto& pending : pendingSpawns_)
    {
        if (pending.type == type && (!pending.preloadedEnemy || !pending.preloadedEnemy->IsDead()))
        {
            return false;
        }
    }

    return true;
}
