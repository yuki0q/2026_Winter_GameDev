#pragma once
#include <DxLib.h>
#include <EffekseerForDXLib.h>
#include <map>

class TopBase;

class EffekseerEffect
{
public:
    // シングルトン（生成・取得・削除）
    static void CreateInstance(void) { if (instance_ == nullptr) { instance_ = new EffekseerEffect(); } };
    static EffekseerEffect* GetInstance(void) { return instance_; };
    static void DeleteInstance(void) { if (instance_ != nullptr) { delete instance_; instance_ = nullptr; } }

private:
    // 静的インスタンス
    static EffekseerEffect* instance_;
private:
    // デフォルトコンストラクタをprivateにして、外部から生成できない様にする
    EffekseerEffect(void);
    // デストラクタも同様
    ~EffekseerEffect(void);

    // コピー・ムーブ操作を禁止
    EffekseerEffect(const EffekseerEffect&) = delete;
    EffekseerEffect& operator=(const EffekseerEffect&) = delete;
    EffekseerEffect(EffekseerEffect&&) = delete;
    EffekseerEffect& operator=(EffekseerEffect&&) = delete;

public:


	// 初期化
	void Init(void);
    
	// 更新
	void Update(void);

	// 描画
	void Draw(void);

	// 解放
	void Release(void);

    // デリート
	void Delete(void);

    void FireLightEffect(const VECTOR& pos,const VECTOR& scl, const VECTOR& rot);
    void AttackLightEffect(const VECTOR& pos,const VECTOR& scl, const VECTOR& rot);
    int UltSlashEffect(const VECTOR& pos, const VECTOR& scl, const VECTOR& rot);
    int HitEffect(const VECTOR& pos, const VECTOR& scl, const VECTOR& rot);

    void TrailUpdate(TopBase* top, VECTOR& pos);
    void TrailStop(TopBase* top);

    void SlashLightStart(const VECTOR& pos, const VECTOR& scl, const VECTOR& rot);
    void SlashLightUpdate(const VECTOR& pos, const VECTOR& rot);
    void SlashLightStop(void);
    bool IsSlashLightPlaying(void) const;

    /*void SkillStart(TopBase* top, const int type);
    void SkillUpdate(TopBase* top, VECTOR& pos);
    void SkillStop(TopBase* top);*/

    void ClearAllTrails(void);

    void ChargeEffectStart(int level, const VECTOR& pos, const VECTOR& scl, const VECTOR& rot);
    void ChargeEffectUpdate(const VECTOR& pos, const VECTOR& rot);
    void ChargeEffectStop(void);
    bool IsChargeEffectPlaying(void) const;

    void ChargeSlashStart(const VECTOR& pos, const VECTOR& scl, const VECTOR& rot);
    void ChargeSlashUpdate(const VECTOR& pos, const VECTOR& rot);
    void ChargeSlashStop(void);
    bool IsChargeSlashPlaying(void) const;

private:

    // エフェクト
    int effFireLight_;
    int effAttackLight_;
    int effSlashLight_;
    int effUltSlash_;
    int effHit_;

    int playFireLight_;
    int playAtackLight_;
    int playSlashLight_;

    int playNowTrail_;

    int playSkill_;

    int effCharge_[3] = { -1, -1, -1 }; // charge01 / charge02 / charge03
    int playCharge_ = -1;

    int effChargeSlash_ = -1;
    int playChargeSlash_ = -1;

    std::map<TopBase*, int> activeTrails_;
    std::map<TopBase*, int> activeSkills_;
};
