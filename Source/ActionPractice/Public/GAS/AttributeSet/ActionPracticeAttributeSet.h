#pragma once

#include "CoreMinimal.h"
#include "GAS/AttributeSet/BaseAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "ActionPracticeAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
		GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
		GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
		GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
		GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

UCLASS()
class ACTIONPRACTICE_API UActionPracticeAttributeSet : public UBaseAttributeSet
{
	GENERATED_BODY()

public:
#pragma region "Public Variables"
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vital")
	float StaminaDepletionDuration = 0.5f;

	// ===== Primary Attributes =====

	//Strength 근력
	UPROPERTY(BlueprintReadOnly, Category = "Stats", ReplicatedUsing = OnRep_Strength)
	FGameplayAttributeData Strength;
	ATTRIBUTE_ACCESSORS(UActionPracticeAttributeSet, Strength)

	//Dexterity 기력
	UPROPERTY(BlueprintReadOnly, Category = "Stats", ReplicatedUsing = OnRep_Dexterity)
	FGameplayAttributeData Dexterity;
	ATTRIBUTE_ACCESSORS(UActionPracticeAttributeSet, Dexterity)

	// ===== Secondary Attributes (Primary 기반 계산된 능력치, 필요하면 추가) =====

#pragma endregion

#pragma region "Public Functions"
	UActionPracticeAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	//Duration, Infinite에서 수행
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

	//Instant, Periodic에서 수행
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;

	//GE 직후 Instant, Periodic에서 수행
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	//디버그 무한 HP — 서버에서 설정, 켜져 있으면 Health 베이스 값 감소 차단 (Shipping 빌드에서는 무시)
	void SetDebugInfiniteHealth(bool bEnable) { bDebugInfiniteHealth = bEnable; }
	FORCEINLINE bool IsDebugInfiniteHealth() const { return bDebugInfiniteHealth; }

#pragma endregion

protected:
#pragma region "Protected Functions"
	UFUNCTION()
	virtual void OnRep_Strength(const FGameplayAttributeData& OldStrength);

	UFUNCTION()
	virtual void OnRep_Dexterity(const FGameplayAttributeData& OldDexterity);

#pragma endregion

private:
#pragma region "Private Variables"

	//서버 전용 디버그 플래그 (복제 안 함, HP 값 자체가 복제됨)
	bool bDebugInfiniteHealth = false;

#pragma endregion
};