// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include "Actors/Components/PF2AbilityGrantComponent.h"

#include "Tests/PF2TestCharacter.h"
#include "Tests/PF2TestExternalGameplayAbility.h"

#include "PF2TestAbilityGrantCharacter.generated.h"

/** Two distinct sources intentionally contribute the same ability class to expose class-keyed deduplication. */
UCLASS()
class APF2TestAbilityGrantCharacter : public APF2TestCharacter
{
	GENERATED_BODY()

public:
	/** First grant in lexical source order. */
	UPROPERTY()
	TObjectPtr<UPF2AbilityGrantComponent> Equipment;

	/** Second grant in lexical source order. */
	UPROPERTY()
	TObjectPtr<UPF2AbilityGrantComponent> Training;

	explicit APF2TestAbilityGrantCharacter()
	{
		// A pawn placed before BeginPlay would otherwise receive an AI controller before the spec can configure it.
		this->AutoPossessAI = EAutoPossessAI::Disabled;

		this->Equipment = this->CreateDefaultSubobject<UPF2AbilityGrantComponent>(TEXT("EquipmentGrant"));
		this->Equipment->SourceId = TEXT("Equipment");
		this->Equipment->Ability  = UPF2TestExternalGameplayAbility::StaticClass();

		this->Training = this->CreateDefaultSubobject<UPF2AbilityGrantComponent>(TEXT("TrainingGrant"));
		this->Training->SourceId = TEXT("Training");
		this->Training->Ability  = UPF2TestExternalGameplayAbility::StaticClass();
	}
};
