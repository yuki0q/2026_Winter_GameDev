#pragma once
#include "ItemBase.h"

// マップに落ちている武器（装備品）
// 拾うとバッグに入り、バッグ画面から装備する（装備の処理は ItemManager が行う）
// どの武器かは item_param.csv の weapon 列で決まる
class ItemWeapon : public ItemBase
{
public:

    ItemWeapon(TYPE type, const VECTOR& pos, const VECTOR& scl, const VECTOR& rot);
    ~ItemWeapon(void) override;

    void Init(void) override;
    void Update(void) override;
    void Draw(void) override;

    // 装備品は、バッグから装備した時に効果が出るので、ここでは何もしない
    void OnApplyEffect(std::shared_ptr<Player> player) override;

private:

    // 回転速度（ラジアン/フレーム）
    static constexpr float SPIN_SPEED_RAD = 0.02f;
};
