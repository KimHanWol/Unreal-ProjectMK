#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Tests/AutomationEditorCommon.h"
#include "ProjectMK/AbilitySystem/AttributeSet/AttributeSet_Block.h"
#include "ProjectMK/AbilitySystem/AttributeSet/AttributeSet_Character.h"
#include "ProjectMK/Actor/Block/BlockBase.h"
#include "ProjectMK/Actor/Character/MKCharacter.h"
#include "ProjectMK/Core/Manager/DataManager.h"
#include "ProjectMK/Core/Subsystem/ForestrySubsystem.h"
#include "ProjectMK/Core/Subsystem/LevelManagerSubsystem.h"
#include "ProjectMK/Core/Subsystem/SaveGameSubsystem.h"
#include "ProjectMK/Helper/Utils/GameplayAbilityUtils.h"

namespace
{
	class FRaisedFacilitiesCommand : public IAutomationLatentCommand
	{
	public:
		explicit FRaisedFacilitiesCommand(FAutomationTestBase* InTest) : Test(InTest), Started(FPlatformTime::Seconds()) {}
		virtual bool Update() override
		{
			UWorld* World = GEditor->PlayWorld;
			AMKCharacter* Player = World != nullptr ? Cast<AMKCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)) : nullptr;
			if (Player == nullptr) { if (FPlatformTime::Seconds()-Started>30) { Test->AddError(TEXT("Raised facility fixture timed out")); return true; } return false; }
			auto* Level = World->GetSubsystem<ULevelManagerSubsystem>();
			auto* Data = UDataManager::Get(World);
			auto* Settings = const_cast<UGameSettingDataAsset*>(Data->GetGameSettingDataAsset());
			auto* Movement = Player->GetCharacterMovement();
			auto* Controller = Player->GetController<APlayerController>();
			const float HalfHeight = Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			if (Step == 0)
			{
				USaveGameSubsystem::Get(World)->StartPlaytestSession();
				SavedGeneration = Settings->MineableLevelGeneration;
				auto& Generation = Settings->MineableLevelGeneration;
				Generation.StartColumn=0; Generation.WidthInBlocks=128; Generation.DepthInBlocks=24;
				Generation.FallingStructureCount=0; Generation.EmptyBlockRatio=0; Generation.RockBlockRatio=0;
				Generation.bGenerateDecorations=false; Generation.BuriedChestMaxCount=0;
				Player->SetActorLocation(FVector(40.5f*16,-20,200));
				Level->RegenerateMineableBlocks(1637);
				auto* Forest = World->GetSubsystem<UForestrySubsystem>();
				if (!Test->TestEqual(TEXT("Three raised tree plots are generated"),Forest->GetTrees().Num(),3)) { return Finish(Settings); }
				const auto& Tree = Forest->GetTrees()[0];
				Ground = -Level->GetSurfaceRow(Tree.Column)*16.f;
				Column = Tree.Column;
				const int32 PlotRow = Level->GetSurfaceRow(Column)-1;
				ABlockBase* Planter = Level->GetBlockAtPosition(FVector2D(Column,PlotRow));
				ABlockBase* Side = Level->GetBlockAtPosition(FVector2D(Column-1,PlotRow));
				if (!Test->TestNotNull(TEXT("The planter occupies the walking-height cell"),Planter) || !Test->TestNotNull(TEXT("A fixed side support is present"),Side)) { return Finish(Settings); }
				Test->TestEqual(TEXT("Tree roots are raised by exactly one block"),Planter->GetSupportSurfaceZ(),Ground+16);
				Test->TestTrue(TEXT("A ground-level character fits underneath the tree"),HalfHeight*2<16);
				for (int32 Offset : {-1,1})
				{
					auto* Support = Level->GetBlockAtPosition(FVector2D(Column+Offset,PlotRow));
					Test->TestTrue(TEXT("Both fixed supports are standable and permanent"),Support && Support->IsClimbableSupport() && !Support->IsMineable() && !Support->CanFall() && Support->GetRecoveryItemKey().IsNone() && !Support->TryDestroyByExplosion());
				}
				ABlockBase* Trunk = Level->GetBlockAtPosition(FVector2D(Column,PlotRow-1));
				if (!Test->TestNotNull(TEXT("A trunk begins above the planter"),Trunk)) { return Finish(Settings); }
				const float Durability = Trunk->GetAbilitySystemComponent()->GetNumericAttribute(UAttributeSet_Block::GetDurabilityAttribute());
				Test->TestEqual(TEXT("Each trunk segment has 600 durability"),Durability,600.f);
				const auto* CharacterAttributes = CastChecked<UAttributeSet_Character>(Player->GetAbilitySystemComponent()->GetAttributeSet(UAttributeSet_Character::StaticClass()));
				const float Power = CharacterAttributes->GetDrillingPower();
				Test->AddInfo(FString::Printf(TEXT("Current drill: power %.1f, period %.2fs, trunk requires %.0f hits (%.1fs)"),Power,CharacterAttributes->GetDrillingPeriod(),FMath::CeilToFloat(Durability/Power),FMath::CeilToFloat(Durability/Power)*CharacterAttributes->GetDrillingPeriod()));
				FGameplayAbilityUtils::ApplyDamageToDurability(Trunk->GetAbilitySystemComponent(),nullptr,Power);
				Test->TestFalse(TEXT("One ordinary drill hit cannot break a trunk segment"),Trunk->IsBreaking());
				const auto* GeneralSupport = Data->GetBlockDataTableRow(TEXT("SupportBeam"));
				Test->TestEqual(TEXT("Player supports retain their recovery item"),GeneralSupport->RecoveryItemKey,FName(TEXT("SupportBeam")));
				Test->TestFalse(TEXT("Player supports retain explosion behavior"),GeneralSupport->bIsExplosionProof);
				for (int32 X=3;X<124;++X)
				{
					if (X>=88 && X<116) { continue; }
					const auto* Floor = Level->GetBlockAtPosition(FVector2D(X,Level->GetSurfaceRow(X)));
					Test->TestTrue(TEXT("Surface land outside the industrial outcrop remains soil"),Floor && Floor->GetTileIndex()!=Data->GetBlockDataTableRow(TEXT("SurfaceFoundation"))->TileIndex);
				}
				const auto* Industrial = Level->GetBlockAtPosition(FVector2D(100,Level->GetSurfaceRow(100)));
				Test->TestTrue(TEXT("The intentional industrial rock is retained"),Industrial && Industrial->GetTileIndex()==Data->GetBlockDataTableRow(TEXT("SurfaceFoundation"))->TileIndex);
				Movement->SetMovementMode(MOVE_Falling);
				Player->SetActorLocation(FVector((Column-1+.5f)*16,-20,Ground+16+HalfHeight+3));
				Movement->Velocity=FVector::ZeroVector;
				ChangedAt=World->GetTimeSeconds(); ++Step; return false;
			}
			if (World->GetTimeSeconds()-ChangedAt<0.6f) { return false; }
			if (Step == 1)
			{
				Test->TestTrue(TEXT("The player can stand on the fixed side support"),Movement->IsMovingOnGround() && FMath::IsNearlyEqual(Player->GetActorLocation().Z-HalfHeight,Ground+16,2.8f));
				Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::S,IE_Pressed,1.f));
				Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::S,IE_Released,0.f));
				ChangedAt=World->GetTimeSeconds(); ++Step; return false;
			}
			if (Step == 2)
			{
				Test->TestTrue(TEXT("S alone drops through the side support onto soil"),Movement->IsMovingOnGround() && Player->GetActorLocation().Z-HalfHeight<Ground+3);
				FHitResult Sweep;
				Player->SetActorLocation(FVector((Column+1.5f)*16,-20,Player->GetActorLocation().Z),true,&Sweep);
				Test->TestFalse(TEXT("The planter does not block the ground walking route"),Sweep.bBlockingHit);
				const int32 TestColumn=37;
				const int32 Floor=Level->GetSurfaceRow(TestColumn);
				Level->PrepareSurfacePlatform(FIntPoint(TestColumn,Floor),1);
				auto* Deck=Level->GetSurfacePlatformAtColumn(TestColumn);
				if (auto* Soil=Level->GetBlockAtPosition(FVector2D(TestColumn,Floor))) { Soil->SetItemDropEnabled(false); Soil->Destroy(); }
				Test->TestTrue(TEXT("The deck is flush with the soil surface"),Deck && FMath::IsNearlyEqual(Deck->GetSupportSurfaceZ(),-Floor*16.f));
				Ground=-Floor*16.f;
				Movement->SetMovementMode(MOVE_Falling); Movement->Velocity=FVector::ZeroVector;
				Player->SetActorLocation(FVector((TestColumn+.5f)*16,-20,Ground+HalfHeight+3));
				ChangedAt=World->GetTimeSeconds(); ++Step; return false;
			}
			if (Step == 3)
			{
				Test->TestTrue(TEXT("The deck collision matches the visible top"),Movement->IsMovingOnGround() && FMath::IsNearlyEqual(Player->GetActorLocation().Z-HalfHeight,Ground,2.8f));
				Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Down,IE_Pressed,1.f));
				Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Down,IE_Released,0.f));
				ChangedAt=World->GetTimeSeconds(); ++Step; return false;
			}
			Test->TestTrue(TEXT("Down alone also drops through the thin deck"),Movement->IsMovingOnGround() && Player->GetActorLocation().Z-HalfHeight<Ground-10);
			return Finish(Settings);
		}
	private:
		bool Finish(UGameSettingDataAsset* Settings) { Settings->MineableLevelGeneration=SavedGeneration; return true; }
		FAutomationTestBase* Test;
		double Started;
		int32 Step=0;
		int32 Column=0;
		float Ground=0;
		float ChangedAt=0;
		FMineableLevelGenerationSettings SavedGeneration;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRaisedFacilitiesTest,"ProjectMK.PIE.World.RaisedForestryAndFacilityDecks",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRaisedFacilitiesTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FRaisedFacilitiesCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}
#endif
