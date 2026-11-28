#pragma once

#include "AbilitySystemInterface.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "ProjectMK/Interface/Damageable.h"
#include "ProjectMK/Interface/Interactable.h"

#include "BlockBase.generated.h"

class UAbilitySystemComponent;
class UAttributeSet_Block;
class UBoxComponent;
class UDataManager;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture;
class UPaperFlipbook;
class UPaperFlipbookComponent;
class UPaperSprite;
class UPaperSpriteComponent;
class IMinable;
struct FBlockDataTableRow;

USTRUCT(BlueprintType)
struct FBlockTileData
{
	GENERATED_BODY()

	UPROPERTY()
	int32 TileSetIndex;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FVector WorldLocation;

	UPROPERTY()
	FIntPoint TileSize;

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnBlockDestroyed, ABlockBase*);
	FOnBlockDestroyed OnBlockDestroyedDelegate;
};

struct FSelectedBlockItemData
{
	FName ItemKey = NAME_None;
	int32 ItemCount = 0;
	bool bShouldSplitDrop = false;
};

UCLASS()
class PROJECTMK_API ABlockBase : public AActor, public IDamageable, public IAbilitySystemInterface, public IInteractable
{
	GENERATED_BODY()

public:
	ABlockBase();
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual bool CanInteract(AActor* Interactor) override;
	virtual bool ShouldShowInteractionPrompt() const override { return false; }
	virtual FName GetRecoveryItemKey() const override;
	virtual FText GetRecoveryBlockedReason(AActor* Interactor) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void BindEvents();
	void UnbindEvents();

	virtual UAbilitySystemComponent* GetOwnerASC() override;
	virtual bool CheckIsDestroyed() override;
	virtual void OnDestroyed() override;

public:
	void InitializeBlock(FBlockTileData InBlockData);
	void ApplyTerrainEdges(uint8 ExposedEdges);
	void UpdateTerrainNeighbors(const TArray<ABlockBase*>& Neighbors);
	bool UsesTerrainEdges() const;
	bool TryAddSpawnItem(FName ItemKey, int32 ItemCount);
	void SetItemDropEnabled(bool bEnabled);
	bool TryApplyStructureReward(FName ItemKey, int32 ItemCount);
	void SetLastDamageInstigatorASC(UAbilitySystemComponent* InInstigatorASC);
	UAbilitySystemComponent* GetLastDamageInstigatorASC() const;
	int32 GetTileIndex() const;
	bool IsBreaking() const;

	void StartMineBlock(IMinable* Miner);
	void EndMineBlock();
	void SetMineableState(bool bInIsMineableState);

	bool IsMineable();
	bool CanFall();
	bool IsFalling() const;

	bool TryDestroyByExplosion();
	void ApplyCushion();
	bool IsCushioned() const;
	bool IsSupportAnchor();
	bool IsClimbableSupport() const;
	float GetSupportSurfaceZ() const;
	void UpdateSupportTopCollision(float FeetHeight, bool bDroppingThrough);

	UFUNCTION(BlueprintImplementableEvent)
	void BP_EnableDebugState(int32 Count);

private:
	virtual void OnRecovered() override;
	virtual void OnPreDestroy();
	void PlayDestroyFlipbook();
	void DestroyBlockActor();
	void ApplySpriteToComponent(UPaperSpriteComponent* SpriteComponent, UPaperSprite* Sprite, const FIntPoint& TileSize, float ScaleMultiplier = 1.f);
	void OnPaperSpriteLoaded();

	void InitializeBlockAttribute();
	void InitializeDropSelection(const FBlockDataTableRow& BlockDataTableRow, UDataManager* DataManager);
	void UpdateDamageFlipbook();

	void SpawnItems();

	UFUNCTION()
	void OnDestroyFlipbookFinished();

	void OnDurationChanged(const FOnAttributeChangeData& Data);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> BoxCollision;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> SupportTopCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperSpriteComponent> PaperSpriteComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperSpriteComponent> ItemSpriteComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperSpriteComponent> CushionSpriteComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperFlipbookComponent> DestroyFlipbookComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPaperFlipbookComponent> DamageFlipbookComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	FBlockTileData BlockTileData;
	FName CachedRecoveryItemKey = NAME_None;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> DamageFlipbookMaterial;

	UPROPERTY(VisibleInstanceOnly, Category = "Visual")
	uint8 TerrainExposedEdges = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Visual")
	uint8 TerrainTransitionEdges = 0;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTexture>> TerrainNeighborTextures;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TerrainBlendMaterial;

	int32 TerrainBlendPriority = 0;

	bool bUseTerrainEdges = false;
	bool bHasSupportPlatform = false;
	float SupportSurfaceHeight = 16.f;

	UPROPERTY(Transient)
	bool bIsMining = false;

	UPROPERTY(Transient)
	TWeakObjectPtr<UAbilitySystemComponent> LastDamageInstigatorASC = nullptr;

	UPROPERTY(Transient)
	bool bIsMineableState = true;

	TArray<FSelectedBlockItemData> SelectedSpawnItemDataList;

	UPROPERTY(Transient)
	TSoftObjectPtr<UPaperSprite> SelectedBaseTileSprite;

	UPROPERTY(Transient)
	TSoftObjectPtr<UPaperSprite> SelectedItemOverlaySprite;

	UPROPERTY(Transient)
	bool bDropSelectionInitialized = false;

	bool bUseFullTileOverlay = false;

	UPROPERTY(Transient)
	bool bBlockAttributesInitialized = false;

	/** 붕괴 충격으로 부서질 때는 false 로 두어 아이템을 드롭하지 않는다 */
	bool bIsItemDropEnabled = true;

	/** 완충 젤이 발려 있으면 위로 떨어진 블록이 충격을 받지 않는다 */
	bool bIsCushioned = false;

	UPROPERTY(EditDefaultsOnly, Category = "Consumable")
	FLinearColor CushionTintColor = FLinearColor(0.7f, 1.f, 0.7f, 1.f);

	UPROPERTY(Transient)
	bool bIsDestroying = false;

	UPROPERTY(Transient)
	float MaxDurability = 0.f;

	FTimerHandle BreakingTimerHandle;
};
