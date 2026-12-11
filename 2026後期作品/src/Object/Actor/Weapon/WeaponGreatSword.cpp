#include "WeaponGreatSword.h"
#include "../../Collider/ColliderCapsule.h"

WeaponGreatSword::WeaponGreatSword(void)
{
    type_ = WEAPON_TYPE::GREAT_SWORD;
}

WeaponGreatSword::~WeaponGreatSword(void)
{
}

void WeaponGreatSword::Init(int ownerModelId, int attachFrameIndex, int modelHandle,
    const VECTOR& scale, const VECTOR& localPos, const VECTOR& localRot)
{
    WeaponBase::Init(ownerModelId, attachFrameIndex, modelHandle, scale, localPos, localRot);
    InitCapsuleCollider();
}
