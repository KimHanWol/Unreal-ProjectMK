#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ProjectMK/System/Enums/GlobalEnums.h"
#include "ProjectMK/Data/StorageChestData.h"
#include "ProjectMK/Data/MineTownData.h"
#include "LevelManagerSubsystem.generated.h"

class UAbilitySystemComponent;
class ABlockBase;
class AWorkbenchActor;
class AStorageChestActor;
class AMineCartActor;
class UDataManager;
struct FMineableLevelGenerationSettings;

UENUM(BlueprintType)
enum class EMineStructurePurpose : uint8
{
	OrePuzzle,
	Shortcut,
	CombatTrap,
};

USTRUCT(BlueprintType)
struct FGeneratedMineStructure
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	EMineStructurePurpose Purpose = EMineStructurePurpose::OrePuzzle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	EMineStructurePattern Pattern = EMineStructurePattern::OreVault;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bGuaranteed = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FIntPoint GoalCell = FIntPoint::ZeroValue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TArray<FIntPoint> RewardCells;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FIntPoint MonsterCell = FIntPoint::ZeroValue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool bHasMonster = false;
};

USTRUCT(BlueprintType)
struct FGeneratedOreVein
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FName ItemKey = NAME_None;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	EOreVeinShape Shape = EOreVeinShape::Branch;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TArray<FIntPoint> Cells;
};

USTRUCT(BlueprintType)
struct FFallingVerticalBlocksData
{
	GENERATED_BODY()

	UPROPERTY()
	bool bFallFinished = false;

	UPROPERTY()
	TArray<TWeakObjectPtr<ABlockBase>> FallingBlocks;

	UPROPERTY()
	TWeakObjectPtr<ABlockBase> BottomBlock;

	UPROPERTY()
	float FallenDistance = 0.f;

	UPROPERTY()
	float FallingVelocity = 0.f;

	UPROPERTY()
	bool bLandedOnCharacter = false;

	TMap<TWeakObjectPtr<ABlockBase>, FVector> BlockOriginPositionMap;
};

USTRUCT(BlueprintType)
struct FFallingBlockGroupData
{
	GENERATED_BODY()

	UPROPERTY()
	float ShakeTime = 0.f;

	UPROPERTY()
	float ShakeDuration = 1.f; //HARD CODE

	UPROPERTY()
	float ShakeInterval = 0.05f; //HARD CODE

	UPROPERTY()
	float ShakeAccumulatedTime = 0.f;

	TMap <int32, FFallingVerticalBlocksData> FallingBlockMap; // BlockPosition X, VerticalBlocks

	void FinishFallingBlock(int32 FallFinishedBlockPositionX);

	void Tick_ShakeBlocks(float DeltaTime);
	void Tick_FallBlocks(float DeltaTime);

	bool IsShaking() { return ShakeTime < ShakeDuration; }
	bool IsFallingFinished();
	TWeakObjectPtr<ABlockBase> GetBottomBlock(int32 BlockPositionX);
	TArray<ABlockBase*> GetFallingBlocks();
	int32 CalculateCharacterFallingDamage(UObject* WorldContextObject, const FFallingVerticalBlocksData& VerticalBlockData) const;
	float CalculateFallingBlockImpactDamage(UObject* WorldContextObject, float FallingVelocity) const;
	bool TryDestroyFallingBlockOnImpact(UObject* WorldContextObject, ABlockBase* FallingBlock, float FallingVelocity) const;
};

UCLASS(Blueprintable)
class PROJECTMK_API ULevelManagerSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	//UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~UTickableWorldSubsystem

	void GenerateWorldBlocks();
	void PreparePlayerArrival();

	UFUNCTION(BlueprintCallable, Category = "Level Generation")
	void RegenerateMineableBlocks(int32 GenerationSeed = -1);
	void ResetMineableLevel(int32 GenerationSeed = -1);

	void SetBlockDebugNumbersEnabled(bool bEnabled);
	int32 GetTileSize();
	bool IsBlockShaking(const ABlockBase* Block) const;
	const TArray<TObjectPtr<ABlockBase>>& GetBlocks() const;
	const TArray<FGeneratedMineStructure>& GetGeneratedStructures() const;
	const TArray<FGeneratedOreVein>& GetGeneratedOreVeins() const;
	ABlockBase* GetBlockAtPosition(const FVector2D& BlockPosition) const;
	/** 월드 위치가 속한 타일 칸의 블록. 캐릭터처럼 칸 중심에 있지 않은 위치에 쓴다 */
	ABlockBase* GetBlockAtWorldLocation(const FVector& WorldLocation) const;
	/** WorldLocation 이 속한 칸 바로 아래 칸의 블록 (캐릭터가 밟고 있는 블록) */
	ABlockBase* GetBlockBelowWorldLocation(const FVector& WorldLocation) const;
	int32 GetSurfaceRow(int32 Column) const;

	UFUNCTION(BlueprintPure, Category = "Level Generation")
	int32 GetLastGenerationSeed() const { return LastGenerationSeed; }

	bool IsBlockDebugNumbersEnabled() const { return bBlockDebugNumbersEnabled; }

	void AddPendingBlockBreak(ABlockBase* BreakingBlock);
	bool TryPlaceBlock(FName BlockRowName, const FVector& WorldLocation);
	bool TryPlaceWorkbench(FName ItemKey, const FVector& WorldLocation);
	bool TryPlaceStorageChest(FName ItemKey, const FVector& WorldLocation);
	AStorageChestActor* SpawnMountedStorageChest(FName ItemKey, AMineCartActor* Cart);
	FVector PrepareFacilitySite(int32 Column, int32 HalfWidth, int32 Height, int32 Depth);
	ABlockBase* GetSurfacePlatformAtColumn(int32 Column) const;
	void AttachStorageChestBlock(AStorageChestActor* Chest);
	void ReleaseStorageChestBlock(ABlockBase* Block);
	void MarkStorageChestRemoved(FGuid Id);
	void RestoreStorageChests(const TArray<FStorageChestSaveData>& SavedChests, const TArray<FGuid>& DestroyedIds);
	TArray<FInstalledStructureSaveData> GetInstalledStructureSaveData() const;
	void RestoreInstalledStructures(const TArray<FInstalledStructureSaveData>& Records);
	TArray<FStorageChestSaveData> GetStorageChestSaveData() const;
	const TArray<FGuid>& GetDestroyedStorageChestIds() const;
	int32 ApplyExplosion(const FVector& WorldLocation, int32 Radius, UAbilitySystemComponent* InstigatorASC);
	bool IsBlockCellEmpty(const FVector& WorldLocation) const;

private:
	friend struct FFallingBlockGroupData;

	void BuildTerrainLayout(UDataManager* DataManager, const FMineableLevelGenerationSettings& Settings, int32 Seed);
	void UpdateWorldBackgrounds(const FMineableLevelGenerationSettings& Settings);
	void GenerateSurfacePlatforms(const FMineableLevelGenerationSettings& Settings);
	void GenerateMineDecorations(const FMineableLevelGenerationSettings& Settings);
	void GenerateBuriedChests(const FMineableLevelGenerationSettings& Settings);
	AStorageChestActor* SpawnStorageChest(const FStorageChestSaveData& Data);
	void GenerateOreVeins(const FMineableLevelGenerationSettings& Settings, const TMap<FIntPoint, int32>& Tiles, const TSet<FIntPoint>& Reserved, TMap<FIntPoint, TPair<FName, int32>>& Rewards);
	void UpdateBlockVisibility();
	void ClearGeneratedBlocks();
	void ClearWorldItems();
	void GenerateMineableLayout(
		FRandomStream& RandomStream,
		const FMineableLevelGenerationSettings& GenerationSettings,
		int32 RockTileIndex,
		int32 SandTileIndex,
		TMap<FIntPoint, int32>& OutGeneratedMineableTiles,
		TMap<FIntPoint, TPair<FName, int32>>& OutRewardTiles,
		TMap<FIntPoint, float>& OutPreDamageTiles);
	ABlockBase* SpawnTileActor(
		const FIntPoint& TileCoordinate,
		int32 TileIndex,
		TSubclassOf<AActor> BlockClass);

	void OnGenerateFinished();
	void OnBlockDestroyed(ABlockBase* DestroyedBlock);
	void UpdateTerrainEdgesAroundPosition(const FVector2D& BlockPosition);
	void UpdateTerrainEdges(ABlockBase* Block, const TMap<FIntPoint, ABlockBase*>& MovingBlocks);
	void UpdateFallingTerrainEdges();

	bool CheckBlockIsAllDisconnected(ABlockBase* StartBlock, TArray<ABlockBase*>& OutDisconnectedBlocks, TArray<ABlockBase*>& DFSCheckedBlocks, int32 DebugCount);

	void QueueCollapseBlocks(const TArray<ABlockBase*>& CollapsingBlocks);
	bool TryStabilizeShakingGroup(FFallingBlockGroupData& Group);
	void ProcessPendingCollapseBlocks();
	void CollapseBlocks(const TArray<ABlockBase*>& CollapsingBlocks);
	void SnapBlocks(const TArray<TWeakObjectPtr<ABlockBase>>& FallFinishedBlockList, bool bPreserveContactPosition = false);
	void LogFallingStopDiagnostic(
		ABlockBase* FallingBlock,
		ABlockBase* HitBlock,
		const FHitResult& HitResult,
		float ContactMoveZ,
		float RemainingMoveBeforeContactZ,
		float RemainingMoveAfterContactZ);
	bool IsBlockPendingCollapse(const ABlockBase* Block) const;
	bool IsBlockFalling(const ABlockBase* Block) const;
	bool ApplyFallingImpactToSettledBlocks(ABlockBase* HitBlock, float ImpactDamage);
	void ApplyPendingBlockSounds();
	ESFXType CalculateBlockCountSFXType(int32 BlockCount, ESFXType SingleSFXType, ESFXType MediumSFXType, ESFXType LargeSFXType) const;
	ABlockBase* FindUnsettledBlockAtPosition(const FVector2D& BlockPosition, const ABlockBase* IgnoredBlock) const;
	bool TryGetTileCenterWorldLocation(const FVector& WorldLocation, FIntPoint& OutTileCoordinate, FVector& OutTileCenterWorldLocation) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ABlockBase>> BlockList;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AWorkbenchActor>> PlacedWorkbenches;

	UPROPERTY(Transient)
	TArray<FFallingBlockGroupData> FallingBlockGroupList;

	TArray<TArray<TWeakObjectPtr<ABlockBase>>> PendingCollapseBlockLists;

	TMap<FVector2D, TWeakObjectPtr<ABlockBase>> BlockActorMap;
	TMap<FIntPoint, int32> BoundaryTerrainLayout;
	TMap<FIntPoint, int32> BaseTerrainLayout;
	TMap<int32, int32> SurfaceRows;
	TMap<int32, TWeakObjectPtr<ABlockBase>> SurfacePlatforms;
	TMap<FIntPoint, TWeakObjectPtr<class APaperSpriteActor>> MineDecorationActors;
	int32 ProtectedSpawnColumn = 0;
	TArray<TWeakObjectPtr<AStorageChestActor>> StorageChests;
	TArray<FGuid> DestroyedStorageChestIds;
	bool bClearingGeneratedBlocks = false;
	bool bDeferringTerrainEdges = false;
	TArray<FGeneratedOreVein> GeneratedOreVeins;
	UPROPERTY(Transient)
	TArray<FGeneratedMineStructure> GeneratedStructures;
	TArray<TWeakObjectPtr<class AMKMonster>> GeneratedMonsters;
	FIntPoint LastVisibilityCell = FIntPoint(MAX_int32 / 2, MAX_int32 / 2);
	float VisibilityUpdateTime = 0.f;

	int32 LastGenerationSeed = INDEX_NONE;
	int32 ShopTileIndex = INDEX_NONE;
	int32 PendingMinedBlockCount = 0;
	int32 PendingImpactBrokenBlockCount = 0;
	int32 PendingLandedBlockCount = 0;
	bool bIsApplyingFallingImpact = false;
	bool bBlockDebugNumbersEnabled = false;
	bool bHasLoggedFallingStopDiagnostic = false;
	bool bHasLoggedDestroyedPendingBlockDiagnostic = false;
	bool bHasLoggedSnapDiagnostic = false;
};
