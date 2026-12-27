// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <AbilitySystemComponent.h>

#include "Tests/PF2SpecBase.h"

#include "PF2TestAbilityGrantCharacter.h"

BEGIN_DEFINE_PF_SPEC(
	FPF2AbilityGrantValidationSpec,
	"OpenPF2.Characters.ComponentGrants",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags::EditorContext
)
	/** A fresh character whose second grant can be misconfigured before initialization. */
	APF2TestAbilityGrantCharacter* Character = nullptr;

	/** Initializes twice and verifies that the invalid group did not partially grant a valid sibling. */
	void ExpectRejectedGroup();
END_DEFINE_PF_SPEC(FPF2AbilityGrantValidationSpec)

void FPF2AbilityGrantValidationSpec::Define()
{
	BeforeEach([this]()
	{
		this->SetupWorld();
		this->Character = this->World->SpawnActor<APF2TestAbilityGrantCharacter>();
		this->BeginPlay();
		this->TestNull(
			TEXT("No grant before explicit initialization"),
			this->Character->GetAbilitySystemComponent()->FindAbilitySpecFromClass(
				UPF2TestExternalGameplayAbility::StaticClass()
			)
		);
	});

	AfterEach([this]()
	{
		this->Character = nullptr;
		this->DestroyWorld();
	});

	It(TEXT("rejects duplicate source identifiers before granting either ability"), [this]()
	{
		this->Character->Training->SourceId = this->Character->Equipment->SourceId;
		this->ExpectRejectedGroup();
	});

	It(TEXT("rejects an empty source identifier before granting either ability"), [this]()
	{
		this->Character->Training->SourceId = NAME_None;
		this->ExpectRejectedGroup();
	});

	It(TEXT("rejects a missing ability class before granting either ability"), [this]()
	{
		this->Character->Training->Ability = nullptr;
		this->ExpectRejectedGroup();
	});

	It(TEXT("ignores unregistered contributors"), [this]()
	{
		this->Character->Training->UnregisterComponent();
		this->Character->InitializeOrRefreshAbilities();

		int32 Count = 0;
		for (const auto& Spec : this->Character->GetAbilitySystemComponent()->GetActivatableAbilities())
		{
			if (Spec.Ability && Spec.Ability->IsA<UPF2TestExternalGameplayAbility>())
			{
				++Count;
				this->TestTrue(TEXT("Registered source"), Spec.SourceObject.Get() == this->Character->Equipment.Get());
			}
		}
		this->TestEqual(TEXT("Only equipment grants an ability"), Count, 1);
	});
}

void FPF2AbilityGrantValidationSpec::ExpectRejectedGroup()
{
	this->AddExpectedError(TEXT("Invalid ability contribution"), EAutomationExpectedErrorFlags::Contains, 1);
	this->Character->InitializeOrRefreshAbilities();
	this->Character->InitializeOrRefreshAbilities();

	this->TestNull(
		TEXT("No partial contribution"),
		this->Character->GetAbilitySystemComponent()->FindAbilitySpecFromClass(UPF2TestExternalGameplayAbility::StaticClass())
	);
}
