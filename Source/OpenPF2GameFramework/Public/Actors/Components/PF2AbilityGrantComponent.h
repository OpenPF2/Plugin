// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <Components/ActorComponent.h>

#include "PF2AbilityGrantComponent.generated.h"

class UGameplayAbility;

/**
 * Contributes one ability when the owning PF2 character first initializes its ability system.
 *
 * Create a default subobject on the character so the owner can resolve the spec's source object by name.
 * Configure it before possession. Changing or removing components after initialization does not update grants.
 */
UCLASS()
class OPENPF2GAMEFRAMEWORK_API UPF2AbilityGrantComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Stable, non-empty identifier unique among this character's registered contributors. */
	UPROPERTY(EditDefaultsOnly, Category="OpenPF2|Abilities")
	FName SourceId;

	/** Concrete ability to grant at the character's level. Different sources may grant the same class. */
	UPROPERTY(EditDefaultsOnly, Category="OpenPF2|Abilities")
	TSubclassOf<UGameplayAbility> Ability;
};
