// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <Commandlets/Commandlet.h>

#include "PF2RenameGameplayTagsCommandlet.generated.h"

/**
 * Renames serialized gameplay tags using a caller-supplied redirect map and records values for a redirect-free reload audit.
 *
 * Supply Manifest and Report paths. Resave writes packages. VerifyRenames checks a baseline with the selected redirects disabled.
 */
UCLASS()
class UPF2RenameGameplayTagsCommandlet final : public UCommandlet
{
	GENERATED_BODY()

public:
	UPF2RenameGameplayTagsCommandlet();
	virtual int32 Main(const FString& Params) override;
};
