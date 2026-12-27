// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include "Abilities/PF2GameplayAbilityBase.h"

#include "PF2TestExternalGameplayAbility.generated.h"

/**
 * Verifies that another module can link a native subclass of the framework's gameplay ability base.
 *
 * Leave the inherited methods unmodified so the test module must resolve them from OpenPF2GameFramework.
 */
UCLASS()
class UPF2TestExternalGameplayAbility : public UPF2GameplayAbilityBase
{
	GENERATED_BODY()
};
