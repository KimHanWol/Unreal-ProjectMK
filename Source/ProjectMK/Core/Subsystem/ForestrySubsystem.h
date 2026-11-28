#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ProjectMK/Data/MineTownData.h"
#include "ForestrySubsystem.generated.h"

class AActor;
class ABlockBase;
class UPaperSpriteComponent;

struct FManagedTree
{
	int32 Column = 0;
	int64 RegrowAt = 0;
	int32 GrowthStage = 0;
	int32 ExpectedPieceCount = 0;
	bool bHarvested = false;
	TArray<TWeakObjectPtr<ABlockBase>> Pieces;
	TArray<FTreePieceSaveData> PendingPieces;
	TWeakObjectPtr<UPaperSpriteComponent> StatusLamp;
};

UCLASS()
class PROJECTMK_API UForestrySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual void Deinitialize() override;
	void GenerateTrees();
	void ClearTrees();
	void RestoreTrees(const TArray<FTreeSaveData>& Saved);
	void NotifyTreeLanded(ABlockBase* Piece);
	void UpdateTrees(int64 Now);
	TArray<FTreeSaveData> GetSaveData() const;
	const TArray<FManagedTree>& GetTrees() const;
private:
	void PrepareTreePlot(int32 Column);
	void GenerateYardScenery();
	bool TryRestoreTreePieces(FManagedTree& Tree);
	bool TryGrowTree(FManagedTree& Tree);
	void UpdateTreeStatus(FManagedTree& Tree);
	void OnGrowthTimer();
	TArray<FManagedTree> Trees;
	TArray<TWeakObjectPtr<AActor>> YardScenery;
	TArray<TWeakObjectPtr<ABlockBase>> YardBlocks;
	TMap<int32, FName> TreeBlockKeys;
	FTimerHandle GrowthTimer;
};
