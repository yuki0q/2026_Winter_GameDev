#include "WeaponAxe.h"
#include "../../Collider/ColliderCapsule.h"

WeaponAxe::WeaponAxe(void)
{
    type_ = WEAPON_TYPE::AXE;
}

WeaponAxe::~WeaponAxe(void)
{
}

void WeaponAxe::Init(int ownerModelId, int attachFrameIndex, int modelHandle,
    const VECTOR& scale, const VECTOR& localPos, const VECTOR& localRot)
{
    WeaponBase::Init(ownerModelId, attachFrameIndex, modelHandle, scale, localPos, localRot);
    InitCapsuleCollider();
}
