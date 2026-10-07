// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_CharacterBase.h"
#include "Character/CNF_PlayerController.h"
#include "Character/CNF_AIController.h"
#include "CodeNeonForge.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "Tags/CNFGameplayTags.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Component/CNF_PotionComponent.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_NodeManager.h"
#include "Core/CNF_GameInstance.h"
#include "Core/CNF_GameMode.h"
#include "Data/CNF_CardDataRow.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Components/WidgetComponent.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "UI/Battle/CNF_HealthBarWidget.h"
#include "UI/Battle/CNF_StatusEffectWidget.h"
#include "UI/Dungeon/CNF_EnemyTooltipWidget.h"
#include "UI/Dungeon/CNF_EnemyIntentWidget.h"
#include "Engine/DataTable.h"
#include "Animation/AnimMontage.h"

namespace
{
	// 머리 위 위젯은 아랫변 중앙, 발밑 위젯은 윗변 중앙을 앵커에 붙인다.
	const FVector2D HeadWidgetGroupPivot(0.5f, 1.0f);
	const FVector2D FeetWidgetGroupPivot(0.5f, 0.0f);
}

ACNF_CharacterBase::ACNF_CharacterBase()
	: TeamID(0)
{
	// 이름/의도 위젯을 체력바 화면 위치 기준 픽셀 오프셋으로 고정하려면 매 프레임 재투영이 필요하다.
	// 다만 기본은 꺼두고, 실제로 머리 위 위젯을 띄우는 캐릭터(주로 몬스터)에서만 BeginPlay 때 켠다.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet    = CreateDefaultSubobject<UCNF_AttributeSet>   (TEXT("AttributeSet"));
	DeckComponent   = CreateDefaultSubobject<UCNF_DeckComponent>  (TEXT("DeckComponent"));
	RelicComponent  = CreateDefaultSubobject<UCNF_RelicComponent> (TEXT("RelicComponent"));
	PotionComponent = CreateDefaultSubobject<UCNF_PotionComponent>(TEXT("PotionComponent"));

	// World space 위젯은 씬 블룸의 영향을 받아 흰색 텍스트/배경이 뽀샤시하게 번진다
	// (Screen space였을 땐 톤매핑 이후 합성이라 영향 없었음). 전역 블룸 설정은 그대로 두고,
	// 위젯 밝기만 블룸 임계값 아래로 살짝 낮춰서 번짐을 없앤다.
	const FLinearColor WorldWidgetBloomSafeTint(0.85f, 0.85f, 0.85f, 1.0f);

	// HealthBarWidgetClass가 지정된 캐릭터(주로 몬스터)에서만 BeginPlay 시 활성화된다.
	HealthBarWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidgetComponent"));
	HealthBarWidgetComponent->SetupAttachment(RootComponent);
	HealthBarWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	HealthBarWidgetComponent->SetDrawSize(FVector2D(210.0f, 50.0f));
	HealthBarWidgetComponent->SetVisibility(false);
	HealthBarWidgetComponent->SetTintColorAndOpacity(WorldWidgetBloomSafeTint);
	// 위젯끼리의 그리기 순서(가장 낮음=맨 뒤). 이름/의도가 체력바에 가려지지 않도록
	// 체력바를 맨 뒤로 두고 이름·의도를 그 위에 올린다. (월드 Z 오프셋이 화면상 좁아져 서로
	// 겹치더라도 최소한 이름/의도가 체력바 뒤로 숨지 않게 하는 안전장치)
	HealthBarWidgetComponent->SetTranslucentSortPriority(0);

	EnemyNameWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("EnemyNameWidgetComponent"));
	EnemyNameWidgetComponent->SetupAttachment(RootComponent);
	EnemyNameWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	EnemyNameWidgetComponent->SetDrawSize(FVector2D(400.0f, 80.0f));
	EnemyNameWidgetComponent->SetVisibility(false);
	EnemyNameWidgetComponent->SetTintColorAndOpacity(WorldWidgetBloomSafeTint);
	EnemyNameWidgetComponent->SetTranslucentSortPriority(10);

	IntentWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("IntentWidgetComponent"));
	IntentWidgetComponent->SetupAttachment(RootComponent);
	IntentWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	IntentWidgetComponent->SetDrawSize(FVector2D(256.0f, 256.0f));
	IntentWidgetComponent->SetVisibility(false);
	IntentWidgetComponent->SetTintColorAndOpacity(WorldWidgetBloomSafeTint);
	IntentWidgetComponent->SetTranslucentSortPriority(20);

	StatusEffectWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("StatusEffectWidgetComponent"));
	StatusEffectWidgetComponent->SetupAttachment(RootComponent);
	StatusEffectWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	StatusEffectWidgetComponent->SetDrawSize(FVector2D(140.0f, 32.0f));
	StatusEffectWidgetComponent->SetVisibility(false);
	StatusEffectWidgetComponent->SetTintColorAndOpacity(WorldWidgetBloomSafeTint);
}

UAbilitySystemComponent* ACNF_CharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACNF_CharacterBase::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] BeginPlay: %s (TeamID=%d)"), *GetName(), TeamID);

	// 플레이어 캐릭터(TeamID==0)는 GameInstance 의 마스터 덱 및 성유물 리스트를 읽어와 각 컴포넌트에 주입
	if (TeamID == 0)
	{
		if (const UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
		{
			if (DeckComponent)
			{
				// 🛡️ DeckComponent::BeginPlay()에서 이미 GI 동기화 및 초기화가 완료되지 않았을 경우에만 InitDeck 실행 (중복 셔플/에셋 로드 방지)
				if (DeckComponent->Deck.Num() == 0 && GI->MasterDeckCardIDs.Num() > 0)
				{
					DeckComponent->MasterDeck = GI->MasterDeckCardIDs;
					DeckComponent->InitDeck();
				}
				UE_LOG(LogCNF, Log, TEXT("[CharacterBase] GameInstance에서 덱 주입: %d장 (DrawPile=%d장)"),
					GI->MasterDeckCardIDs.Num(), DeckComponent->Deck.Num());
			}

			if (RelicComponent)
			{
				RelicComponent->Relics.Empty();
				for (const FName& RelicID : GI->AcquiredRelicIDs)
				{
					if (!RelicID.IsNone())
					{
						FCNF_RelicItem Item;
						Item.RelicID = RelicID;
						RelicComponent->Relics.Add(Item);
					}
				}

				// 저주 유물은 GameInstance::ActiveTimedRelics(Level 재로드에도 살아남는 원본)에서 진행 상태를 그대로 복원
				for (const FCNF_TimedRelicState& State : GI->ActiveTimedRelics)
				{
					FCNF_RelicItem Item;
					Item.RelicID = State.RelicID;
					Item.bIsTimed = true;
					Item.bIsActive = true;
					Item.RemainingTriggers = State.RemainingTriggers;
					Item.GrantedAtFloor = State.GrantedAtFloor;
					RelicComponent->Relics.Add(Item);
				}

				RelicComponent->OnRelicBattleStartBonus.RemoveAll(this);
				RelicComponent->OnRelicBattleStartBonus.AddDynamic(this, &ACNF_CharacterBase::HandleRelicBattleStartBonus);
				RelicComponent->OnRelicBattleEndHeal.RemoveAll(this);
				RelicComponent->OnRelicBattleEndHeal.AddDynamic(this, &ACNF_CharacterBase::HandleRelicBattleEndHeal);

				// 시작 유물은 배열에 직접 주입되어 OnRelicObtained가 안 나가므로, 목록 변경 이벤트를 직접 방송해 바 초기 갱신을 보장
				RelicComponent->OnRelicsChanged.Broadcast();
				UE_LOG(LogCNF, Log, TEXT("[CharacterBase] GameInstance에서 성유물 주입: %d개"), GI->AcquiredRelicIDs.Num());
			}

			if (PotionComponent)
			{
				for (int32 i = 0; i < PotionComponent->PotionSlots.Num(); ++i)
				{
					PotionComponent->PotionSlots[i].PotionID = NAME_None;
				}
				const TArray<FName> PotionIDsToLoad = GI->AcquiredPotionIDs;
				for (const FName& PotionID : PotionIDsToLoad)
				{
					if (!PotionID.IsNone())
					{
						PotionComponent->EquipPotion(PotionID);
					}
				}
				UE_LOG(LogCNF, Log, TEXT("[CharacterBase] GameInstance에서 물약 주입: %d개"), PotionIDsToLoad.Num());
			}

			//  선택된 캐릭터의 MaxHP 및 이월된 CurrentHP를 GAS AttributeSet에 주입!
			if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
			{
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), GI->PlayerMaxHP);
				ASC->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), GI->PlayerCurrentHP);
				UE_LOG(LogCNF, Log, TEXT("[CharacterBase] GameInstance에서 캐릭터 HP 주입 완료: %.0f / %.0f"),
					GI->PlayerCurrentHP, GI->PlayerMaxHP);
			}
		}
		else
		{
			UE_LOG(LogCNF, Warning, TEXT("[CharacterBase] GameInstance 캐스트 실패 - 덱/성유물/물약 주입 불가"));
		}
	}

	// 덱 주입 및 셔플이 100% 완반된 안전한 시점에 GAS 어빌리티 일괄 등록
	InitializeAbilities();

	// 위젯의 Pivot을 앵커 쪽 끝으로 밀어서(중앙 정렬이 아니라) 캐릭터 머리/발이 위젯 절반에 파묻히지 않게 한다.
	const FVector2D TopGroupPivot = HeadWidgetGroupPivot;
	const FVector2D BottomGroupPivot = FeetWidgetGroupPivot;

	// HealthBarWidgetClass가 지정된 캐릭터만 체력바를 띄운다(기본 머리 위, 옵션 시 발밑).
	if (HealthBarWidgetComponent && HealthBarWidgetClass)
	{
		HealthBarWidgetComponent->SetPivot(bHealthBarBelowCharacter ? HealthBarBelowPivot : TopGroupPivot);
		HealthBarWidgetComponent->SetWidgetClass(HealthBarWidgetClass);
		HealthBarWidgetComponent->SetVisibility(true);
		HealthBarWidgetComponent->InitWidget();
		UpdateHealthBarWidget();
	}

	if (EnemyNameWidgetComponent && EnemyNameWidgetClass)
	{
		EnemyNameWidgetComponent->SetPivot(TopGroupPivot);
		EnemyNameWidgetComponent->SetWidgetClass(EnemyNameWidgetClass);
		EnemyNameWidgetComponent->SetVisibility(true);
		EnemyNameWidgetComponent->InitWidget();
	}

	if (IntentWidgetComponent && IntentWidgetClass)
	{
		IntentWidgetComponent->SetPivot(TopGroupPivot);
		IntentWidgetComponent->SetWidgetClass(IntentWidgetClass);
		IntentWidgetComponent->SetVisibility(true);
		IntentWidgetComponent->InitWidget();
	}

	// StatusEffectWidgetClass가 지정된 캐릭터는 발밑에 상태이상바를 띄운다.
	if (StatusEffectWidgetComponent && StatusEffectWidgetClass)
	{
		StatusEffectWidgetComponent->SetPivot(BottomGroupPivot);
		StatusEffectWidgetComponent->SetWidgetClass(StatusEffectWidgetClass);
		StatusEffectWidgetComponent->SetVisibility(true);
		StatusEffectWidgetComponent->InitWidget();
		UpdateStatusEffectWidget();
	}

	// 캡슐 콜리전(2D는 스프라이트 바운드) 기준 앵커 + 폴백 위치. 스프라이트가 나중에 바뀌면 거기서 다시 호출된다.
	RefreshWidgetAnchors();

	// World space로 띄우는 위젯이 하나라도 있으면 매 프레임 카메라를 바라보게 회전을 맞춰야 한다
	// (이름/의도는 추가로 체력바 화면 위치 기준 픽셀 오프셋 재투영도 필요).
	const bool bNeedsHeadWidgetTick = (HealthBarWidgetComponent && HealthBarWidgetClass) ||
	                                  (EnemyNameWidgetComponent && EnemyNameWidgetClass) ||
	                                  (IntentWidgetComponent && IntentWidgetClass) ||
	                                  (StatusEffectWidgetComponent && StatusEffectWidgetClass);
	if (bNeedsHeadWidgetTick)
	{
		SetActorTickEnabled(true);
		UpdateHeadWidgetScreenOffsets(); // 첫 프레임 깜빡임 방지용 1회 즉시 보정(투영 준비 안 됐으면 다음 틱에 반영)
	}
}

void ACNF_CharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateHeadWidgetScreenOffsets();
}

void ACNF_CharacterBase::UpdateHeadWidgetScreenOffsets()
{
	if (!HealthBarWidgetComponent)
	{
		return;
	}

	const bool bWantName = EnemyNameWidgetComponent && EnemyNameWidgetClass;
	const bool bWantIntent = IntentWidgetComponent && IntentWidgetClass;
	const bool bWantHealthBar = HealthBarWidgetClass != nullptr;
	const bool bWantStatusEffect = StatusEffectWidgetComponent && StatusEffectWidgetClass;
	if (!bWantName && !bWantIntent && !bWantHealthBar && !bWantStatusEffect)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager)
	{
		return;
	}

	// World space 위젯 평면은 액터 회전을 그대로 따라가므로, 캐릭터가 카메라를 정면으로 보지
	// 않는 배틀 구도(옆에서 보는 배틀 카메라 등)에서는 위젯이 옆면(얇은 선)으로 보인다.
	// 매 프레임 위젯을 카메라 화면(이미지 평면)과 평행하게 회전시켜 항상 카메라를 향하게 한다.
	// 카메라 "위치"를 바라보게 하면 원근 카메라에서 화면 가장자리 위젯이 사다리꼴로 비스듬히 보이므로,
	// 모든 위젯에 카메라 forward의 반대 방향을 동일하게 적용한다.
	const FRotator FacingCameraPlane = (-PC->PlayerCameraManager->GetCameraRotation().Vector()).Rotation();
	if (bWantHealthBar)
	{
		HealthBarWidgetComponent->SetWorldRotation(FacingCameraPlane);
	}
	if (bWantStatusEffect)
	{
		StatusEffectWidgetComponent->SetWorldRotation(FacingCameraPlane);
	}

	// 체력바 위젯 컴포넌트의 실제 월드 위치를 기준점으로 삼는다(이름/의도를 이 위로 N픽셀 올린다).
	const FVector BaseWorld = HealthBarWidgetComponent->GetComponentLocation();

	// 기준점과, 기준점에서 월드로 ProbeWorld만큼 위로 올린 점을 각각 화면에 투영해
	// "월드 1유닛 = 화면 몇 픽셀" 비율을 구한다. 화면 Y는 아래로 증가하므로 위로 갈수록 Y가 작아진다.
	// 이 비율을 매 프레임 다시 구하기 때문에 카메라 거리/줌/FOV가 어떻든 항상 일정한 픽셀 간격이 유지된다.
	constexpr float ProbeWorld = 100.0f;
	FVector2D ScreenBase, ScreenProbe;
	if (!PC->ProjectWorldLocationToScreen(BaseWorld, ScreenBase) ||
		!PC->ProjectWorldLocationToScreen(BaseWorld + FVector(0.0f, 0.0f, ProbeWorld), ScreenProbe))
	{
		return; // 투영 실패(카메라 뒤 등) → BeginPlay에서 세팅한 월드 오프셋 폴백 유지
	}

	const float PixelsPerProbe = ScreenBase.Y - ScreenProbe.Y; // 위로 갈수록 양수
	if (PixelsPerProbe <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	// 해상도가 줄면 캐릭터는 화면에서 작아지는데 위젯만 같은 픽셀이면 상대적으로 커져 겹친다.
	// 픽셀 단위(크기 + 픽셀 오프셋) 전체에 같은 UI 배율을 곱해 화면 대비 비율을 유지한다.
	const float WorldPerPixel = (ProbeWorld / PixelsPerProbe) * GetWorldWidgetUIScale();

	ApplyPixelPerfectWidgetScale(WorldPerPixel);

	// 체력바를 발밑에 둔 경우: 체력바는 발밑 앵커에서 HealthBarBelowScreenOffset 픽셀만큼 더 아래,
	// 상태이상바는 체력바 바로 아래, 이름/의도는 머리 위 앵커 기준.
	const bool bBelow = bHealthBarBelowCharacter;
	if (bBelow)
	{
		const FVector FeetWorld = GetActorTransform().TransformPosition(FVector(0.0f, 0.0f, CachedFeetWidgetAnchorZ));
		const FVector HealthBarWorld = FeetWorld - FVector(0.0f, 0.0f, HealthBarBelowScreenOffset * WorldPerPixel);
		if (bWantHealthBar)
		{
			HealthBarWidgetComponent->SetWorldLocation(HealthBarWorld);
		}
		if (bWantStatusEffect)
		{
			// 앵커에서 체력바 아래 가장자리까지 = (1 - PivotY) * 높이. Pivot을 바꿔도 버프바가 바로 아래를 따라간다.
			const float HealthBarBottomPx = bWantHealthBar
				? (1.0f - HealthBarBelowPivot.Y) * HealthBarWidgetComponent->GetDrawSize().Y
				: 0.0f;
			const float DropPx = HealthBarBottomPx + StatusEffectBelowHealthBarGap;
			StatusEffectWidgetComponent->SetWorldLocation(HealthBarWorld - FVector(0.0f, 0.0f, DropPx * WorldPerPixel));
		}
	}
	const FVector HeadBaseWorld = bBelow
		? GetActorTransform().TransformPosition(FVector(0.0f, 0.0f, CachedHeadWidgetAnchorZ))
		: BaseWorld;

	// X/Y는 기준점과 동일하게 맞춰 수평 정렬까지 일치시키고, Z만 원하는 픽셀만큼 위로 올린다.
	if (bWantName)
	{
		const FVector NameLocation = HeadBaseWorld + FVector(0.0f, 0.0f, EnemyNameScreenOffset * WorldPerPixel);
		EnemyNameWidgetComponent->SetWorldLocation(NameLocation);
		EnemyNameWidgetComponent->SetWorldRotation(FacingCameraPlane);
	}
	if (bWantIntent)
	{
		const FVector IntentLocation = HeadBaseWorld + FVector(0.0f, 0.0f, IntentScreenOffset * WorldPerPixel);
		IntentWidgetComponent->SetWorldLocation(IntentLocation);
		IntentWidgetComponent->SetWorldRotation(FacingCameraPlane);
	}
}

void ACNF_CharacterBase::ApplyPixelPerfectWidgetScale(float WorldPerPixel)
{
	const FVector PixelScale(WorldPerPixel);
	UWidgetComponent* const WorldWidgets[] = {
		HealthBarWidgetComponent, EnemyNameWidgetComponent, IntentWidgetComponent, StatusEffectWidgetComponent };

	for (UWidgetComponent* Widget : WorldWidgets)
	{
		if (Widget && Widget->IsVisible())
		{
			Widget->SetWorldScale3D(PixelScale);
		}
	}
}

void ACNF_CharacterBase::RefreshWidgetAnchors()
{
	// 캡슐 콜리전(2D는 스프라이트 바운드) 기준으로 머리 위/발밑 앵커를 계산해서 캐릭터 크기가
	// 달라져도(3D 몬스터, 2D 스프라이트 등) 위젯이 알아서 맞는 위치에 뜨도록 한다.
	CachedHeadWidgetAnchorZ = GetAutoWidgetTopOffset();
	CachedFeetWidgetAnchorZ = GetAutoWidgetBottomOffset();

	// 아래는 기본(폴백) 위치. Tick(UpdateHeadWidgetScreenOffsets)이 투영에 성공하면 픽셀 오프셋 기준으로 덮어쓴다.
	if (HealthBarWidgetComponent)
	{
		HealthBarWidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f,
			bHealthBarBelowCharacter ? CachedFeetWidgetAnchorZ : CachedHeadWidgetAnchorZ));
	}
	if (EnemyNameWidgetComponent)
	{
		EnemyNameWidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, CachedHeadWidgetAnchorZ + EnemyNameHeightOffset));
	}
	if (IntentWidgetComponent)
	{
		IntentWidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, CachedHeadWidgetAnchorZ + IntentWidgetHeightOffset));
	}
	if (StatusEffectWidgetComponent)
	{
		StatusEffectWidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, CachedFeetWidgetAnchorZ));
	}
}

void ACNF_CharacterBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	ApplyBlueprintWidgetPreview();
#endif
}

#if WITH_EDITOR
void ACNF_CharacterBase::ApplyBlueprintWidgetPreview()
{
	const UWorld* World = GetWorld();
	if (!World || World->WorldType != EWorldType::EditorPreview)
	{
		return; // 레벨 에디터/PIE/게임에서는 런타임 로직(BeginPlay/Tick)만 사용
	}

	struct FPreviewEntry
	{
		UWidgetComponent* Component;
		TSubclassOf<UUserWidget> WidgetClass;
	};
	const FPreviewEntry Entries[] = {
		{ HealthBarWidgetComponent, HealthBarWidgetClass },
		{ EnemyNameWidgetComponent, EnemyNameWidgetClass },
		{ IntentWidgetComponent, IntentWidgetClass },
		{ StatusEffectWidgetComponent, StatusEffectWidgetClass } };

	// 네이티브 컴포넌트는 컨스트럭션 재실행 시 초기화되지 않으므로, 끌 때는 명시적으로 숨긴다.
	if (!bPreviewWidgetsInBlueprint)
	{
		for (const FPreviewEntry& Entry : Entries)
		{
			if (Entry.Component)
			{
				Entry.Component->SetVisibility(false);
			}
		}
		return;
	}

	const float TopAnchor = GetAutoWidgetTopOffset();
	const float BottomAnchor = GetAutoWidgetBottomOffset();

	// 런타임 UpdateHeadWidgetScreenOffsets와 같은 배치 규칙을 고정 배율(WidgetPreviewWorldPerPixel)로 재현한다.
	const float WorldPerPixel = WidgetPreviewWorldPerPixel;
	const bool bBelow = bHealthBarBelowCharacter;
	const float HealthBarZ = bBelow ? BottomAnchor - HealthBarBelowScreenOffset * WorldPerPixel : TopAnchor;
	const float HealthBarBottomPx = (HealthBarWidgetComponent && HealthBarWidgetClass)
		? (1.0f - HealthBarBelowPivot.Y) * HealthBarWidgetComponent->GetDrawSize().Y
		: 0.0f;
	const float StatusZ = bBelow
		? HealthBarZ - (HealthBarBottomPx + StatusEffectBelowHealthBarGap) * WorldPerPixel
		: BottomAnchor;

	const float LocalZ[] = {
		HealthBarZ,
		TopAnchor + EnemyNameScreenOffset * WorldPerPixel,
		TopAnchor + IntentScreenOffset * WorldPerPixel,
		StatusZ };
	const FVector2D Pivots[] = {
		bBelow ? HealthBarBelowPivot : HeadWidgetGroupPivot, HeadWidgetGroupPivot, HeadWidgetGroupPivot, FeetWidgetGroupPivot };

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Entries); ++Index)
	{
		UWidgetComponent* Component = Entries[Index].Component;
		if (!Component)
		{
			continue;
		}
		const bool bHasClass = Entries[Index].WidgetClass != nullptr;
		Component->SetVisibility(bHasClass);
		if (!bHasClass)
		{
			continue;
		}
		Component->SetWidgetClass(Entries[Index].WidgetClass);
		Component->InitWidget();
		Component->SetRelativeLocation(FVector(0.0f, 0.0f, LocalZ[Index]));
		Component->SetPivot(Pivots[Index]);
		Component->SetWorldScale3D(FVector(WorldPerPixel));
		if (Component != StatusEffectWidgetComponent)
		{
			Component->SetRelativeRotation(FRotator(0.0f, WidgetPreviewYaw, 0.0f));
		}
	}
}
#endif

float ACNF_CharacterBase::GetWorldWidgetUIScale() const
{
	const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
	return ViewportScale > KINDA_SMALL_NUMBER ? ViewportScale : 1.0f;
}

float ACNF_CharacterBase::GetAutoWidgetTopOffset() const
{
	if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		return Capsule->GetScaledCapsuleHalfHeight();
	}
	return 0.0f;
}

float ACNF_CharacterBase::GetAutoWidgetBottomOffset() const
{
	if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		return -Capsule->GetScaledCapsuleHalfHeight();
	}
	return 0.0f;
}



void ACNF_CharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] PossessedBy: %s → Controller=%s"),
		*GetName(), NewController ? *NewController->GetName() : TEXT("nullptr"));

	if (!AbilitySystemComponent)
	{
		UE_LOG(LogCNF, Error, TEXT("[CharacterBase] PossessedBy: ASC가 null - GAS 초기화 불가"));
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	if (Cast<APlayerController>(NewController))
	{
		if (UCNF_GameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance<UCNF_GameInstance>() : nullptr)
		{
			UDataTable* CharacterDataTable = GI->GetCharacterDataTable();
			if (CharacterDataTable)
			{
				if (const FCNF_CharacterDataRow* CharacterRow = CharacterDataTable->FindRow<FCNF_CharacterDataRow>(
					GI->SelectedCharacterID, TEXT("PossessedBy")))
				{
					InitializeFromCharacterData(*CharacterRow);
				}
			}
		}
	}

	// 기존 바인딩 중복 등록 방지 정리
	UnbindASCDelegates();

	// 체력 소진 시 HandleDeath 바인딩
	if (AttributeSet)
	{
		AttributeSet->OnOutOfHealth.AddDynamic(this, &ACNF_CharacterBase::HandleDeath);
	}

	// 체력바 위젯이 매 체력 변화에 실시간으로 갱신되도록 바인딩
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetHealthAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleHealthAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetMaxHealthAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleHealthAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetBlockAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleBlockAttributeChanged);
	UpdateHealthBarWidget();

	// 상태이상바가 취약/약화/감전/스턴/힘/민첩/중독 스택 변화에 실시간으로 갱신되도록 바인딩
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetVulnerableAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleStatusEffectAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetWeakAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleStatusEffectAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetShockAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleStatusEffectAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetStunnedAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleStatusEffectAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetStrengthAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleStatusEffectAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetDexterityAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleStatusEffectAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetPoisonAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleStatusEffectAttributeChanged);

	// 표식(Mark)은 GameplayTag이므로 별도 태그 변경 델리게이트로 바인딩
	AbilitySystemComponent->RegisterGameplayTagEvent(
		CNFTags::CNFStates::Status::Status_Mark, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ACNF_CharacterBase::HandleMarkTagChanged);
	UpdateStatusEffectWidget();

	// BattleManager에 전투 참여자로 등록
	if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(this))
	{
		BM->RegisterCombatant(this);
	}
}

void ACNF_CharacterBase::UnbindASCDelegates()
{
	if (AttributeSet)
	{
		AttributeSet->OnOutOfHealth.RemoveAll(this);
	}

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetHealthAttribute()).RemoveAll(this);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetMaxHealthAttribute()).RemoveAll(this);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetBlockAttribute()).RemoveAll(this);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetVulnerableAttribute()).RemoveAll(this);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetWeakAttribute()).RemoveAll(this);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetShockAttribute()).RemoveAll(this);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetStunnedAttribute()).RemoveAll(this);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetStrengthAttribute()).RemoveAll(this);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetDexterityAttribute()).RemoveAll(this);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetPoisonAttribute()).RemoveAll(this);
		AbilitySystemComponent->RegisterGameplayTagEvent(
			CNFTags::CNFStates::Status::Status_Mark, EGameplayTagEventType::NewOrRemoved).RemoveAll(this);
	}
}

void ACNF_CharacterBase::UnPossessed()
{
	UnbindASCDelegates();

	Super::UnPossessed();
}

void ACNF_CharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (RelicComponent)
	{
		RelicComponent->OnRelicBattleStartBonus.RemoveAll(this);
		RelicComponent->OnRelicBattleEndHeal.RemoveAll(this);
	}

	UnbindASCDelegates();

	Super::EndPlay(EndPlayReason);
}

void ACNF_CharacterBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}
}

void ACNF_CharacterBase::InitializeAbilities()
{
	if (!HasAuthority())
	{
		return;
	}
	if (!AbilitySystemComponent || !DeckComponent || !DeckComponent->CardDataTable)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CharacterBase] InitializeAbilities 스킵 (%s): ASC=%s, Deck=%s, CardDataTable=%s"),
			*GetName(),
			AbilitySystemComponent ? TEXT("OK") : TEXT("null"),
			DeckComponent          ? TEXT("OK") : TEXT("null"),
			(DeckComponent && DeckComponent->CardDataTable) ? TEXT("OK") : TEXT("null (BP에서 설정 필요)"));
		return;
	}

	int32 RegisteredCount = 0;
	TSet<FName> UniqueCardIDs(DeckComponent->MasterDeck.Num() > 0 ? DeckComponent->MasterDeck : DeckComponent->Deck);
	for (const FName& CardID : UniqueCardIDs)
	{
		FName BaseCardID;
		bool bIsUpgraded = false;
		FCNF_CardDataRow::ParseCardID(CardID, BaseCardID, bIsUpgraded);
		if (const FCNF_CardDataRow* Row = DeckComponent->CardDataTable->FindRow<FCNF_CardDataRow>(BaseCardID, TEXT("InitializeAbilities")))
		{
			if (Row->AbilityClass && HasAuthority())
			{
				// 🛡️ 중복 어빌리티 Spec 등록 방지: 이미 등록된 어빌리티는 건너뜀
				if (!AbilitySystemComponent->FindAbilitySpecFromClass(Row->AbilityClass))
				{
					FGameplayAbilitySpec AbilitySpec(Row->AbilityClass, 1, -1, this);
					AbilitySystemComponent->GiveAbility(AbilitySpec);
					++RegisteredCount;
				}
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] InitializeAbilities 완료 (%s): 고유 %d종 어빌리티 등록 (덱 총 %d장)"),
		*GetName(), RegisteredCount, DeckComponent->Deck.Num());
}

bool ACNF_CharacterBase::TryInterceptFatalDamage()
{
	if (bDeathHandled)
	{
		return false;
	}

	if (!AbilitySystemComponent || !AttributeSet)
	{
		return false;
	}

	const float MaxHP = AttributeSet->GetMaxHealth();
	float ResurrectHeal = 0.0f;
	FName SourceItemName = NAME_None;
	bool bResurrected = false;

	// 1. [우선순위 1] 포션 컴포넌트의 부활 물약(예: 요정의 병) 자동 발동 검사
	if (PotionComponent && PotionComponent->TryConsumeResurrectPotion(MaxHP, ResurrectHeal, SourceItemName))
	{
		bResurrected = true;
		UE_LOG(LogCNF, Warning, TEXT("[CharacterBase] %s 치명상 방어 성공! 부활 물약(%s) 자동 소모 (회복 체력: +%.0f)"),
			*GetName(), *SourceItemName.ToString(), ResurrectHeal);
	}
	// 2. [우선순위 2] 성유물 컴포넌트의 부활 성유물(예: 도마뱀 꼬리) 1회 소모 검사
	else if (RelicComponent && RelicComponent->TryConsumeResurrectRelic(MaxHP, ResurrectHeal, SourceItemName))
	{
		bResurrected = true;
		UE_LOG(LogCNF, Warning, TEXT("[CharacterBase] %s 치명상 방어 성공! 부활 성유물(%s) 발동 (회복 체력: +%.0f)"),
			*GetName(), *SourceItemName.ToString(), ResurrectHeal);
	}

	if (bResurrected)
	{
		// 체력 회복 및 게임 인스턴스 세션 동기화
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), ResurrectHeal);

		if (GetTeamID() == 0)
		{
			if (UWorld* World = GetWorld())
			{
				if (UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(World->GetGameInstance()))
				{
					GI->PlayerCurrentHP = ResurrectHeal;
					GI->PlayerMaxHP = MaxHP;
					GI->SaveSession();
				}
			}
		}

		// 체력바 위젯 즉시 갱신
		UpdateHealthBarWidget();

		// 부활 델리게이트 방송 (VFX, SFX, 애니메이션, UI 연출 트리거)
		OnCharacterResurrected.Broadcast(this, ResurrectHeal, SourceItemName);
		return true;
	}

	return false;
}

void ACNF_CharacterBase::HandleDeath(AActor* DeadActor)
{
	if (DeadActor != this)
	{
		return;
	}

	if (bDeathHandled)
	{
		return;
	}

	// ⭐️ [치명상 인터셉트 및 부활(Resurrect) 훅 실행]
	if (TryInterceptFatalDamage())
	{
		UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 치명상 인터셉트 성공 - 사망 플로우 조기 복귀"), *GetName());
		return;
	}

	bDeathHandled = true;

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 사망 (TeamID=%d)"), *GetName(), TeamID);

	// 캡슐 콜리전은 즉시 비활성화한다 (타겟팅/마우스 피킹 방지 - 시각 연출과 무관하게 즉시 처리해야 함)
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// 승패 판정 트리거 전에 BattleManager를 먼저 확보해서, 이 캐릭터의 사망 비주얼이 다 끝날 때까지
	// 결과 발표를 늦춰달라고 등록해둔다 (FinishDeathVisual() 끝에서 OnDeathVisualFinished를 브로드캐스트).
	UWorld* World = GetWorld();
	ACNF_BattleManager* BM = World ? ACNF_BattleManager::Get(World) : nullptr;
	if (BM)
	{
		BM->RegisterPendingDeathVisual(this);
	}

	// 타격 Notify를 기다리지 않고 사망 비주얼을 즉시 처리한다.
	FinishDeathVisual();

	// 승패 판정 트리거.
	// 주의: 여기서 BM->Combatants 배열을 직접 건드리면 안 된다. 이 사망 처리는
	// BattleManager::ExecuteEnemyIntents() 가 바로 그 Combatants 를 range-for 로 순회하는
	// 도중(몹의 공격이 플레이어를 죽이는 경우) 동기적으로 호출될 수 있는데, 순회 중인 배열을
	// 안에서 Remove() 하면 반복자가 깨져 크래시가 난다(TCheckedPointerIterator 검증 실패).
	// 죽은 캐릭터는 Combatants 에서 제거하지 않아도 CheckWinCondition/ExecuteEnemyIntents
	// 양쪽 다 Health<=0 체크로 이미 걸러내므로 배열에서 굳이 빼지 않아도 안전하다.
	if (BM)
	{
		UE_LOG(LogCNF, Log, TEXT("[CharacterBase] 승패 판정 트리거"));
		BM->CheckWinCondition();
	}
}

void ACNF_CharacterBase::FinishDeathVisual()
{
	// ⭐️ 사망 시 실행 중이거나 예약된 모든 어빌리티 즉각 취소 (댕글링 태스크 및 크래시 방어)
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();
	}

	// 1. 머리 위 체력바, 이름 레이블, 인텐트 위젯 숨김
	if (HealthBarWidgetComponent)
	{
		HealthBarWidgetComponent->SetVisibility(false);
	}
	if (EnemyNameWidgetComponent)
	{
		EnemyNameWidgetComponent->SetVisibility(false);
	}
	if (IntentWidgetComponent)
	{
		IntentWidgetComponent->SetVisibility(false);
	}
	if (StatusEffectWidgetComponent)
	{
		StatusEffectWidgetComponent->SetVisibility(false);
	}

	const float DeathVisualDuration = ApplyDeathVisual();

	// 2. 몬스터(TeamID != 0) 사망 처리
	if (TeamID != 0)
	{
		const float MonsterDeathCleanupDelay = FMath::Max(0.8f, DeathVisualDuration);

		// 소멸 즉시 리필 할 때, 같은 몬스터인 경우 구분이 안갈 때가 있어서 Delay 부여
		const float MonsterRefillDelay = MonsterDeathCleanupDelay * 2.0f;

		// AI 컨트롤러 정지 및 디태치, 그리고 몬스터 시체 소멸 시점에 맞춰 컨트롤러 액터 소멸 (월드 누수 차단)
		if (AController* Ctrl = GetController())
		{
			Ctrl->UnPossess();
			Ctrl->SetLifeSpan(MonsterDeathCleanupDelay);
		}

		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}

		// 몬스터 액터를 월드에서 깔끔하게 자동 소멸
		SetLifeSpan(MonsterDeathCleanupDelay);

		// 대기 중인 증원 몹이 있으면 시체가 사라지는 시점에 맞춰 이 자리에 하나 리필한다.
		// 🛡️ GameMode의 ScheduleRefillFromQueue를 호출하여 타이머 핸들 관리 및 전투 종료 시 자동 취소(CancelPendingRefill) 연동 (비전투 룸 고스트 스폰 방지)
		if (ACNF_GameMode* GameMode = Cast<ACNF_GameMode>(UGameplayStatics::GetGameMode(this)))
		{
			GameMode->ScheduleRefillFromQueue(this, MonsterRefillDelay);
		}
	}
	else
	{
		// 플레이어 사망 시 래그돌 피직스 (피직스 에셋이 지정된 유효한 3D 메시인 경우에만 가동하여 2D 캐릭터 경고 및 틱 부하 방지)
		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			if (MeshComp->IsVisible() && MeshComp->GetPhysicsAsset())
			{
				MeshComp->SetSimulatePhysics(true);
				MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			}
		}
	}

	OnDeathVisualFinished.Broadcast();
}

void ACNF_CharacterBase::HandleHealthAttributeChanged(const FOnAttributeChangeData& Data)
{
	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s %s 변경: %.1f → %.1f (TeamID=%d)"),
		*GetName(), *Data.Attribute.GetName(), Data.OldValue, Data.NewValue, TeamID);

	// 체력이 감소한 경우(피격 시) 피격 횟수 카운터 증가 (피에는 피 등 코스트 할인 연동)
	// ⚠️ MaxHealthAttribute 감소는 피격이 아니므로 명시적으로 HealthAttribute 인 경우에만 카운트
	if (Data.Attribute == UCNF_AttributeSet::GetHealthAttribute() && Data.NewValue < Data.OldValue)
	{
		++TimesDamagedThisCombat;
		UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 피격 횟수 누적: %d회"), *GetName(), TimesDamagedThisCombat);

		// 예약된 공격은 Notify 시점에 NotifyHitReceived()가 대신 재생하므로 여기선 건너뛴다 (중복 재생 방지)
		if (Data.NewValue > 0.0f && PendingDeferredHitVisualCount == 0)
		{
			PlayHitVisual();
		}
	}

	UpdateHealthBarWidget();
}

void ACNF_CharacterBase::HandleBlockAttributeChanged(const FOnAttributeChangeData& Data)
{
	UpdateHealthBarWidget();
}

void ACNF_CharacterBase::HandleStatusEffectAttributeChanged(const FOnAttributeChangeData& Data)
{
	UpdateStatusEffectWidget();

	// 몬스터 자신에게 상태이상이 걸렸을 때 실시간 의도(Intent) 수치 즉각 갱신
	if (ACNF_AIController* AI = Cast<ACNF_AIController>(GetController()))
	{
		UpdateIntentWidget(AI->CurrentIntent.IntentType, AI->GetPreviewIntentDamage());
	}
	// 플레이어가 취약 등 상태이상 변동 시 필드의 모든 적 의도 수치 일괄 갱신
	else if (GetTeamID() == 0)
	{
		if (UWorld* World = GetWorld())
		{
			if (ACNF_BattleManager* BM = ACNF_BattleManager::Get(World))
			{
				for (const TObjectPtr<ACNF_CharacterBase>& Combatant : BM->Combatants)
				{
					if (Combatant && Combatant->GetTeamID() != 0 && Combatant->IsAlive())
					{
						if (ACNF_AIController* EnemyAI = Cast<ACNF_AIController>(Combatant->GetController()))
						{
							Combatant->UpdateIntentWidget(EnemyAI->CurrentIntent.IntentType, EnemyAI->GetPreviewIntentDamage());
						}
					}
				}
			}
		}
	}
}

void ACNF_CharacterBase::HandleMarkTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	UpdateStatusEffectWidget();
}

void ACNF_CharacterBase::UpdateIntentWidget(ECNF_EnemyIntentType IntentType, float Value)
{
	if (!IntentWidgetComponent)
	{
		return;
	}
	if (UCNF_EnemyIntentWidget* IntentWidget = Cast<UCNF_EnemyIntentWidget>(IntentWidgetComponent->GetUserWidgetObject()))
	{
		IntentWidget->UpdateIntent(IntentType, Value);
	}
}

void ACNF_CharacterBase::UpdateHealthBarWidget()
{
	if (!HealthBarWidgetComponent || !AttributeSet)
	{
		return;
	}

	if (UCNF_HealthBarWidget* HealthBarWidget = Cast<UCNF_HealthBarWidget>(HealthBarWidgetComponent->GetUserWidgetObject()))
	{
		HealthBarWidget->UpdateHealth(AttributeSet->GetHealth(), AttributeSet->GetMaxHealth(), AttributeSet->GetBlock());
	}
}

namespace
{
	void AddIconEntryIfActive(TArray<FCNF_StatusIconEntry>& Entries, ECNF_StatusIconKind Kind, float Value, bool bShowValue)
	{
		if (FMath::IsNearlyZero(Value))
		{
			return;
		}

		FCNF_StatusIconEntry Entry;
		Entry.Kind = Kind;
		Entry.Value = FMath::RoundToInt(Value);
		Entry.bShowValue = bShowValue;
		Entries.Add(Entry);
	}
}

void ACNF_CharacterBase::UpdateStatusEffectWidget()
{
	if (!StatusEffectWidgetComponent || !AttributeSet)
	{
		return;
	}

	UCNF_StatusEffectWidget* StatusEffectWidget = Cast<UCNF_StatusEffectWidget>(StatusEffectWidgetComponent->GetUserWidgetObject());
	if (!StatusEffectWidget)
	{
		return;
	}

	TArray<FCNF_StatusIconEntry> Entries;

	// 스택형 상태이상: 0보다 클 때만 표시
	AddIconEntryIfActive(Entries, ECNF_StatusIconKind::Vulnerable, AttributeSet->GetVulnerable(), true);
	AddIconEntryIfActive(Entries, ECNF_StatusIconKind::Weak, AttributeSet->GetWeak(), true);
	AddIconEntryIfActive(Entries, ECNF_StatusIconKind::Shock, AttributeSet->GetShock(), true);
	AddIconEntryIfActive(Entries, ECNF_StatusIconKind::Stunned, AttributeSet->GetStunned(), true);
	AddIconEntryIfActive(Entries, ECNF_StatusIconKind::Poison, AttributeSet->GetPoison(), true);
	AddIconEntryIfActive(Entries, ECNF_StatusIconKind::Strength, AttributeSet->GetStrength(), true);
	AddIconEntryIfActive(Entries, ECNF_StatusIconKind::Dexterity, AttributeSet->GetDexterity(), true);

	// 표식(Mark) 있음/없음만 표시
	if (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(CNFTags::CNFStates::Status::Status_Mark))
	{
		FCNF_StatusIconEntry MarkEntry;
		MarkEntry.Kind = ECNF_StatusIconKind::Mark;
		MarkEntry.bShowValue = false;
		Entries.Add(MarkEntry);
	}

	StatusEffectWidget->RefreshIcons(Entries);
}

void ACNF_CharacterBase::HandleRelicBattleStartBonus(FCNF_RelicBattleBonus TotalBonus)
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	if (TotalBonus.BonusStrength > 0.0f)
	{
		const float CurStr = AbilitySystemComponent->GetNumericAttribute(UCNF_AttributeSet::GetStrengthAttribute());
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), CurStr + TotalBonus.BonusStrength);
	}

	if (TotalBonus.BonusBlock > 0.0f)
	{
		const float CurBlock = AbilitySystemComponent->GetNumericAttribute(UCNF_AttributeSet::GetBlockAttribute());
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), CurBlock + TotalBonus.BonusBlock);
	}

	if (TotalBonus.BonusMana > 0.0f)
	{
		const float CurMana = AbilitySystemComponent->GetNumericAttribute(UCNF_AttributeSet::GetManaAttribute());
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetManaAttribute(), CurMana + TotalBonus.BonusMana);
	}

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] 성유물 전투 시작 보너스 적용: 힘+%.0f, 방어도+%.0f, 마나+%.0f"),
		TotalBonus.BonusStrength, TotalBonus.BonusBlock, TotalBonus.BonusMana);
}

void ACNF_CharacterBase::HandleRelicBattleEndHeal(float TotalHeal)
{
	if (!AbilitySystemComponent || TotalHeal <= 0.0f)
	{
		return;
	}

	const float CurHP = AbilitySystemComponent->GetNumericAttribute(UCNF_AttributeSet::GetHealthAttribute());
	const float MaxHP = AbilitySystemComponent->GetNumericAttribute(UCNF_AttributeSet::GetMaxHealthAttribute());
	const float NewHP = FMath::Min(CurHP + TotalHeal, MaxHP);

	AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), NewHP);
	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] 성유물 전투 승리 체력 회복 적용: +%.0f HP (현재 HP: %.0f / %.0f)"),
		TotalHeal, NewHP, MaxHP);
}

void ACNF_CharacterBase::InitializeFromMonsterData(const FCNF_MonsterDataRow& MonsterRow)
{
	int32 StageIndex = 1;
	if (UWorld* World = GetWorld())
	{
		if (ACNF_PlayerController* PC = Cast<ACNF_PlayerController>(World->GetFirstPlayerController()))
		{
			if (ACNF_NodeManager* NM = PC->GetNodeManager())
			{
				StageIndex = NM->StageIndex;
			}
		}
	}

	// ⭐️ 스테이지 비례 체력 스케일링 계산: BaseHP + HealthPerStage * (StageIndex - 1)
	const float StageHPBonus = MonsterRow.HealthPerStage * FMath::Max(0, StageIndex - 1);
	const float FinalMaxHealth = MonsterRow.MaxHealth + StageHPBonus;

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), FinalMaxHealth);
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), FinalMaxHealth);
	}

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 몬스터 스폰 (Stage %d): 기본 HP %.0f + 스테이지 보너스 %.0f ➔ 최종 HP %.0f"),
		*MonsterRow.MonsterName.ToString(), StageIndex, MonsterRow.MaxHealth, StageHPBonus, FinalMaxHealth);

	if (ACNF_AIController* AIController = Cast<ACNF_AIController>(GetController()))
	{
		AIController->MonsterData = MonsterRow;
		AIController->CurrentIntentIndex = 0; // ⭐️ 첫 턴은 항상 1번 패턴부터 시작하도록 인덱스 0 리셋

		// OnPossess 시점엔 MonsterData가 비어있어 CurrentIntent가 기본값(Attack, Value=0)으로 잡히므로,
		// 데이터가 채워진 지금 다시 선택해서 첫 턴 Intent를 유효한 값으로 갱신.
		AIController->SelectNextIntent();
	}

	if (EnemyNameWidgetComponent)
	{
		if (UCNF_EnemyTooltipWidget* NameWidget = Cast<UCNF_EnemyTooltipWidget>(EnemyNameWidgetComponent->GetUserWidgetObject()))
		{
			NameWidget->InitializeFromEnemy(this);
		}
	}

	FCNF_SpriteFlipbookSet MonsterSprites;
	MonsterSprites.IdleSequence = MonsterRow.IdleSequence;
	MonsterSprites.AttackSequence = MonsterRow.AttackSequence;
	MonsterSprites.BuffSequence = MonsterRow.BuffSequence;
	MonsterSprites.HitSequence = MonsterRow.HitSequence;
	MonsterSprites.Death = MonsterRow.DeathFlipbook;
	MonsterSprites.bMirrorDeath = MonsterRow.bMirrorDeathFlipbook;
	MonsterSprites.DeathSFX = MonsterRow.DeathSFX;
	MonsterSprites.SpriteScale = MonsterRow.SpriteScale;
	ApplySpriteFlipbook(MonsterSprites);
}

void ACNF_CharacterBase::InitializeFromCharacterData(const FCNF_CharacterDataRow& CharacterRow)
{
	FCNF_SpriteFlipbookSet CharacterSprites;
	CharacterSprites.IdleSequence = CharacterRow.IdleSequence;
	CharacterSprites.AttackSequence = CharacterRow.AttackSequence;
	CharacterSprites.HitSequence = CharacterRow.HitSequence;
	CharacterSprites.Death = CharacterRow.DeathFlipbook;
	CharacterSprites.bMirrorDeath = CharacterRow.bMirrorDeathFlipbook;
	ApplySpriteFlipbook(CharacterSprites);
}

void ACNF_CharacterBase::ApplySpriteFlipbook(const FCNF_SpriteFlipbookSet& InSprites)
{
}

void ACNF_CharacterBase::PlayHitVisual()
{
}

void ACNF_CharacterBase::NotifyHitReceived()
{
	if (PendingDeferredHitVisualCount > 0)
	{
		--PendingDeferredHitVisualCount;
	}
	if (IsAlive())
	{
		PlayHitVisual();
	}
}

void ACNF_CharacterBase::ReserveDeferredHitVisual()
{
	++PendingDeferredHitVisualCount;
}

bool ACNF_CharacterBase::CanDeferAttackImpactToNotify() const
{
	return false;
}

float ACNF_CharacterBase::ApplyDeathVisual()
{
	return 0.0f;
}

void ACNF_CharacterBase::SetEnemyHighlight(bool bHighlight)
{
	if (UPrimitiveComponent* TargetComp = GetHighlightTargetComponent())
	{
		TargetComp->SetRenderCustomDepth(bHighlight);
		TargetComp->SetCustomDepthStencilValue(bHighlight ? HighlightStencilValue : 0);
	}
}

UPrimitiveComponent* ACNF_CharacterBase::GetHighlightTargetComponent() const
{
	return GetMesh();
}

FBox ACNF_CharacterBase::GetTargetingBounds() const
{
	if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		return Capsule->Bounds.GetBox();
	}
	return GetComponentsBoundingBox();
}

bool ACNF_CharacterBase::IsAlive() const
{
	return !bDeathHandled && AttributeSet && AttributeSet->GetHealth() > 0.f;
}

float ACNF_CharacterBase::PlayAttackAnimation(const TSoftObjectPtr<UAnimMontage>& OverrideMontage)
{
	float Duration = 0.6f;

	UAnimMontage* MontageToPlay = OverrideMontage.IsNull() ? nullptr : OverrideMontage.LoadSynchronous();

	if (!MontageToPlay)
	{
		MontageToPlay = DefaultAttackMontage;
	}

	if (MontageToPlay)
	{
		const float PlayedLength = PlayAnimMontage(MontageToPlay);
		if (PlayedLength > 0.0f)
		{
			Duration = FMath::Max(0.6f, PlayedLength);
			UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 공격 몽타주 재생: %s (길이: %.2f초)"),
				*GetName(), *MontageToPlay->GetName(), Duration);
			return Duration;
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 공격 몽타주 없음 ➔ 기본 0.6초 딜레이 적용"), *GetName());
	return 0.6f;
}

float ACNF_CharacterBase::PlayBuffAnimation()
{
	return 0.6f;
}

void ACNF_CharacterBase::NotifyAttackImpact()
{
	OnAttackImpact.Broadcast();
}

void ACNF_CharacterBase::AddTurnBuff(ECNF_TurnBuffEffect EffectType, float Value, FName SourceCardID)
{
	if (EffectType == ECNF_TurnBuffEffect::None || Value <= 0.0f)
	{
		return;
	}

	// 동일 출처의 동일 버프 효과가 이미 등록되어 있다면 수치를 누적(중첩)
	for (FCNF_TurnTriggerBuff& ExistingBuff : ActiveTurnBuffs)
	{
		if (ExistingBuff.EffectType == EffectType && ExistingBuff.BuffSourceID == SourceCardID)
		{
			ExistingBuff.Value += Value;
			UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 기존 턴 버프 중첩: Type=%d, Source=%s ➔ 총 수치=%.1f"),
				*GetName(), (int32)EffectType, *SourceCardID.ToString(), ExistingBuff.Value);
			UpdateStatusEffectWidget();
			return;
		}
	}

	// 새 턴 버프 추가
	FCNF_TurnTriggerBuff NewBuff;
	NewBuff.EffectType = EffectType;
	NewBuff.Value = Value;
	NewBuff.BuffSourceID = SourceCardID;
	ActiveTurnBuffs.Add(NewBuff);

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 새 턴 지속 버프 등록: Type=%d, Value=%.1f, Source=%s (총 활성 버프: %d개)"),
		*GetName(), (int32)EffectType, Value, *SourceCardID.ToString(), ActiveTurnBuffs.Num());
	UpdateStatusEffectWidget();
}

void ACNF_CharacterBase::ClearTurnBuffs()
{
	ActiveTurnBuffs.Empty();
	TimesDamagedThisCombat = 0;
	PendingDeferredHitVisualCount = 0;
	if (AttributeSet && AttributeSet->GetHealth() > 0.0f)
	{
		bDeathHandled = false;
	}

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetStrengthAttribute(), 0.0f);
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetDexterityAttribute(), 0.0f);
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetBlockAttribute(), 0.0f);
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetWeakAttribute(), 0.0f);
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetVulnerableAttribute(), 0.0f);
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetShockAttribute(), 0.0f);
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetStunnedAttribute(), 0.0f);
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetPoisonAttribute(), 0.0f);

		if (AbilitySystemComponent->HasMatchingGameplayTag(CNFTags::CNFStates::Status::Status_Mark))
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(CNFTags::CNFStates::Status::Status_Mark);
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 모든 턴 지속 파워 버프, 상태이상(Weak, Vuln, Str, Dex, Shock, Stun, Mark) 및 피격 카운터 초기화 완료"), *GetName());
	UpdateStatusEffectWidget();
	UpdateHealthBarWidget();
}
