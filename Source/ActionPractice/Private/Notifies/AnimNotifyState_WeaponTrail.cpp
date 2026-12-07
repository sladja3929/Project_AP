#include "Notifies/AnimNotifyState_WeaponTrail.h"
#include "Components/SkeletalMeshComponent.h"
#include "Characters/ActionPracticeCharacter.h"
#include "Items/Weapon.h"

#define ENABLE_DEBUG_LOG 0

#if ENABLE_DEBUG_LOG
	DEFINE_LOG_CATEGORY_STATIC(LogAnimNotifyState_WeaponTrail, Log, All);
#define DEBUG_LOG(Format, ...) UE_LOG(LogAnimNotifyState_WeaponTrail, Warning, Format, ##__VA_ARGS__)
#else
#define DEBUG_LOG(Format, ...)
#endif

UAnimNotifyState_WeaponTrail::UAnimNotifyState_WeaponTrail()
{
#if WITH_EDITOR
	NotifyColor = FColor(120, 200, 255);
#endif
}

void UAnimNotifyState_WeaponTrail::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (AWeapon* Weapon = FindTrailWeapon(MeshComp))
	{
		DEBUG_LOG(TEXT("WeaponTrail Begin: Anim=%s Weapon=%s"), *GetNameSafe(Animation), *GetNameSafe(Weapon));
		Weapon->BeginTrail(Animation);
	}
}

void UAnimNotifyState_WeaponTrail::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (AWeapon* Weapon = FindTrailWeapon(MeshComp))
	{
		DEBUG_LOG(TEXT("WeaponTrail End: Anim=%s Weapon=%s"), *GetNameSafe(Animation), *GetNameSafe(Weapon));
		Weapon->EndTrail(Animation);
	}
}

AWeapon* UAnimNotifyState_WeaponTrail::FindTrailWeapon(const USkeletalMeshComponent* MeshComp) const
{
	if (!MeshComp || MeshComp->IsNetMode(NM_DedicatedServer))
	{
		return nullptr;
	}

	const AActionPracticeCharacter* Character = Cast<AActionPracticeCharacter>(MeshComp->GetOwner());

	if (!Character)
	{
		return nullptr;
	}

	return bUseLeftWeapon ? Character->GetLeftWeapon() : Character->GetRightWeapon();
}
