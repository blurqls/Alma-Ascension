#include "Character/CNF_NPCBase.h"
#include "Character/CNF_HallPlayerController.h"
#include "UI/CNF_DialogueWidget.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "CodeNeonForge.h"

ACNF_NPCBase::ACNF_NPCBase()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FClassFinder<UCNF_DialogueWidget> DialogueFinder(TEXT("/Game/UI/WBP_DialogueUI"));
	if (DialogueFinder.Succeeded())
	{
		DialogueWidgetClass = DialogueFinder.Class;
	}

	MeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MeshComponent"));
	RootComponent = MeshComponent;
	MeshComponent->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetSphereRadius(250.0f);
	InteractionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	PromptWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("PromptWidgetComponent"));
	PromptWidgetComponent->SetupAttachment(RootComponent);
	PromptWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	PromptWidgetComponent->SetDrawSize(FVector2D(160.0f, 40.0f));
	PromptWidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 200.0f));
	PromptWidgetComponent->SetVisibility(false);
}

void ACNF_NPCBase::BeginPlay()
{
	Super::BeginPlay();

	if (InteractionSphere)
	{
		InteractionSphere->OnComponentBeginOverlap.AddDynamic(this, &ACNF_NPCBase::OnOverlapBegin);
		InteractionSphere->OnComponentEndOverlap.AddDynamic(this, &ACNF_NPCBase::OnOverlapEnd);
	}
}

void ACNF_NPCBase::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor != this)
	{
		APawn* OverlapPawn = Cast<APawn>(OtherActor);
		if (OverlapPawn && OverlapPawn->IsPlayerControlled())
		{
			bPlayerInRange = true;
			if (PromptWidgetComponent)
			{
				PromptWidgetComponent->SetVisibility(true);
			}
			UE_LOG(LogCNF, Log, TEXT("[NPC] 플레이어 접근 감지: %s (NPCID: %s)"), *GetName(), *NPCID.ToString());
		}
	}
}

void ACNF_NPCBase::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (OtherActor && OtherActor != this)
	{
		APawn* OverlapPawn = Cast<APawn>(OtherActor);
		if (OverlapPawn && OverlapPawn->IsPlayerControlled())
		{
			bPlayerInRange = false;
			if (PromptWidgetComponent)
			{
				PromptWidgetComponent->SetVisibility(false);
			}

			// 🛡️ 대화창이 켜진 채로 플레이어가 범위를 벗어난 경우 대화창을 안전하게 닫고 고아(Orphan) UI 방지
			if (IsValid(ActiveDialogueWidget))
			{
				ActiveDialogueWidget->OnDialogueCompleted.RemoveDynamic(this, &ACNF_NPCBase::HandleDialogueEnded);
				ActiveDialogueWidget->CloseDialogue();
				ActiveDialogueWidget = nullptr;
			}
		}
	}
}

void ACNF_NPCBase::Interact(APlayerController* InteractingPC)
{
	if (!InteractingPC || !bPlayerInRange)
	{
		return;
	}

	if (!DialogueWidgetClass)
	{
		DialogueWidgetClass = UCNF_DialogueWidget::StaticClass();
	}

	if (!IsValid(ActiveDialogueWidget) || !ActiveDialogueWidget->IsInViewport())
	{
		ActiveDialogueWidget = CreateWidget<UCNF_DialogueWidget>(InteractingPC, DialogueWidgetClass);
		if (ActiveDialogueWidget)
		{
			ActiveDialogueWidget->OnDialogueCompleted.RemoveDynamic(this, &ACNF_NPCBase::HandleDialogueEnded);
			ActiveDialogueWidget->OnDialogueCompleted.AddUniqueDynamic(this, &ACNF_NPCBase::HandleDialogueEnded);
			ActiveDialogueWidget->AddToViewport(500);
			ActiveDialogueWidget->StartDialogue(DefaultDialogueID);
			UE_LOG(LogCNF, Log, TEXT("[NPC] %s 와의 대화 개시 (DialogueID=%s)"), *NPCName.ToString(), *DefaultDialogueID.ToString());
		}
	}
	else
	{
		ActiveDialogueWidget->AdvanceDialogue();
	}
}

void ACNF_NPCBase::HandleDialogueEnded(FName CompletedDialogueID)
{
	// 🎭 던전 가이드 NPC인 경우 대화 종료 시 캐릭터 선택 화면 자동 팝업
	if (bIsDungeonGuideNPC)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (ACNF_HallPlayerController* HallPC = Cast<ACNF_HallPlayerController>(PC))
			{
				HallPC->OpenCharacterSelectUI();
			}
		}
	}

	ActiveDialogueWidget = nullptr;
	UE_LOG(LogCNF, Log, TEXT("[NPC] %s 대화 종료 콜백 완료 (DungeonGuide=%d)"), *NPCName.ToString(), bIsDungeonGuideNPC);
}
