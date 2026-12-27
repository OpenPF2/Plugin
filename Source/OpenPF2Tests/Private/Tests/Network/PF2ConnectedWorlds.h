// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#if WITH_EDITOR

#include <Editor.h>
#include <PlayInEditorDataTypes.h>

#include <Containers/Ticker.h>

#include <Engine/NetConnection.h>
#include <Engine/NetDriver.h>
#include <Engine/World.h>

#include <GameFramework/GameModeBase.h>

#include <Misc/AutomationTest.h>

#include <Settings/LevelEditorPlaySettings.h>

#include <UObject/StrongObjectPtr.h>

/**
 * Owns a dedicated server and one connected player in an isolated editor session.
 *
 * A spec supplies a game-thread check that returns true once its observations are complete.
 * The fixture waits for both participants and owns teardown even on a failed observation.
 */
class FPF2ConnectedWorlds
{
private:
	/** Keeps the session-specific settings alive while the editor processes the request. */
	TStrongObjectPtr<ULevelEditorPlaySettings> Settings;

	/** Identifies the pending game-thread poll so teardown can cancel an unfinished check. */
	FTSTicker::FDelegateHandle PollHandle;

	/** Whether a server and client have already established a connection for this run. */
	bool bConnected = false;

	/** Most recent scenario observation for a timeout or disconnect diagnostic. */
	FString Progress;

public:
	/** Records the last role, actor and observation while waiting for a network update. */
	void SetProgress(const FString& Description)
	{
		this->Progress = Description;
	}

	/**
	 * Starts PIE and polls the scenario while both worlds have live network connections.
	 *
	 * @param Spec
	 *     Receives startup and connection errors.
	 * @param Observe
	 *     Runs against the server and client worlds, in that order.
	 * @param Done
	 *     Advances the spec to cleanup.
	 */
	void Run(
		FAutomationTestBase&              Spec,
		TFunction<bool(UWorld&, UWorld&)> Observe,
		const FDoneDelegate&              Done
	)
	{
		if ((GEditor == nullptr) || GEditor->IsPlaySessionInProgress() || HasPlayWorld())
		{
			Spec.AddError(TEXT("The network spec requires an idle editor."));
			Done.ExecuteIfBound();
			return;
		}

		this->Progress = TEXT("waiting for the dedicated server and client to connect");
		this->Settings.Reset(NewObject<ULevelEditorPlaySettings>());
		this->Settings->SetPlayNetMode(PIE_Client);
		this->Settings->SetRunUnderOneProcess(true);
		this->Settings->SetPlayNumberOfClients(1);

		FRequestPlaySessionParams Request;
		Request.EditorPlaySettings = this->Settings.Get();
		Request.GlobalMapOverride  = TEXT("/Engine/Maps/Entry");
		Request.GameModeOverride   = AGameModeBase::StaticClass();

		GEditor->RequestPlaySession(Request);

		// Leave time for the latent cleanup hook before the enclosing spec times out.
		constexpr double ConnectionAndReplicationTimeout = 45.0;
		const double Deadline = FPlatformTime::Seconds() + ConnectionAndReplicationTimeout;

		this->PollHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
			[this, &Spec, Observe = MoveTemp(Observe), Done, Deadline](float)
			{
				if (FPlatformTime::Seconds() >= Deadline)
				{
					Spec.AddError(FString::Printf(TEXT("Network scenario timed out while %s."), *this->Progress));
					Done.ExecuteIfBound();
					return false;
				}

				UWorld* Server = nullptr;
				UWorld* Client = nullptr;

				for (const FWorldContext& Context : GEngine->GetWorldContexts())
				{
					UWorld* World = Context.World();

					if ((Context.WorldType != EWorldType::PIE) || (World == nullptr) || !World->HasBegunPlay())
					{
						continue;
					}

					if (World->GetNetMode() == NM_DedicatedServer)
					{
						Server = World;
					}
					else if (World->GetNetMode() == NM_Client)
					{
						Client = World;
					}
				}

				if (IsConnected(Server, Client))
				{
					this->bConnected = true;

					if (!Observe(*Server, *Client))
					{
						return true;
					}
				}
				else if (this->bConnected || !GEditor->IsPlaySessionInProgress())
				{
					Spec.AddError(FString::Printf(TEXT("Lost a participant while %s."), *this->Progress));
				}
				else
				{
					return true;
				}

				Done.ExecuteIfBound();
				return false;
			}
		));
	}

	/**
	 * Ends only the session started by this fixture and waits for its worlds to disappear.
	 *
	 * @param Spec
	 *     Receives teardown diagnostics.
	 * @param Done
	 *     Completes the cleanup hook after PIE shuts down.
	 */
	void Stop(FAutomationTestBase& Spec, const FDoneDelegate& Done)
	{
		FTSTicker::GetCoreTicker().RemoveTicker(this->PollHandle);
		this->bConnected = false;

		if (!this->Settings.IsValid())
		{
			Done.ExecuteIfBound();
			return;
		}

		if (GEditor->IsPlaySessionRequestQueued())
		{
			GEditor->CancelRequestPlaySession();
		}
		else if (GEditor->IsPlayingSessionInEditor())
		{
			GEditor->RequestEndPlayMap();
		}

		// Report a stalled shutdown before the cleanup hook's outer timeout.
		constexpr double ShutdownTimeout = 20.0;
		const double Deadline = FPlatformTime::Seconds() + ShutdownTimeout;

		this->PollHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
			[this, &Spec, Done, Deadline](float)
			{
				if (GEditor->IsPlaySessionInProgress() || HasPlayWorld())
				{
					if (FPlatformTime::Seconds() < Deadline)
					{
						return true;
					}

					Spec.AddError(TEXT("PIE did not release the server and client worlds during teardown."));
				}

				this->Settings.Reset();
				Done.ExecuteIfBound();
				return false;
			}
		));
	}

private:
	/** @return Whether an editor play world still exists, including one pending teardown. */
	static bool HasPlayWorld()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::PIE)
			{
				return true;
			}
		}

		return false;
	}

	/** Checks that both network drivers have established their ends of the loopback connection. */
	static bool IsConnected(UWorld* Server, UWorld* Client)
	{
		UNetDriver* ServerDriver = (Server != nullptr) ? Server->GetNetDriver() : nullptr;
		UNetDriver* ClientDriver = (Client != nullptr) ? Client->GetNetDriver() : nullptr;

		return (ServerDriver != nullptr) && (ServerDriver->ClientConnections.Num() == 1) &&
		       (ServerDriver->ClientConnections[0] != nullptr) &&
		       (ClientDriver != nullptr) && (ClientDriver->ServerConnection != nullptr) &&
		       (ClientDriver->ServerConnection->GetConnectionState() == USOCK_Open) &&
		       (ServerDriver->ClientConnections[0]->GetConnectionState() == USOCK_Open);
	}
};

#endif
