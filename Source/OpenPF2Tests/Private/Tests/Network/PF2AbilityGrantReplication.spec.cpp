// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#if WITH_EDITOR

#include <AbilitySystemComponent.h>

#include <GameFramework/PlayerController.h>

#include "Tests/PF2SpecBase.h"

#include "PF2ConnectedWorlds.h"
#include "PF2TestAbilityGrantCharacter.h"

BEGIN_DEFINE_PF_SPEC(
	FPF2AbilityGrantReplicationSpec,
	"OpenPF2.Network.ComponentGrants",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags::EditorContext
)
	/** Connected server and owner for one registration order. */
	FPF2ConnectedWorlds Worlds;

	/** The authority pawn must remain possessed throughout replication. */
	TWeakObjectPtr<APF2TestAbilityGrantCharacter> ServerCharacter;

	/** The two handles assigned during initial possession, before refreshing the character. */
	TArray<FGameplayAbilitySpecHandle> InitialHandles;

	/** Reads only the fixture ability, preserving GAS grant order. */
	static TArray<FGameplayAbilitySpec> ReadGrants(APF2TestAbilityGrantCharacter& Character);

	/** Checks source identity against components in the participant's own world. */
	void CheckSources(APF2TestAbilityGrantCharacter& Character, const TArray<FGameplayAbilitySpec>& Grants);

	/** Possesses once on the server and waits for the owning client's independent observations. */
	bool ObserveGrants(UWorld& Server, UWorld& Client, bool Reverse);
END_DEFINE_PF_SPEC(FPF2AbilityGrantReplicationSpec)

void FPF2AbilityGrantReplicationSpec::Define()
{
	for (const bool Reverse : { false, true })
	{
		LatentIt(
			Reverse ? TEXT("preserves grants with reverse registration") : TEXT("preserves grants after two refreshes"),
			FTimespan::FromSeconds(60),
			[this, Reverse](const FDoneDelegate& Done)
			{
				this->ServerCharacter.Reset();
				this->InitialHandles.Reset();
				this->Worlds.Run(
					*this,
					[this, Reverse](UWorld& Server, UWorld& Client) { return this->ObserveGrants(Server, Client, Reverse); },
					Done
				);
			}
		);
	}

	LatentAfterEach(
		FTimespan::FromSeconds(30),
		[this](const FDoneDelegate& Done) { this->Worlds.Stop(*this, Done); }
	);
}

TArray<FGameplayAbilitySpec> FPF2AbilityGrantReplicationSpec::ReadGrants(APF2TestAbilityGrantCharacter& Character)
{
	return Character.GetAbilitySystemComponent()->GetActivatableAbilities().FilterByPredicate(
		[](const FGameplayAbilitySpec& Spec)
		{
			return Spec.Ability && Spec.Ability->IsA<UPF2TestExternalGameplayAbility>();
		}
	);
}

void FPF2AbilityGrantReplicationSpec::CheckSources(
	APF2TestAbilityGrantCharacter& Character,
	const TArray<FGameplayAbilitySpec>& Grants
)
{
	if (!this->TestEqual(TEXT("One grant per source"), Grants.Num(), 2))
	{
		return;
	}

	this->TestTrue(TEXT("First source is local equipment"), Grants[0].SourceObject.Get() == Character.Equipment.Get());
	this->TestTrue(TEXT("Second source is local training"), Grants[1].SourceObject.Get() == Character.Training.Get());
	this->TestTrue(TEXT("Equipment keeps the initial server handle"), Grants[0].Handle == this->InitialHandles[0]);
	this->TestTrue(TEXT("Training keeps the initial server handle"), Grants[1].Handle == this->InitialHandles[1]);
}

bool FPF2AbilityGrantReplicationSpec::ObserveGrants(UWorld& Server, UWorld& Client, const bool Reverse)
{
	APlayerController* Controller = Server.GetFirstPlayerController();

	if (this->InitialHandles.IsEmpty())
	{
		if (Controller == nullptr)
		{
			this->Worlds.SetProgress(TEXT("waiting for the server controller"));
			return false;
		}

		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		auto* Character = Server.SpawnActor<APF2TestAbilityGrantCharacter>(Spawn);

		if (!this->TestNotNull(TEXT("Spawned the contributing character"), Character))
		{
			return true;
		}

		this->ServerCharacter = Character;
		Character->Equipment->UnregisterComponent();
		Character->Training->UnregisterComponent();
		(Reverse ? Character->Training : Character->Equipment)->RegisterComponent();
		(Reverse ? Character->Equipment : Character->Training)->RegisterComponent();
		Controller->Possess(Character);

		const TArray<FGameplayAbilitySpec> Grants = ReadGrants(*Character);
		if (!this->TestEqual(TEXT("Both sources granted during possession"), Grants.Num(), 2))
		{
			return true;
		}

		for (const FGameplayAbilitySpec& Grant : Grants)
		{
			this->TestTrue(TEXT("Valid initial handle"), Grant.Handle.IsValid());
			this->InitialHandles.Add(Grant.Handle);
		}
		this->TestTrue(TEXT("Distinct handles"), Grants[0].Handle != Grants[1].Handle);
		this->CheckSources(*Character, Grants);
		Character->InitializeOrRefreshAbilities();
		Character->InitializeOrRefreshAbilities();
		this->CheckSources(*Character, ReadGrants(*Character));
		return false;
	}

	if (!this->ServerCharacter.IsValid() || (Controller == nullptr) ||
	    (Controller->GetPawn() != this->ServerCharacter.Get()))
	{
		this->AddError(TEXT("Server lost the contributing character."));
		return true;
	}

	APlayerController* Owner = Client.GetFirstPlayerController();
	auto* Replica = Owner ? Cast<APF2TestAbilityGrantCharacter>(Owner->GetPawn()) : nullptr;

	if (!Replica || Replica->HasAuthority() || !Replica->IsLocallyControlled() ||
	    (Replica->GetAbilitySystemComponent()->GetAvatarActor() != Replica))
	{
		this->Worlds.SetProgress(TEXT("waiting for the local owning character"));
		return false;
	}

	const TArray<FGameplayAbilitySpec> Grants = ReadGrants(*Replica);
	if ((Grants.Num() < 2) || !Grants[0].SourceObject.IsValid() || !Grants[1].SourceObject.IsValid())
	{
		this->Worlds.SetProgress(TEXT("waiting for both replicated grants and their source components"));
		return false;
	}

	this->CheckSources(*Replica, Grants);
	this->CheckSources(*this->ServerCharacter.Get(), ReadGrants(*this->ServerCharacter.Get()));
	return true;
}

#endif
