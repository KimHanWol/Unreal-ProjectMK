#include "ProjectMK/Core/Subsystem/ForestrySubsystem.h"

#include "GameFramework/Pawn.h"
#include "AbilitySystemComponent.h"
#include "ProjectMK/AbilitySystem/AttributeSet/AttributeSet_Block.h"
#include "ProjectMK/Helper/Utils/GameplayAbilityUtils.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "PaperSprite.h"
#include "PaperSpriteActor.h"
#include "PaperSpriteComponent.h"
#include "ProjectMK/Data/DataAsset/VisualStyleDataAsset.h"
#include "ProjectMK/Helper/MKBlueprintFunctionLibrary.h"
#include "ProjectMK/Actor/Block/BlockBase.h"
#include "ProjectMK/Actor/Character/MKCharacter.h"
#include "ProjectMK/Core/Manager/DataManager.h"
#include "ProjectMK/Core/Subsystem/LevelManagerSubsystem.h"

void UForestrySubsystem::Deinitialize()
{
	GetWorld()->GetTimerManager().ClearTimer(GrowthTimer);
	Trees.Reset();
	Super::Deinitialize();
}

void UForestrySubsystem::GenerateTrees()
{
	ClearTrees();
	const auto* Settings = UDataManager::Get(this)->GetGameSettingDataAsset();
	if (Settings->Forestry.bEnabled == false || Settings->MineableLevelGeneration.WidthInBlocks < 112) { return; }
	TreeBlockKeys.Reset();
	for (FName Key : { FName(TEXT("TreeTrunk")), FName(TEXT("TreeLeaves")) }) { if (const auto* Row = UDataManager::Get(this)->GetBlockDataTableRow(Key)) { TreeBlockKeys.Add(Row->TileIndex, Key); } }
	for (int32 Y = 0; Y < 3; ++Y) { for (int32 X = 0; X < 5; ++X)
	{
		const FName Key(*FString::Printf(TEXT("TreeLeaves_%d_%d"), X, Y));
		if (const auto* Row = UDataManager::Get(this)->GetBlockDataTableRow(Key)) { TreeBlockKeys.Add(Row->TileIndex, Key); }
	} }
	for (int32 Offset : Settings->Forestry.Columns)
	{
		if (Offset < Settings->Forestry.YardStartColumn + 3 || Offset > Settings->Forestry.YardEndColumn - 9 || Offset >= Settings->MineableLevelGeneration.WidthInBlocks - 3) { continue; }
		FManagedTree& Tree = Trees.AddDefaulted_GetRef();
		Tree.Column = Settings->MineableLevelGeneration.StartColumn + Offset;
		PrepareTreePlot(Tree.Column);
		TryGrowTree(Tree);
	}
	GenerateYardScenery();
	GetWorld()->GetTimerManager().SetTimer(GrowthTimer, this, &UForestrySubsystem::OnGrowthTimer, 1.f, true);
}

void UForestrySubsystem::ClearTrees()
{
	GetWorld()->GetTimerManager().ClearTimer(GrowthTimer);
	for (const auto& Tree : Trees) { for (const auto& Block : Tree.Pieces) { if (Block.IsValid()) { Block->SetItemDropEnabled(false); Block->Destroy(); } } }
	Trees.Reset();
	for (const auto& Actor : YardScenery) { if (Actor.IsValid()) { Actor->Destroy(); } }
	YardScenery.Reset();
	for (const auto& Block : YardBlocks) { if (Block.IsValid()) { Block->SetItemDropEnabled(false); Block->Destroy(); } }
	YardBlocks.Reset();
}

void UForestrySubsystem::RestoreTrees(const TArray<FTreeSaveData>& Saved)
{
	if (Saved.IsEmpty()) { return; }
	ClearTrees();
	ULevelManagerSubsystem* Level = GetWorld()->GetSubsystem<ULevelManagerSubsystem>();
	const auto* Settings = UDataManager::Get(this)->GetGameSettingDataAsset();
	for (const auto& Record : Saved)
	{
		if (Settings->Forestry.bEnabled == false || Settings->MineableLevelGeneration.WidthInBlocks < 112) { continue; }
		int32 Column = Record.Column;
		const int32 PreviousOffset = Column - Settings->MineableLevelGeneration.StartColumn;
		if (Settings->Forestry.Columns.Contains(PreviousOffset) == false)
		{
			// Version 1 saves used road plots 14/22/30. Preserve their partial harvest on the new left-hand plots.
			const TArray<int32> LegacyColumns = {14,22,30};
			const TArray<int32> PreviousColumns = {5,13,21};
			const int32 Index = PreviousColumns.Contains(PreviousOffset) ? PreviousColumns.IndexOfByKey(PreviousOffset) : LegacyColumns.IndexOfByKey(PreviousOffset);
			if (Settings->Forestry.Columns.IsValidIndex(Index) == false) { continue; }
			Column = Settings->MineableLevelGeneration.StartColumn + Settings->Forestry.Columns[Index];
		}
		PrepareTreePlot(Column);
		FManagedTree& Tree = Trees.AddDefaulted_GetRef(); Tree.Column = Column; Tree.RegrowAt = Record.RegrowAt;
		Tree.GrowthStage = Record.GrowthStage > 0 ? Record.GrowthStage : (Record.Pieces.IsEmpty() ? 0 : 4);
		Tree.ExpectedPieceCount = Record.ExpectedPieceCount > 0 ? Record.ExpectedPieceCount : Record.Pieces.Num();
		Tree.bHarvested = Record.bHarvested || (Record.GrowthStage == 0 && Record.Pieces.Num() > 0 && Record.Pieces.Num() < 17);
		// Earlier migration inferred stage 4 from untracked short trees and froze their current count as the expected count.
		const bool bMisclassifiedMature = Tree.GrowthStage == 4 && (Tree.ExpectedPieceCount == 10 || Tree.ExpectedPieceCount == 15) && Tree.ExpectedPieceCount == Record.Pieces.Num();
		if (bMisclassifiedMature) { Tree.GrowthStage = 3; Tree.bHarvested = false; Tree.RegrowAt = 0; }
		const int32 GroundRow = Level->GetSurfaceRow(Tree.Column) - 1;
		int32 SavedGroundRow = Record.GroundRow;
		if (SavedGroundRow == INDEX_NONE)
		{
			// V1 saves have absolute piece locations but no root row; recover the previous authored surface once.
			int32 Raise = 0;
			for (const auto& Rise : Settings->MineableLevelGeneration.SurfaceRises)
			{
				const int32 Offset = Tree.Column - Settings->MineableLevelGeneration.StartColumn - Rise.StartColumnOffset;
				const int32 Span = FMath::Max(8, Rise.WidthInBlocks);
				if (Offset < 0 || Offset >= Span) { continue; }
				Raise = FMath::Max(Raise, FMath::Min(FMath::Min(FMath::Clamp(Rise.HeightInBlocks, 1, 3), Settings->MineableLevelGeneration.SurfaceReliefHeight), 1 + FMath::Min(Offset, Span - 1 - Offset) / 3));
			}
			SavedGroundRow = Settings->SurfaceBlockPositionY - Raise;
		}
		const FVector Shift((Column-Record.Column)*16.f, 0.f, (SavedGroundRow - GroundRow) * 16.f);
		for (const auto& Piece : Record.Pieces)
		{
			const FVector Location = Piece.Location + Shift;
			FName Key = Piece.BlockKey;
			if (Key == TEXT("TreeLeaves"))
			{
				const FVector2D Cell = UMKBlueprintFunctionLibrary::ConvertWorldPositionToBlockPosition(Location);
				const int32 X = FMath::RoundToInt(Cell.X) - Tree.Column + 2;
				const int32 Y = 5 - (GroundRow - FMath::RoundToInt(Cell.Y));
				if (X >= 0 && X < 5 && Y >= 0 && Y < 3) { Key = FName(*FString::Printf(TEXT("TreeLeaves_%d_%d"), X, Y)); }
			}
			const auto* Row = UDataManager::Get(this)->GetBlockDataTableRow(Key);
			if (Row == nullptr || TreeBlockKeys.FindRef(Row->TileIndex) != Key) { continue; }
			FTreePieceSaveData& Pending = Tree.PendingPieces.AddDefaulted_GetRef(); Pending.BlockKey = Key; Pending.Location = Location;
		}
		if (Record.GrowthStage == 0 && Record.Pieces.Num() >= 17 && Tree.bHarvested == false)
		{
			Tree.GrowthStage = 3; Tree.RegrowAt = 0;
		}
		TryRestoreTreePieces(Tree);
	}
	if (Trees.IsEmpty() && Settings->Forestry.bEnabled && Settings->MineableLevelGeneration.WidthInBlocks >= 112) { GenerateTrees(); return; }
	GenerateYardScenery();
	GetWorld()->GetTimerManager().SetTimer(GrowthTimer, this, &UForestrySubsystem::OnGrowthTimer, 1.f, true);
}

void UForestrySubsystem::NotifyTreeLanded(ABlockBase* Piece)
{
	if (Piece == nullptr) { return; }
	for (auto& Tree : Trees)
	{
		if (Tree.Pieces.Contains(Piece) == false) { continue; }
		Tree.bHarvested = true;
		for (const auto& Block : Tree.Pieces)
		{
			if (Block.IsValid() == false || Block->IsBreaking() || Block->IsFalling() == false) { continue; }
			const float Durability = Block->GetAbilitySystemComponent()->GetNumericAttribute(UAttributeSet_Block::GetDurabilityAttribute());
			FGameplayAbilityUtils::ApplyDamageToDurability(Block->GetAbilitySystemComponent(), nullptr, FMath::Max(1.f, Durability));
		}
		return;
	}
}

void UForestrySubsystem::UpdateTrees(int64 Now)
{
	bool bChanged = false;
	const auto& Settings = UDataManager::Get(this)->GetGameSettingDataAsset()->Forestry;
	for (auto& Tree : Trees)
	{
		if (Tree.PendingPieces.IsEmpty() == false)
		{
			if (TryRestoreTreePieces(Tree) == false) { UpdateTreeStatus(Tree); continue; }
			bChanged = true;
		}
		Tree.Pieces.RemoveAll([](const auto& Block) { return Block.IsValid() == false || Block->IsBreaking(); });
		if (Tree.Pieces.Num() < Tree.ExpectedPieceCount) { Tree.bHarvested = true; }
		if (Tree.Pieces.IsEmpty())
		{
			if (Tree.GrowthStage != 0 || Tree.RegrowAt == 0)
			{
				Tree.GrowthStage = 0; Tree.ExpectedPieceCount = 0; Tree.bHarvested = false;
				Tree.RegrowAt = Now + Settings.RegrowSeconds; bChanged = true;
			}
		}
		if (Tree.bHarvested == false && Tree.GrowthStage < 4 && Now >= Tree.RegrowAt)
		{
			if (TryGrowTree(Tree)) { Tree.RegrowAt = Now + Settings.GrowthStageSeconds; bChanged = true; }
		}
		UpdateTreeStatus(Tree);
	}
	if (bChanged) { if (auto* Player = Cast<AMKCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0))) { Player->TrySaveGame(); } }
}

TArray<FTreeSaveData> UForestrySubsystem::GetSaveData() const
{
	TArray<FTreeSaveData> Saved;
	for (const auto& Tree : Trees)
	{
		FTreeSaveData& Record = Saved.AddDefaulted_GetRef(); Record.Column = Tree.Column; Record.GroundRow = GetWorld()->GetSubsystem<ULevelManagerSubsystem>()->GetSurfaceRow(Tree.Column) - 1; Record.RegrowAt = Tree.RegrowAt;
		Record.GrowthStage = Tree.GrowthStage; Record.ExpectedPieceCount = Tree.ExpectedPieceCount; Record.bHarvested = Tree.bHarvested;
		for (const auto& Block : Tree.Pieces)
		{
			if (Block.IsValid() == false || Block->IsBreaking()) { continue; }
			const FName Key = TreeBlockKeys.FindRef(Block->GetTileIndex());
			if (Key.IsNone()) { continue; }
			FTreePieceSaveData& Piece = Record.Pieces.AddDefaulted_GetRef(); Piece.BlockKey = Key; Piece.Location = Block->GetActorLocation();
		}
		Record.Pieces.Append(Tree.PendingPieces);
		Record.bHarvested |= Record.Pieces.Num() < Tree.ExpectedPieceCount;
	}
	return Saved;
}

const TArray<FManagedTree>& UForestrySubsystem::GetTrees() const { return Trees; }

void UForestrySubsystem::PrepareTreePlot(int32 Column)
{
	ULevelManagerSubsystem* Level = GetWorld()->GetSubsystem<ULevelManagerSubsystem>();
	const int32 Row = Level->GetSurfaceRow(Column)-1;
	for (int32 Offset=-1;Offset<=1;++Offset)
	{
		const FVector Location((Column+Offset+0.5f)*16.f,-20.f,-(Row+0.5f)*16.f);
		const FName Key = Offset == 0 ? TEXT("TreePlanter") : TEXT("LumberyardSupport");
		if (Level->TryPlaceBlock(Key,Location)) { YardBlocks.Add(Level->GetBlockAtWorldLocation(Location)); }
	}
}

void UForestrySubsystem::GenerateYardScenery()
{
	const auto* Settings = UDataManager::Get(this)->GetGameSettingDataAsset();
	const auto* Style = UDataManager::Get(this)->GetVisualStyleDataAsset();
	if (Style == nullptr || Trees.IsEmpty()) { return; }
	ULevelManagerSubsystem* Level = GetWorld()->GetSubsystem<ULevelManagerSubsystem>();
	auto Place = [&](FName Key, float Offset, float Layer, float BaseOffset)
	{
		UPaperSprite* Sprite = Key == TEXT("LanternPost") ? Style->MineDecorations.FindRef(Key) : Style->TownSprites.FindRef(Key);
		if (Sprite == nullptr) { return static_cast<APaperSpriteActor*>(nullptr); }
		const float Column = Settings->MineableLevelGeneration.StartColumn + Offset;
		const float Floor = -Level->GetSurfaceRow(FMath::FloorToInt(Column)) * 16.f;
		const FVector Location((Column+0.5f)*16.f,Layer,Floor+BaseOffset+Sprite->GetSourceSize().Y/Sprite->GetPixelsPerUnrealUnit()*0.5f);
		APaperSpriteActor* Actor = GetWorld()->SpawnActor<APaperSpriteActor>(APaperSpriteActor::StaticClass(),Location,FRotator::ZeroRotator);
		if (Actor == nullptr) { return Actor; }
		Actor->Tags.Add(TEXT("LumberyardScenery")); Actor->Tags.Add(Key); Actor->SetActorEnableCollision(false); Actor->SetActorTickEnabled(false);
		auto* Render = Actor->GetRenderComponent(); Render->SetMobility(EComponentMobility::Movable); Render->SetSprite(Sprite); Render->SetCollisionEnabled(ECollisionEnabled::NoCollision); Render->SetComponentTickEnabled(false);

		YardScenery.Add(Actor); return Actor;
	};
	Place(TEXT("LumberyardEnclosure"),Settings->Forestry.YardStartColumn+11.5f,-10.f,0.f);
	const int32 ShedColumn = Settings->MineableLevelGeneration.StartColumn + Settings->Forestry.YardEndColumn - 7;
	Level->PrepareSurfacePlatform(FIntPoint(ShedColumn,Level->GetSurfaceRow(ShedColumn)),4);
	Place(TEXT("Lumberyard"),Settings->Forestry.YardEndColumn-7.f,-52.f,0.f);
	const int32 LeftLampColumn = Settings->MineableLevelGeneration.StartColumn+Settings->Forestry.YardStartColumn+1;
	Level->PrepareSurfacePlatform(FIntPoint(LeftLampColumn,Level->GetSurfaceRow(LeftLampColumn)),0);
	Place(TEXT("LanternPost"),Settings->Forestry.YardStartColumn+1.f,-52.f,0.f);
	const int32 RightLampColumn = Settings->MineableLevelGeneration.StartColumn+Settings->Forestry.YardEndColumn-1;
	Level->PrepareSurfacePlatform(FIntPoint(RightLampColumn,Level->GetSurfaceRow(RightLampColumn)),0);
	Place(TEXT("LanternPost"),Settings->Forestry.YardEndColumn-1.f,-52.f,0.f);
	for (int32 Index = 0; Index < Trees.Num(); ++Index)
	{
		auto& Tree = Trees[Index];
		const float LampColumn = Tree.Column - Settings->MineableLevelGeneration.StartColumn + 1.5f;
		APaperSpriteActor* Lamp = Place(TEXT("TreeStatusGreen"),LampColumn,-8.f,4.f);
		if (Lamp != nullptr) { Tree.StatusLamp = Lamp->GetRenderComponent(); UpdateTreeStatus(Tree); }
	}
}

bool UForestrySubsystem::TryRestoreTreePieces(FManagedTree& Tree)
{
	ULevelManagerSubsystem* Level = GetWorld()->GetSubsystem<ULevelManagerSubsystem>();
	for (const auto& Piece : Tree.PendingPieces)
	{
		ABlockBase* Cover = Level->GetBlockAtWorldLocation(Piece.Location);
		if ((Cover != nullptr && (Cover->IsMineable() == false || Cover->IsFalling())) || (Cover == nullptr && Level->IsBlockCellEmpty(Piece.Location) == false)) { return false; }
		if (GetWorld()->OverlapAnyTestByObjectType(Piece.Location, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(FVector(7.2f)))) { return false; }
	}
	Tree.PendingPieces.RemoveAll([&](const FTreePieceSaveData& Piece)
	{
		if (ABlockBase* Cover = Level->GetBlockAtWorldLocation(Piece.Location)) { Cover->SetItemDropEnabled(false); Cover->Destroy(); }
		if (Level->TryPlaceBlock(Piece.BlockKey,Piece.Location) == false) { return false; }
		Tree.Pieces.Add(Level->GetBlockAtWorldLocation(Piece.Location)); return true;
	});
	return Tree.PendingPieces.IsEmpty();
}

bool UForestrySubsystem::TryGrowTree(FManagedTree& Tree)
{
	ULevelManagerSubsystem* Level = GetWorld()->GetSubsystem<ULevelManagerSubsystem>();
	const int32 GroundRow = Level->GetSurfaceRow(Tree.Column) - 1;
	ABlockBase* Ground = Level->GetBlockAtPosition(FVector2D(Tree.Column, GroundRow));
	if (Ground == nullptr || Ground->IsBreaking() || Ground->IsFalling()) { return false; }
	const int32 Stage = FMath::Clamp(Tree.GrowthStage + 1, 1, 4);
	TArray<TPair<FIntPoint, FName>> Shape;
	for (int32 H = 1; H <= Stage; ++H) { Shape.Add({FIntPoint(Tree.Column, GroundRow - H), TEXT("TreeTrunk")}); }
	const int32 Radius = Stage == 1 ? 0 : (Stage == 4 ? 2 : 1);
	const int32 CanopyHeight = FMath::Min(Stage, 3);
	for (int32 Y = 0; Y < CanopyHeight; ++Y) { for (int32 X = -Radius; X <= Radius; ++X)
	{
		if (Stage >= 3 && Y == 0 && FMath::Abs(X) == Radius) { continue; }
		const FName Key(*FString::Printf(TEXT("TreeLeaves_%d_%d"), X + 2, Y));
		if (UDataManager::Get(this)->GetBlockDataTableRow(Key) != nullptr) { Shape.Add({FIntPoint(Tree.Column + X, GroundRow - Stage - CanopyHeight + Y), Key}); }
	} }
	for (const auto& Part : Shape)
	{
		ABlockBase* Existing = Level->GetBlockAtPosition(FVector2D(Part.Key));
		if (Existing != nullptr && Tree.Pieces.Contains(Existing) == false) { return false; }
		if (Existing == nullptr && Level->IsBlockCellEmpty(FVector((Part.Key.X+0.5f)*16.f,-20.f,-(Part.Key.Y+0.5f)*16.f)) == false) { return false; }
		const FVector Center((Part.Key.X + 0.5f) * 16.f, -20.f, -(Part.Key.Y + 0.5f) * 16.f);
		if (GetWorld()->OverlapAnyTestByObjectType(Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(FVector(7.2f)))) { return false; }
	}
	for (const auto& Block : Tree.Pieces) { if (Block.IsValid()) { Block->SetItemDropEnabled(false); Block->Destroy(); } }
	Tree.Pieces.Reset();
	for (const auto& Part : Shape)
	{
		FTreePieceSaveData& Piece = Tree.PendingPieces.AddDefaulted_GetRef(); Piece.BlockKey = Part.Value;
		Piece.Location = FVector((Part.Key.X+0.5f)*16.f,-20.f,-(Part.Key.Y+0.5f)*16.f);
	}
	Tree.GrowthStage = Stage; Tree.ExpectedPieceCount = Shape.Num(); Tree.bHarvested = false;
	Tree.RegrowAt = FDateTime::UtcNow().ToUnixTimestamp() + UDataManager::Get(this)->GetGameSettingDataAsset()->Forestry.GrowthStageSeconds;
	TryRestoreTreePieces(Tree);
	return true;
}

void UForestrySubsystem::UpdateTreeStatus(FManagedTree& Tree)
{
	if (Tree.StatusLamp.IsValid() == false) { return; }
	const auto* Style = UDataManager::Get(this)->GetVisualStyleDataAsset();
	const bool bDebris = Tree.bHarvested && (Tree.PendingPieces.IsEmpty() == false || Tree.Pieces.ContainsByPredicate([](const auto& Piece) { return Piece.IsValid() && Piece->IsBreaking() == false; }));
	if (Style != nullptr) { Tree.StatusLamp->SetSprite(Style->TownSprites.FindRef(bDebris ? TEXT("TreeStatusRed") : TEXT("TreeStatusGreen"))); }
}

void UForestrySubsystem::OnGrowthTimer()
{
	UpdateTrees(FDateTime::UtcNow().ToUnixTimestamp());
}
