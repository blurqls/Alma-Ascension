// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Battle/CNF_RelicBarWidget.h"
#include "UI/Battle/CNF_RelicSlotWidget.h"
#include "UI/Dungeon/CNF_EnemyIntentDescription.h"
#include "Component/CNF_RelicComponent.h"
#include "Components/WrapBox.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Engine/DataTable.h"
#include "GameFramework/Pawn.h"

void UCNF_RelicBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	EnsureComponentBound();
	RefreshRelics();
}

void UCNF_RelicBarWidget::NativeDestruct()
{
	if (CachedRelicComp.IsValid())
	{
		CachedRelicComp->OnRelicObtained.RemoveDynamic(this, &UCNF_RelicBarWidget::HandleRelicObtained);
		CachedRelicComp->OnRelicsChanged.RemoveDynamic(this, &UCNF_RelicBarWidget::HandleRelicsChanged);
	}

	if (RelicDescription)
	{
		RelicDescription->RemoveFromParent();
		RelicDescription = nullptr;
	}

	Super::NativeDestruct();
}

void UCNF_RelicBarWidget::ShowRelicDescription(const FGeometry& AnchorGeometry, const FText& Name, const FText& Description, UTexture2D* Icon)
{
	if (!RelicDescriptionClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[RelicBar] ShowRelicDescription: RelicDescriptionClass가 비어 있음. WBP_RelicBarWidget에서 지정하세요."));
		return;
	}

	// 설명 패널 지연 생성(적 의도 설명과 동일한 뷰포트 오버레이 방식).
	if (!RelicDescription)
	{
		RelicDescription = CreateWidget<UCNF_EnemyIntentDescription>(GetOwningPlayer(), RelicDescriptionClass);
		if (!RelicDescription)
		{
			UE_LOG(LogTemp, Warning, TEXT("[RelicBar] ShowRelicDescription: CreateWidget 실패(GetOwningPlayer=%s)."),
				GetOwningPlayer() ? TEXT("valid") : TEXT("NULL"));
			return;
		}
		RelicDescription->AddToViewport(1000);
		// 위쪽-중앙(0.5, 0.0)을 기준으로 삼으면 기준 위치의 '바로 아래·가로 중앙'에 패널이 놓인다.
		RelicDescription->SetAlignmentInViewport(FVector2D(0.5f, 0.0f));
		UE_LOG(LogTemp, Warning, TEXT("[RelicBar] 설명 패널 생성 및 뷰포트 추가 완료."));
	}

	RelicDescription->UpdateFromRelic(Name, Description, Icon);

	// 슬롯 하단 중앙의 화면(뷰포트) 좌표를 구해 유물 바로 아래에 패널을 띄운다.
	const FVector2D AbsBottomCenter = AnchorGeometry.GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 1.0f));
	FVector2D PixelPos = FVector2D::ZeroVector;
	FVector2D ViewportPos = FVector2D::ZeroVector;
	USlateBlueprintLibrary::AbsoluteToViewport(this, AbsBottomCenter, PixelPos, ViewportPos);

	FVector2D FinalPos = ViewportPos + RelicDescScreenOffset;

	// 가로 중앙정렬이라 화면 왼쪽 끝 유물이면 패널 왼쪽 절반이 잘릴 수 있다.
	// 패널 폭의 절반만큼 최소 X를 확보해 화면 안으로 밀어준다(레이아웃된 뒤에만 유효).
	const FVector2D PanelSize = RelicDescription->GetDesiredSize();
	if (PanelSize.X > 0.f)
	{
		const float HalfW = PanelSize.X * 0.5f;
		FinalPos.X = FMath::Max(FinalPos.X, HalfW + 4.f);
	}

	RelicDescription->SetVisibility(ESlateVisibility::HitTestInvisible);
	RelicDescription->SetPositionInViewport(FinalPos, false);

	UE_LOG(LogTemp, Warning, TEXT("[RelicBar] ShowRelicDescription: Name='%s' Desc='%s' Icon=%s | Final=(%.0f,%.0f) PanelW=%.0f"),
		*Name.ToString(), *Description.ToString(), Icon ? TEXT("있음") : TEXT("없음(NULL)"),
		FinalPos.X, FinalPos.Y, PanelSize.X);
}

void UCNF_RelicBarWidget::HideRelicDescription()
{
	if (RelicDescription)
	{
		RelicDescription->SetVisibility(ESlateVisibility::Collapsed);
	}
}

UCNF_RelicComponent* UCNF_RelicBarWidget::GetRelicComponent() const
{
	if (const APawn* Pawn = GetOwningPlayerPawn())
	{
		return Pawn->FindComponentByClass<UCNF_RelicComponent>();
	}
	return nullptr;
}

void UCNF_RelicBarWidget::EnsureComponentBound()
{
	if (!CachedRelicComp.IsValid())
	{
		if (UCNF_RelicComponent* RelicComp = GetRelicComponent())
		{
			CachedRelicComp = RelicComp;
			RelicComp->OnRelicObtained.AddUniqueDynamic(this, &UCNF_RelicBarWidget::HandleRelicObtained);
			RelicComp->OnRelicsChanged.AddUniqueDynamic(this, &UCNF_RelicBarWidget::HandleRelicsChanged);
		}
	}
}

void UCNF_RelicBarWidget::RefreshRelics()
{
	EnsureComponentBound();

	if (!Box_Relics)
	{
		return;
	}

	// 매번 통째로 다시 그린다(획득 개수가 적어 비용 부담 없음).
	Box_Relics->ClearChildren();

	UCNF_RelicComponent* RelicComp = CachedRelicComp.IsValid() ? CachedRelicComp.Get() : GetRelicComponent();
	if (!RelicComp || RelicComp->Relics.Num() == 0)
	{
		// 보유 성유물이 없으면 바 전체를 접는다(안 보이고 자리도 차지 안 함).
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	if (!RelicSlotClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[RelicBar] RelicSlotClass가 지정되지 않았습니다. WBP_RelicBar에서 WBP_RelicSlot을 지정하세요."));
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	UDataTable* DataTable = RelicComp->RelicDataTable;

	for (const FCNF_RelicItem& Item : RelicComp->Relics)
	{
		if (Item.RelicID.IsNone())
		{
			continue;
		}

		UCNF_RelicSlotWidget* SlotWidget = CreateWidget<UCNF_RelicSlotWidget>(this, RelicSlotClass);
		if (!SlotWidget)
		{
			continue;
		}

		UTexture2D* Icon = nullptr;
		FText Name;
		FText Description;
		if (DataTable)
		{
			if (const FCNF_RelicDataRow* Row = DataTable->FindRow<FCNF_RelicDataRow>(Item.RelicID, TEXT("RelicBarRefresh")))
			{
				Icon        = Row->RelicIcon.LoadSynchronous();
				Name        = Row->RelicName;
				Description = Row->Description;

				UE_LOG(LogTemp, Warning, TEXT("[RelicBar] 행 찾음: ID=%s Name='%s' Desc='%s'"),
					*Item.RelicID.ToString(), *Name.ToString(), *Description.ToString());
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("[RelicBar] 데이터 행 없음: ID=%s (DT_RelicData에 해당 행이 없음)"),
					*Item.RelicID.ToString());
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[RelicBar] RelicComponent에 RelicDataTable이 지정되지 않음 → 이름/설명 조회 불가."));
		}

		SlotWidget->SetupSlot(Item.RelicID, Icon, Name, Description);
		SlotWidget->SetOwnerBar(this);
		Box_Relics->AddChildToWrapBox(SlotWidget);
	}

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	UE_LOG(LogTemp, Warning, TEXT("[RelicBar] RefreshRelics: 슬롯 %d개 생성. RelicDescriptionClass=%s"),
		Box_Relics->GetChildrenCount(), RelicDescriptionClass ? TEXT("지정됨") : TEXT("비어있음(NULL)"));
}

void UCNF_RelicBarWidget::HandleRelicObtained(FCNF_RelicItem /*NewRelic*/)
{
	RefreshRelics();
}

void UCNF_RelicBarWidget::HandleRelicsChanged()
{
	RefreshRelics();
}
