#pragma once

#include "CoreMinimal.h"
#include "MineTownData.generated.h"

UENUM(BlueprintType)
enum class EMineFacilityKind : uint8
{
	Elevator,
	RailFactory,
	HouseA,
	HouseB,
	QuestBoard,
};

USTRUCT(BlueprintType)
struct FRailSaveData
{
	GENERATED_BODY()
	UPROPERTY() FGuid Id;
	UPROPERTY() FIntPoint Start = FIntPoint::ZeroValue;
	UPROPERTY() FIntPoint End = FIntPoint::ZeroValue;
	UPROPERTY() bool bEndDisconnected = false;
};

USTRUCT(BlueprintType)
struct FMineCartSaveData
{
	GENERATED_BODY()
	UPROPERTY() FGuid Id;
	UPROPERTY() FGuid RailId;
	UPROPERTY() float Position = 0.5f;
	UPROPERTY() float Speed = 0.f;
	UPROPERTY() bool bAutomatic = false;
	UPROPERTY() int32 DriveDirection = 0;
};

USTRUCT(BlueprintType)
struct FMineTransportSettings
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) float AutomaticSpeed = 18.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) float ManualTopSpeed = 70.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) float PushInitialAcceleration = 18.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) float PushRunningAcceleration = 110.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.1")) float PushWarmupSeconds = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0")) float GravityAcceleration = 100.f;
};

USTRUCT(BlueprintType)
struct FTownQuestState
{
	GENERATED_BODY()
	UPROPERTY() bool bActive = false;
	UPROPERTY() bool bOffered = false;
	UPROPERTY() int32 OfferedQuestIndex = INDEX_NONE;
	UPROPERTY() int32 ConversationCount = 0;
	UPROPERTY() int64 NextConversationRollAt = 0;
	UPROPERTY() int32 MonsterKillProgress = 0;
	UPROPERTY() int32 CompletedCount = 0;
	UPROPERTY() int64 NextOfferAt = 0;
	UPROPERTY() int64 OfferExpiresAt = 0;
};

USTRUCT(BlueprintType)
struct FTownQuestDefinition
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName TargetMonster = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName RequiredItem = TEXT("Ore_Coal");
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 RequiredCount = 8;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 RewardCoins = 30;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 MinimumDepth = 0;
};

USTRUCT(BlueprintType)
struct FTownFacilitySettings
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bEnabled = true;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<int32> ElevatorDepths = { 32, 72 };
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 RailFactoryUnlockDepth = 48;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 HouseAColumn = 46;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 HouseBColumn = 55;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 ElevatorColumn = 94;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 RailFactoryColumn = 108;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) float ShopWidthInBlocks = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<int32> VillageBackdropColumns = {42, 50, 58, 66, 74};
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<int32> IndustrialBackdropColumns = {100, 110};
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<int32> ForestryBackdropColumns = {5,19};
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 VillageNoticeColumn = 62;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ClampMax = "1")) float QuestOfferChance = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0")) int32 MinimumSmallTalkCount = 2;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0")) int32 ConversationRollCooldownSeconds = 60;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0")) int32 QuestCooldownSeconds = 180;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ClampMax = "1")) float QuestRelicChance = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 GuaranteedRelicQuestCount = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FTownQuestDefinition> Quests;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FTownQuestDefinition> HuntQuests;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) int32 BoardRollIntervalSeconds = 30;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ClampMax = "1")) float BoardOfferChance = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) int32 BoardNoticeMinSeconds = 120;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) int32 BoardNoticeMaxSeconds = 300;
};

USTRUCT(BlueprintType)
struct FTreePieceSaveData
{
	GENERATED_BODY()
	UPROPERTY() FName BlockKey;
	UPROPERTY() FVector Location = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct FTreeSaveData
{
	GENERATED_BODY()
	UPROPERTY() int32 Column = 0;
	UPROPERTY() int32 GroundRow = INDEX_NONE;
	UPROPERTY() int64 RegrowAt = 0;
	UPROPERTY() int32 GrowthStage = 0;
	UPROPERTY() int32 ExpectedPieceCount = 0;
	UPROPERTY() bool bHarvested = false;
	UPROPERTY() TArray<FTreePieceSaveData> Pieces;
};

USTRUCT(BlueprintType)
struct FForestrySettings
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bEnabled = true;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<int32> Columns = { 5, 12, 19 };
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 YardStartColumn = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 YardEndColumn = 32;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ClampMax = "3")) int32 PlatformHeight = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) int32 RegrowSeconds = 90;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1")) int32 GrowthStageSeconds = 25;
};

USTRUCT(BlueprintType)
struct FInstalledStructureSaveData
{
	GENERATED_BODY()
	UPROPERTY() FName ItemKey = NAME_None;
	UPROPERTY() FVector Location = FVector::ZeroVector;
};
