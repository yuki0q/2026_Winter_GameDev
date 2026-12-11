#include "WeaponSword.h"
#include "../../Collider/ColliderCapsule.h"

WeaponSword::WeaponSword(void)
{
    type_ = WEAPON_TYPE::SWORD;
}

WeaponSword::~WeaponSword(void)
{
}

void WeaponSword::Init(int ownerModelId, int attachFrameIndex, int modelHandle,
    const VECTOR& scale, const VECTOR& localPos, const VECTOR& localRot)
{
    WeaponBase::Init(ownerModelId, attachFrameIndex, modelHandle, scale, localPos, localRot);
    InitCapsuleCollider();
}