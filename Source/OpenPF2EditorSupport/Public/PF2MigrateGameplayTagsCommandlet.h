// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include "PF2RenameGameplayTagsCommandlet.h"

#include "PF2MigrateGameplayTagsCommandlet.generated.h"

/** Compatibility entry point for existing migration scripts. */
UCLASS()
class UPF2MigrateGameplayTagsCommandlet final : public UPF2RenameGameplayTagsCommandlet
{
	GENERATED_BODY()
};
