// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// Content from Pathfinder 2nd Edition is licensed under the Open Game License (OGL) v1.0a, subject to the following:
//   - Open Game License v 1.0a, Copyright 2000, Wizards of the Coast, Inc.
//   - System Reference Document, Copyright 2000, Wizards of the Coast, Inc.
//   - Pathfinder Core Rulebook (Second Edition), Copyright 2019, Paizo Inc.
//
// Except for material designated as Product Identity, the game mechanics and logic in this file are Open Game Content,
// as defined in the Open Game License version 1.0a, Section 1(d) (see accompanying LICENSE.TXT). No portion of this
// file other than the material designated as Open Game Content may be reproduced in any form without written
// permission.

#pragma once

#include "GameplayTags/DamageTypes.h"

#include "Items/Weapons/PF2Weapon.h"

#include "PF2TestCheckWeapon.generated.h"

/** A Strength-based weapon without any proficiency tags, suitable for checking an isolated attack modifier. */
UCLASS()
class UPF2TestCheckWeapon : public UPF2Weapon
{
	GENERATED_BODY()

public:
	explicit UPF2TestCheckWeapon()
	{
		// Source: Pathfinder 2E Core Rulebook, Chapter 9, page 452, "Damage Types".
		this->DamageType = Pf2TagDamageTypePhysicalBludgeoning;
	}
};
