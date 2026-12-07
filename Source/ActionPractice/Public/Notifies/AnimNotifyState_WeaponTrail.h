#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_WeaponTrail.generated.h"

class AWeapon;

//구간 동안 장착 무기의 궤적 이펙트를 켬 (이펙트·소켓은 WeaponDataAsset, 부착·갱신은 AWeapon 담당)
//몽타주는 모든 클라이언트에서 재생되므로 복제 없이 로컬 연출로 동작, 데디케이티드 서버에서는 무시
UCLASS(meta = (DisplayName = "Weapon Trail"))
class ACTIONPRACTICE_API UAnimNotifyState_WeaponTrail : public UAnimNotifyState
{
	GENERATED_BODY()

public:
#pragma region "Public Variables"

#pragma endregion

#pragma region "Public Functions"

	UAnimNotifyState_WeaponTrail();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

#pragma endregion

protected:
#pragma region "Protected Variables"

	//왼손 무기 궤적 여부 (기본 오른손)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trail")
	bool bUseLeftWeapon = false;

#pragma endregion

#pragma region "Protected Functions"

#pragma endregion

private:
#pragma region "Private Variables"

#pragma endregion

#pragma region "Private Functions"

	AWeapon* FindTrailWeapon(const USkeletalMeshComponent* MeshComp) const;

#pragma endregion
};
