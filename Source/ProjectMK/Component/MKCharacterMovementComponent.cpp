#include "ProjectMK/Component/MKCharacterMovementComponent.h"

#include "ProjectMK/Actor/Character/MKCharacter.h"

void UMKCharacterMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	if (AMKCharacter* Player = Cast<AMKCharacter>(CharacterOwner)) { Player->UpdateSupportPlatforms(); }
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
}
