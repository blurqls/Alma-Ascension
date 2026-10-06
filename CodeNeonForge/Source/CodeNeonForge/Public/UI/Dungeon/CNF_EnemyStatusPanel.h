#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_EnemyStatusPanel.generated.h"

class ACNF_CharacterBase;
class UTextBlock;

/** 적에게 적용된 상태효과만 표시하는 독립 패널. 효과가 없으면 패널 전체를 숨긴다. */
UCLASS()
class CODENEONFORGE_API UCNF_EnemyStatusPanel : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UCNF_EnemyStatusPanel(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Enemy Status")
	void UpdateFromEnemy(ACNF_CharacterBase* Enemy);

protected:
	virtual void NativePreConstruct() override;

	/* WBP_EnemyStatusPanel 안에 같은 이름의 TextBlock을 배치한다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StatusEffectText;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Status|Layout", meta = (ClampMin = "1.0"))
	float BodyWrapWidth = 240.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Status|Format")
	FText VulnerableStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Status|Format")
	FText WeakStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Status|Format")
	FText ShockStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Status|Format")
	FText StunStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Status|Format")
	FText StrengthStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Status|Format")
	FText DexterityStatusFormat;
};
