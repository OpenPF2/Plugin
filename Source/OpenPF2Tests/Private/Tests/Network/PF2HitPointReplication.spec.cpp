// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#if WITH_EDITOR

#include <AbilitySystemComponent.h>

#include <Engine/PackageMapClient.h>

#include <GameFramework/PlayerController.h>

#include "CharacterStats/PF2CharacterAttributeSet.h"

#include "Tests/PF2SpecBase.h"
#include "Tests/PF2TestCharacter.h"

#include "PF2ConnectedWorlds.h"

BEGIN_DEFINE_PF_SPEC(
	FPF2HitPointReplicationSpec,
	"OpenPF2.Network.HitPoints",
	EAutomationTestFlags::ProductFilter | EAutomationTestFlags::EditorContext
)
	/** Owns the connected session for one example. */
	FPF2ConnectedWorlds Worlds;

	/** Server-assigned identity used to find the same character in the client world. */
	FNetworkGUID CharacterId;

	/** Whether the client saw the initial value before the server applied the change. */
	bool bObservedBaseline = false;

	/** Advances the scenario one game tick at a time until replication completes or fails. */
	bool ObserveReplication(UWorld& Server, UWorld& Client);

	/** Reads the owned replica through the client's network driver and local ability system. */
	TOptional<float> ReadClientHitPoints(UWorld& Client) const;
END_DEFINE_PF_SPEC(FPF2HitPointReplicationSpec)

void FPF2HitPointReplicationSpec::Define()
{
	/** A dedicated server change must reach the owning player's local replica after the initial value. */
	LatentIt(
		TEXT("replicates a server change to the connected owner"),
		FTimespan::FromSeconds(60),
		[this](const FDoneDelegate& Done)
		{
			this->CharacterId       = FNetworkGUID();
			this->bObservedBaseline = false;

			this->Worlds.Run(
				*this,
				[this](UWorld& Server, UWorld& Client) { return this->ObserveReplication(Server, Client); },
				Done
			);
		}
	);

	LatentAfterEach(
		FTimespan::FromSeconds(30),
		[this](const FDoneDelegate& Done) { this->Worlds.Stop(*this, Done); }
	);
}

bool FPF2HitPointReplicationSpec::ObserveReplication(UWorld& Server, UWorld& Client)
{
	// Neither observation should be satisfied by the default attribute value.
	constexpr float InitialHitPoints = 20.0f,
	                UpdatedHitPoints = 13.0f;

	APlayerController* Controller = Server.GetFirstPlayerController();

	if (Controller == nullptr)
	{
		this->Worlds.SetProgress(TEXT("waiting for the server player controller"));
		return false;
	}

	APF2TestCharacter* Character = Cast<APF2TestCharacter>(Controller->GetPawn());

	if (Character == nullptr)
	{
		if (this->CharacterId.IsValid())
		{
			this->AddError(TEXT("The server lost possession of the test character."));
			return true;
		}

		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		Character = Server.SpawnActor<APF2TestCharacter>(Spawn);

		if (!this->TestNotNull(TEXT("Server spawned a test character"), Character))
		{
			return true;
		}

		Controller->Possess(Character);

		if (Controller->GetPawn() != Character)
		{
			this->AddError(TEXT("Server failed to possess the test character."));
			return true;
		}

		UAbilitySystemComponent* Asc = Character->GetAbilitySystemComponent();

		Asc->SetNumericAttributeBase(UPF2CharacterAttributeSet::GetMaxHitPointsAttribute(), InitialHitPoints);
		Asc->SetNumericAttributeBase(UPF2CharacterAttributeSet::GetHitPointsAttribute(), InitialHitPoints);
		return false;
	}

	if (!this->CharacterId.IsValid())
	{
		this->Worlds.SetProgress(TEXT("waiting for the server to assign a character network GUID"));
		this->CharacterId = Server.GetNetDriver()->GuidCache->GetNetGUID(Character);

		if (!this->CharacterId.IsValid())
		{
			return false;
		}
	}

	const TOptional<float> Observed = this->ReadClientHitPoints(Client);
	const float Expected = this->bObservedBaseline ? UpdatedHitPoints : InitialHitPoints;
	UAbilitySystemComponent* Asc = Character->GetAbilitySystemComponent();
	const FGameplayAttribute HitPoints = UPF2CharacterAttributeSet::GetHitPointsAttribute();

	if (!this->TestEqual(TEXT("Dedicated server HP"), Asc->GetNumericAttribute(HitPoints), Expected))
	{
		return true;
	}

	if (!Observed.IsSet() || (Observed.GetValue() != Expected))
	{
		const FString Actual = Observed.IsSet() ? FString::SanitizeFloat(Observed.GetValue()) : TEXT("no owned replica");

		this->Worlds.SetProgress(FString::Printf(
			TEXT("waiting for owner HP on character %s (server %.0f, client %s)"),
			*this->CharacterId.ToString(),
			Expected,
			*Actual
		));
		return false;
	}

	this->AddInfo(FString::Printf(
		TEXT("Dedicated server and connected owner observed character %s at %.0f HP."),
		*this->CharacterId.ToString(),
		Observed.GetValue()
	));

	if (!this->bObservedBaseline)
	{
		this->bObservedBaseline = true;
		this->Worlds.SetProgress(TEXT("waiting for the owner to receive the server HP change"));
		Asc->SetNumericAttributeBase(HitPoints, UpdatedHitPoints);
		return false;
	}

	return true;
}

TOptional<float> FPF2HitPointReplicationSpec::ReadClientHitPoints(UWorld& Client) const
{
	const APF2TestCharacter* Replica = Cast<APF2TestCharacter>(
		Client.GetNetDriver()->GuidCache->GetObjectFromNetGUID(this->CharacterId, false)
	);

	if ((Replica == nullptr) || (Replica->GetWorld() != &Client) || Replica->HasAuthority() ||
	    !Replica->IsLocallyControlled() || (Replica->GetController() != Client.GetFirstPlayerController()))
	{
		return {};
	}

	const UAbilitySystemComponent* Asc = Replica->GetAbilitySystemComponent();

	if (Asc->GetAvatarActor() != Replica)
	{
		return {};
	}

	return Asc->GetNumericAttribute(UPF2CharacterAttributeSet::GetHitPointsAttribute());
}

#endif
