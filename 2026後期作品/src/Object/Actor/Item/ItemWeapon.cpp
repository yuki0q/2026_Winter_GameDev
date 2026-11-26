#include <DxLib.h>
#include "../../../Manager/ResourceManager.h"
#include "../../../Utility/AsoUtility.h"
#include "../Weapon/WeaponBase.h"
#include "ItemWeapon.h"

ItemWeapon::ItemWeapon(TYPE type, const VECTOR& pos, const VECTOR& scl, const VECTOR& rot)
    :
    ItemBase(type, pos, scl, rot)
{
}

ItemWeapon::~ItemWeapon(void)
{
}

void ItemWeapon::Init(void)
{
    // どの武器のモデルを使うかは、item_param.csv の weapon 列で決まる
    // 武器を増やす時は、ここに case を足す（モデルは ResourceManager::SRC に登録する）
    int modelId = -1;

    switch (NameToWeaponType(param_.weapon))
    {
    case WEAPON_TYPE::SWORD:
        modelId = resMng_.LoadModelDuplicate(ResourceManager::SRC::MDL_SWORD);
        break;
    case WEAPON_TYPE::GREAT_SWORD:
        modelId = resMng_.LoadModelDuplicate(ResourceManager::SRC::MDL_GREAT_SWORD);
        break;
    default:
        break;
    }

    // 読み込めなかった場合は、Draw で代わりの形を表示する
    if (modelId != -1)
    {
        transform_.SetModel(modelId);
    }
    transform_.Update();
}

void ItemWeapon::Update(void)
{
    // 見つけやすいように、Y軸でゆっくり回転させる
    transform_.quaRot = Quaternion::Mult(transform_.quaRot,
        Quaternion::AngleAxis(SPIN_SPEED_RAD, AsoUtility::AXIS_Y));

    ItemBase::Update();
}

void ItemWeapon::Draw(void)
{
    if (isCollected_) return;

    if (transform_.modelId != -1)
    {
        ItemBase::Draw();
        return;
    }

    // モデルが無い場合の代替表示（銀色の棒）
    VECTOR bottom = VAdd(transform_.pos, VGet(0.0f, -40.0f, 0.0f));
    VECTOR top = VAdd(transform_.pos, VGet(0.0f, 60.0f, 0.0f));
    DrawCapsule3D(bottom, top, 8.0f, 8, GetColor(200, 200, 210), GetColor(255, 255, 255), TRUE);
}

void ItemWeapon::OnApplyEffect(std::shared_ptr<Player> player)
{
    // 装備は、バッグ画面から ItemManager::EquipFromBag が行う
}
