#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MKCharacterMovementComponent.generated.h"

UCLASS()
class PROJECTMK_API UMKCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

protected:
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
};
