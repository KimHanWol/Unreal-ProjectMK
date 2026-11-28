#pragma once

#include "CoreMinimal.h"
#include "Math/Interval.h"
#include "ProjectMK/Data/DataAsset/MKDataAssetBase.h"
#include "ProjectMK/Data/DataTable/BlockDataTableRow.h"
#include "ProjectMK/System/Enums/GlobalEnums.h"

#include "ProjectMK/Data/MineTownData.h"
#include "GameSettingDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FMineDepthLayer
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (GetOptions = "ProjectMK.MKBlueprintFunctionLibrary.GetBlockRowNames"))
	FName BlockKey = TEXT("Dirt");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	int32 StartDepth = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	int32 TransitionDepth = 12;
};

USTRUCT(BlueprintType)
struct FMineSurfaceRise
{
	GENERATED_BODY()

	FMineSurfaceRise() = default;
	FMineSurfaceRise(int32 InStart, int32 InWidth, int32 InHeight, bool bInRockOutcrop = false) : StartColumnOffset(InStart), WidthInBlocks(InWidth), HeightInBlocks(InHeight), bRockOutcrop(bInRockOutcrop) {}

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 StartColumnOffset = 8;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "8"))
	int32 WidthInBlocks = 18;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "1", ClampMax = "3"))
	int32 HeightInBlocks = 2;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bRockOutcrop = false;
};

/** 절차형 채굴 지형 생성 조정값 */
USTRUCT(BlueprintType)
struct FMineableLevelGenerationSettings
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World Size", meta = (ClampMin = "16", ClampMax = "512"))
	int32 WidthInBlocks = 128;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World Size", meta = (ClampMin = "16", ClampMax = "512"))
	int32 DepthInBlocks = 128;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World Size")
	int32 StartColumn = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World Size", meta = (ClampMin = "1", ClampMax = "16"))
	int32 OuterRockThickness = 4;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World Size")
	int32 ShopColumn = 70;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Depth Layers")
	TArray<FMineDepthLayer> DepthLayers;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Depth Layers", meta = (GetOptions = "ProjectMK.MKBlueprintFunctionLibrary.GetBlockRowNames"))
	FName SurfaceBlockKey = TEXT("Dirt_Grass");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Surface", meta = (ClampMin = "0", ClampMax = "3"))
	int32 SurfaceReliefHeight = 2;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Surface")
	TArray<FMineSurfaceRise> SurfaceRises = { FMineSurfaceRise(8, 18, 2), FMineSurfaceRise(34, 12, 1), FMineSurfaceRise(88, 28, 2, true) };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Decoration")
	bool bGenerateDecorations = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Decoration", meta = (ClampMin = "6", ClampMax = "64"))
	int32 SurfaceDecorationSpacing = 12;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Decoration", meta = (ClampMin = "0", ClampMax = "32"))
	int32 UndergroundDecorationCount = 8;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Buried Chest", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BuriedChestChancePerBlock = 0.0006f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Buried Chest", meta = (ClampMin = "0"))
	int32 BuriedChestMaxCount = 16;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Buried Chest", meta = (ClampMin = "2"))
	int32 BuriedChestMinimumDepth = 6;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Buried Chest", meta = (ClampMin = "2"))
	int32 BuriedChestMinimumSpacing = 8;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Buried Chest")
	FInt32Interval ChestLootRollCount = FInt32Interval(2, 4);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Buried Chest")
	TArray<FBlockSpawnableItemData> ChestLootTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ore Veins", meta = (ClampMin = "0.0"))
	float OreVeinsPerThousandTiles = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ore Veins")
	FInt32Interval OreVeinSizeRange = FInt32Interval(4, 8);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ore Veins")
	TArray<EOreVeinShape> OreVeinShapes = { EOreVeinShape::Branch, EOreVeinShape::Cluster, EOreVeinShape::Crescent };

	/** 지정한 기존 패턴은 무작위 패턴보다 먼저 배치한다. 구조물 개수가 0이면 비활성이다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Structure")
	TArray<EMineStructurePattern> GuaranteedStructurePatterns = { EMineStructurePattern::OreVault, EMineStructurePattern::HarvestSlab, EMineStructurePattern::BaitTrap };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Structure Purpose")
	bool bGenerateOrePuzzles = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Structure Purpose")
	bool bGenerateShortcuts = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Structure Purpose")
	bool bGenerateCombatTraps = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Structure Purpose", meta = (GetOptions = "ProjectMK.MKBlueprintFunctionLibrary.GetMonsterRowNames"))
	FName StructureMonsterRowKey = TEXT("DrillCrawler");

	/** 전체 채굴 영역에서 비워 둘 블록 비율 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "General", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EmptyBlockRatio = 0.15f;

	/** 일반 채굴 블록을 암석 블록으로 교체할 비율 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "General", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RockBlockRatio = 0.08f;

	/** 무작위 빈 공간 너비의 최소·최대 타일 수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Empty Pocket")
	FInt32Interval EmptyPocketWidthRange = FInt32Interval(2, 5);

	/** 무작위 빈 공간 높이의 최소·최대 타일 수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Empty Pocket")
	FInt32Interval EmptyPocketHeightRange = FInt32Interval(1, 2);

	/** 채굴 칸 1000개당 생성할 낙하 구조물 수. 특수 구조물은 가끔 나오는 것이 목표라 낮게 둔다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Structure", meta = (ClampMin = "0.0"))
	float FallingStructuresPerThousandTiles = 3.f;

	/** 한 지형에 생성할 낙하 구조물 수의 상한 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Structure", meta = (ClampMin = "0"))
	int32 FallingStructureCount = 12;

	/** 낙하 구조물 너비의 최소·최대 타일 수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Structure")
	FInt32Interval FallingStructureWidthRange = FInt32Interval(7, 16);

	/** 낙하 구조물 높이의 최소·최대 타일 수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Structure")
	FInt32Interval FallingStructureHeightRange = FInt32Interval(3, 7);

	/** 낙하 구조물과 충돌 지형 사이 거리의 최소·최대 타일 수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Structure")
	FInt32Interval FallingDistanceInTilesRange = FInt32Interval(5, 12);

	/** 채굴 영역 맨 윗줄(지표면)에서 이 칸 수만큼은 낙하 구조물을 배치하지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Structure", meta = (ClampMin = "0"))
	int32 FallingStructureSurfaceMargin = 4;

	/** 낙하 구조물 한 종류가 배치에 실패했을 때 다른 위치로 다시 시도하는 횟수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Structure", meta = (ClampMin = "1"))
	int32 FallingStructurePlacementRetryCount = 40;

	/** 보상 블록(미끼, 보물 매달기 등)에 심을 아이템. OreSpawnWeight 는 항목 간 상대 가중치로 쓴다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Structure")
	TArray<FBlockSpawnableItemData> StructureRewardItemDataList;

};

UCLASS(BlueprintType)
class PROJECTMK_API UGameSettingDataAsset : public UMKDataAssetBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transport")
	FMineTransportSettings MineTransport;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Town")
	FTownFacilitySettings TownFacilities;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Forestry")
	FForestrySettings Forestry;

	/** 산소가 즉시 최대치로 회복되는 지표면 블록 Y 좌표 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Oxygen")
	int32 SurfaceBlockPositionY = 0;

	/** 초당 산소 소모량이 한 단계 증가하는 깊이 간격 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Oxygen", meta = (ClampMin = "1"))
	int32 DepthPerOxygenLoss = 1;

	/** 산소 감소 Gameplay Effect 적용 주기 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Oxygen", meta = (ClampMin = "0.01"))
	float OxygenDrainTickInterval = 0.1f;

	/** 최대 산소 대비 이 비율 아래로 내려가면 산소 부족 경고음을 재생한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Oxygen", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LowOxygenWarningRatio = 0.25f;

	/** 낙하 블록 하나가 1미터 낙하할 때 캐릭터에게 주는 대미지 계수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Block", meta = (ClampMin = "0", DisplayName = "Character Damage Per Falling Block Per Meter"))
	int32 FallingBlockDamagePerBlock = 1;

	/** 최소 충격 속도를 초과한 속도를 충돌한 낙하 블록의 대미지로 변환하는 계수 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Block", meta = (ClampMin = "0.0"))
	float FallingBlockImpactDamagePerSpeed = 0.75f;

	/** 낙하 블록이 충격 대미지를 받기 시작하는 속도 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Block", meta = (ClampMin = "0.0"))
	float MinimumFallingBlockImpactSpeed = 150.f;

	/** 낙하 블록이 한 번의 충돌로 받을 수 있는 최대 대미지 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Block", meta = (ClampMin = "0.0"))
	float MaximumFallingBlockImpactPower = 1200.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Block", meta = (ClampMin = "0.0"))
	float FallingBlockMonsterDamageScale = 2.f;

	/** 낙하 블록이 멈춰 있는 블록에 부딪혔을 때 충격 대미지를 전달하는 비율. [0] 직접 맞은 블록, [1] 그 아래, [2] 그 아래 ... 채굴 불가 블록을 만나면 전달을 멈춘다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Falling Block")
	TArray<float> FallingBlockImpactPropagationRatios = { 0.7f, 0.35f, 0.15f };

	/** 한 프레임에 채굴·파괴·착지한 블록 수가 이 값 이상이면 Medium 사운드를 재생한다 (미만이면 Single) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "2"))
	int32 MediumBlockSoundMinCount = 2;

	/** 한 프레임에 채굴·파괴·착지한 블록 수가 이 값 이상이면 Large 사운드를 재생한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "2"))
	int32 LargeBlockSoundMinCount = 6;

	/** 절차형 채굴 지형 생성 조정값 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Level Generation")
	FMineableLevelGenerationSettings MineableLevelGeneration;

	/** 블록에 포함된 아이템 오버레이 스프라이트 배율 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Block", meta = (ClampMin = "0.01"))
	float BlockItemOverlaySpriteScale = 0.7f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1.0"))
	float WorldItemDisplaySize = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0.1"))
	float WorldCoinSizeMultiplier = 0.9f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1.0"))
	float WorldItemLifetime = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0.0"))
	float WorldItemBlinkDuration = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Oxygen|Pickup", meta = (ClampMin = "0.0"))
	float OxygenPickupArcHeight = 14.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Oxygen|Pickup", meta = (ClampMin = "1.0"))
	float OxygenPickupDisplaySize = 8.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Ice", meta = (ClampMin = "0.0"))
	float IceGroundFriction = 0.2f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Ice", meta = (ClampMin = "0.0"))
	float IceBrakingDeceleration = 35.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Ice", meta = (ClampMin = "1.0"))
	float IceAcceleration = 320.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0.2"))
	float StructureRecoveryHoldDuration = 0.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = "1.0"))
	float ShopBuybackLifetime = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shop", meta = (ClampMin = "1"))
	int32 ShopBuybackMaxEntries = 24;

	/** 강제 지정된 캐릭터 시각 방향 반전 여부 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character")
	bool bReverseOverrideVisualFacingDirection = false;
};
