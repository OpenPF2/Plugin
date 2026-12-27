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

#include <AbilitySystemComponent.h>
#include <GameplayEffect.h>

#include "Abilities/PF2EffectCauseWrapper.h"
#include "Abilities/Attacks/PF2AttackAttributeSet.h"
#include "Abilities/Attacks/PF2RollWeaponAttackExecution.h"

#include "CharacterStats/PF2CharacterAttributeSet.h"

#include "Libraries/PF2AttackStatLibrary.h"

#include "Tests/PF2SpecBase.h"
#include "Tests/PF2TestCharacter.h"

#include "PF2ScopedTestDice.h"
#include "PF2TestCheckWeapon.h"

BEGIN_DEFINE_PF_SPEC(
	FPF2WeaponAttackCheckSpec,
	"OpenPF2.Libraries.WeaponAttackCheck",
	EAutomationTestFlags::ProductFilter | EnhancedAutomationApplicationContextMask
)
	/** Spawns a participant without automatic possession or derived passives that could replace the test values. */
	APF2TestCharacter* SpawnParticipant();

	/** Runs one weapon execution and returns the target's recorded attack attributes. */
	UAbilitySystemComponent* Attack(int32 Seed, float StrengthModifier);
END_DEFINE_PF_SPEC(FPF2WeaponAttackCheckSpec)

APF2TestCharacter* FPF2WeaponAttackCheckSpec::SpawnParticipant()
{
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	auto* Character = this->World->SpawnActor<APF2TestCharacter>(Spawn);
	Character->AutoPossessAI = EAutoPossessAI::Disabled;
	Character->GetAbilitySystemComponent()->InitAbilityActorInfo(Character, Character);
	return Character;
}

void FPF2WeaponAttackCheckSpec::Define()
{
	BeforeEach([this]() { this->SetupWorld(); });
	AfterEach([this]() { this->DestroyWorld(); });

	// Source: Pathfinder 2E Core Rulebook, Chapter 9, page 445, "Step 4: Determine the Degree of Success and Effect".
	It(TEXT("downgrades a natural 1 plus 22 against AC 20 from success to failure"), [this]()
	{
		UAbilitySystemComponent* Target = this->Attack(18, 22.0f);

		this->TestEqual(
			TEXT("The execution writes failure to the target's attack result"),
			Target->GetNumericAttribute(UPF2AttackAttributeSet::GetTmpAttackDegreeOfSuccessAttribute()),
			static_cast<float>(EPF2DegreeOfSuccess::Failure)
		);
		this->TestEqual(
			TEXT("No damage on failure"),
			Target->GetNumericAttribute(UPF2AttackAttributeSet::GetTmpDmgTypePhysicalBludgeoningAttribute()),
			0.0f
		);
	});

	// Source: Pathfinder 2E Core Rulebook, Chapter 6, page 278, "Attack Rolls" and "Damage Rolls".
	It(TEXT("uses the Strength modifier once each for an ordinary hit and damage"), [this]()
	{
		UAbilitySystemComponent* Target = this->Attack(6, 10.0f);

		this->TestEqual(
			TEXT("10 plus 10 meets AC 20"),
			Target->GetNumericAttribute(UPF2AttackAttributeSet::GetTmpAttackDegreeOfSuccessAttribute()),
			static_cast<float>(EPF2DegreeOfSuccess::Success)
		);
		this->TestEqual(
			TEXT("6 on the damage die plus 10 Strength"),
			Target->GetNumericAttribute(UPF2AttackAttributeSet::GetTmpDmgTypePhysicalBludgeoningAttribute()),
			16.0f
		);
	});
}

UAbilitySystemComponent* FPF2WeaponAttackCheckSpec::Attack(const int32 Seed, const float StrengthModifier)
{
	APF2TestCharacter* Attacker = this->SpawnParticipant();
	APF2TestCharacter* Defender = this->SpawnParticipant();

	this->BeginPlay();

	UAbilitySystemComponent* Source = Attacker->GetAbilitySystemComponent();
	UAbilitySystemComponent* Target = Defender->GetAbilitySystemComponent();
	Source->SetNumericAttributeBase(UPF2CharacterAttributeSet::GetAbStrengthModifierAttribute(), StrengthModifier);
	Source->SetNumericAttributeBase(UPF2AttackAttributeSet::GetTmpDmgRollCountAttribute(), 1.0f);
	Source->SetNumericAttributeBase(UPF2AttackAttributeSet::GetTmpDmgRollSizeAttribute(), 6.0f);
	Source->SetNumericAttributeBase(UPF2AttackAttributeSet::GetTmpAttackRollCountAttribute(), 1.0f);
	Source->SetNumericAttributeBase(UPF2AttackAttributeSet::GetTmpAttackRollSizeAttribute(), 20.0f);
	Target->SetNumericAttributeBase(UPF2CharacterAttributeSet::GetArmorClassAttribute(), 20.0f);

	auto* Weapon = NewObject<UPF2TestCheckWeapon>(Attacker);
	auto* Effect = NewObject<UGameplayEffect>();
	Effect->DurationPolicy = EGameplayEffectDurationType::Instant;
	Effect->Executions.AddDefaulted_GetRef().CalculationClass = UPF2RollWeaponAttackExecution::StaticClass();

	FGameplayEffectContextHandle Context = Source->MakeEffectContext();
	Context.AddInstigator(Attacker, Weapon->ToEffectCauser(Attacker));
	const FGameplayEffectSpec Spec(Effect, Context, 1.0f);

	const FPF2ScopedTestDice Dice(Seed);
	Source->ApplyGameplayEffectSpecToTarget(Spec, Target);

	return Target;
}
