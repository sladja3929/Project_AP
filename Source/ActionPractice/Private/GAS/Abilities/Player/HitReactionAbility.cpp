#include "GAS/Abilities/Player/HitReactionAbility.h"
#include "Animation/AnimMontage.h"
#include "GAS/GameplayTagsSubsystem.h"
#include "GAS/Abilities/Player/WeaponAbilityStatics.h"
#include "GAS/Abilities/Player/BlockAbility.h"
#include "Items/WeaponDataAsset.h"
#include "AbilitySystemComponent.h"
#include "Characters/ActionPracticeCharacter.h"
#include "Characters/APMotionWarpingComponent.h"
#include "Abilities/GameplayAbilityTargetTypes.h"

#define ENABLE_DEBUG_LOG 0

#if ENABLE_DEBUG_LOG
	DEFINE_LOG_CATEGORY_STATIC(LogHitReactionAbility, Log, All);
#define DEBUG_LOG(Format, ...) UE_LOG(LogHitReactionAbility, Warning, Format, ##__VA_ARGS__)
#else
#define DEBUG_LOG(Format, ...)
#endif

UHitReactionAbility::UHitReactionAbility()
{
	//연속 피격시 재활성화
	bRetriggerInstancedAbility = true;
	
	//피격은 서버에서 시작
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerInitiated;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	StaminaCost = -1.0f; //스태미나 체크 안함
}

void UHitReactionAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);

	StateAbilityBlockingTag = UGameplayTagsSubsystem::GetStateAbilityBlockingTag();
	if (!StateAbilityBlockingTag.IsValid())
	{
		DEBUG_LOG(TEXT("StateAbilityBlockingTag is Invalid"));
	}

	StateGuardBrokenTag = UGameplayTagsSubsystem::GetStateGuardBrokenTag();
	if (!StateGuardBrokenTag.IsValid())
	{
		DEBUG_LOG(TEXT("StateGuardBrokenTag is Invalid"));
	}

	AbilityBlockTag = UGameplayTagsSubsystem::GetAbilityBlockTag();
	if (!AbilityBlockTag.IsValid())
	{
		DEBUG_LOG(TEXT("AbilityBlockTag is Invalid"));
	}

	StateStaminaRegenBlockedTag = UGameplayTagsSubsystem::GetStateStaminaRegenBlockedTag();
	if (!StateStaminaRegenBlockedTag.IsValid())
	{
		DEBUG_LOG(TEXT("StateStaminaRegenBlockedTag is Invalid"));
	}
}

void UHitReactionAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	bIsBlockReaction = false;
	bIsGuardBreakReaction = false;

	if (TriggerEventData)
	{
		const float PoiseValue = TriggerEventData->EventMagnitude;
		DEBUG_LOG(TEXT("HitReaction activated with Poise=%.1f"), PoiseValue);

		//가드 브레이크
		if (TriggerEventData->TargetTags.HasTag(StateGuardBrokenTag))
		{
			bIsGuardBreakReaction = true;
			DEBUG_LOG(TEXT("Guard Break Reaction detected"));
			//State.Blocking 태그 수동 추가하지 않음
			//BlockAbility가 캔슬되면서 자동 제거됨
		}
		
		//가드
		else if (TriggerEventData->TargetTags.HasTag(StateAbilityBlockingTag))
		{
			bIsBlockReaction = true;
			DEBUG_LOG(TEXT("Block Reaction detected"));

			//BlockReaction 동안 State.Blocking 태그 수동 추가
			if (StateAbilityBlockingTag.IsValid())
			{
				ActorInfo->AbilitySystemComponent->AddLooseGameplayTag(StateAbilityBlockingTag);
				DEBUG_LOG(TEXT("State.Blocking tag added for BlockReaction"));
			}

			//BlockAbility 캔슬로 빠진 리젠 차단 태그를 BlockReaction 동안 유지
			if (StateStaminaRegenBlockedTag.IsValid() && !bAddedStaminaRegenBlockedTag)
			{
				ActorInfo->AbilitySystemComponent->AddLooseGameplayTag(StateStaminaRegenBlockedTag);
				bAddedStaminaRegenBlockedTag = true;
				DEBUG_LOG(TEXT("State.StaminaRegenBlocked tag added for BlockReaction"));
			}
		}

		ReactionProcessor.SelectReactionLevel(PoiseValue);
	}

	if (!ConsumeStamina()) return;

	UpdateHitReactionWarpTarget(TriggerEventData);
	StartMontageWithEventsTask();
}

void UHitReactionAbility::UpdateHitReactionWarpTarget(const FGameplayEventData* TriggerEventData) const
{
	const ABaseCharacter* Character = Cast<ABaseCharacter>(GetAvatarActorFromActorInfo());
	UAPMotionWarpingComponent* MotionWarpingComponent = Character ? Character->GetMotionWarpingComponent() : nullptr;
	if (!MotionWarpingComponent) return;

	const FGameplayAbilityTargetData* LocationData = TriggerEventData ? TriggerEventData->TargetData.Get(0) : nullptr;

	if (LocationData && LocationData->HasOrigin() && LocationData->HasEndPoint())
	{
		//공격 지점을 바라보게 회전 → 리액션 몽타주의 뒤로 밀려나는 루트 모션이 공격 반대 방향이 됨
		const FVector ToHitOrigin = (LocationData->GetOrigin().GetLocation() - LocationData->GetEndPoint()).GetSafeNormal2D();

		if (!ToHitOrigin.IsNearlyZero())
		{
			MotionWarpingComponent->SetWarpTargetYaw(UAPMotionWarpingComponent::WarpTargetName_HitReaction, ToHitOrigin.Rotation().Yaw);
			DEBUG_LOG(TEXT("HitReaction warp target Yaw=%.1f"), ToHitOrigin.Rotation().Yaw);
			return;
		}
	}

	//방향 정보가 없으면 이전 피격의 타깃이 남지 않도록 제거
	MotionWarpingComponent->RemoveWarpTarget(UAPMotionWarpingComponent::WarpTargetName_HitReaction);
	DEBUG_LOG(TEXT("HitReaction warp target removed (no hit direction)"));
}

bool UHitReactionAbility::ConsumeStamina()
{
	if (!ApplyStaminaCost())
	{
		DEBUG_LOG(TEXT("No Stamina"));
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return false;
	}

	return true;
}

void UHitReactionAbility::OnTaskMontageCompleted()
{
	DEBUG_LOG(TEXT("Montage Task Completed"));
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UHitReactionAbility::OnTaskMontageInterrupted()
{
	DEBUG_LOG(TEXT("Montage Task Interrupted"));
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

UAnimMontage* UHitReactionAbility::SetMontageToPlayTask()
{
	const EReactionLevel Level = ReactionProcessor.GetReactionLevel();

	//가드 브레이크
	if (bIsGuardBreakReaction)
	{
		const FBlockActionData* BlockData = FWeaponAbilityStatics::GetBlockDataFromAbility(this);
		if (BlockData && !BlockData->GuardBreakMontage.IsNull())
		{
			DEBUG_LOG(TEXT("Playing GuardBreakMontage"));

			//프리로드 완료분은 .Get()으로 즉시 획득(사실상 no-op), 미완료 시에만 동기 폴백(의도적 결정론 안전망)
			UAnimMontage* Montage = BlockData->GuardBreakMontage.Get();

			if (!Montage)
			{
				DEBUG_LOG(TEXT("[AsyncPreload] HitReaction GuardBreakMontage not preloaded, sync fallback: %s"), *BlockData->GuardBreakMontage.ToString());
				Montage = BlockData->GuardBreakMontage.LoadSynchronous();
			}

			return Montage;
		}

		//GuardBreakMontage가 없으면 Heavy BlockReaction으로 폴백
		if (BlockData && !BlockData->BlockReactionHeavyMontage.IsNull())
		{
			DEBUG_LOG(TEXT("GuardBreakMontage not set, falling back to BlockReactionHeavy"));

			UAnimMontage* Montage = BlockData->BlockReactionHeavyMontage.Get();

			if (!Montage)
			{
				DEBUG_LOG(TEXT("[AsyncPreload] HitReaction BlockReactionHeavy(GuardBreak fallback) not preloaded, sync fallback: %s"), *BlockData->BlockReactionHeavyMontage.ToString());
				Montage = BlockData->BlockReactionHeavyMontage.LoadSynchronous();
			}

			return Montage;
		}
	}

	//일반 블록 리액션
	if (bIsBlockReaction)
	{
		const FBlockActionData* BlockData = FWeaponAbilityStatics::GetBlockDataFromAbility(this);
		if (BlockData)
		{
			//레벨별 소프트 포인터 선택 후 공용 .Get() + 동기 폴백 경로로 통일
			const TSoftObjectPtr<UAnimMontage>* SoftMontage = nullptr;

			switch (Level)
			{
				case EReactionLevel::Heavy:
					DEBUG_LOG(TEXT("Playing BlockReactionHeavy"));
					SoftMontage = &BlockData->BlockReactionHeavyMontage;
					break;
				case EReactionLevel::Middle:
					DEBUG_LOG(TEXT("Playing BlockReactionMiddle"));
					SoftMontage = &BlockData->BlockReactionMiddleMontage;
					break;
				case EReactionLevel::Light:
					DEBUG_LOG(TEXT("Playing BlockReactionLight"));
					SoftMontage = &BlockData->BlockReactionLightMontage;
					break;
				default:
					return nullptr;
			}

			//프리로드 완료분은 .Get()으로 즉시 획득(사실상 no-op), 미완료 시에만 동기 폴백(의도적 결정론 안전망)
			UAnimMontage* Montage = SoftMontage->Get();

			if (!Montage && !SoftMontage->IsNull())
			{
				DEBUG_LOG(TEXT("[AsyncPreload] HitReaction BlockReaction montage not preloaded, sync fallback: %s"), *SoftMontage->ToString());
				Montage = SoftMontage->LoadSynchronous();
			}

			return Montage;
		}
	}

	//일반 피격 리액션
	switch (Level)
	{
		case EReactionLevel::Heavy: return HitReactionHeavyMontage;
		case EReactionLevel::Middle: return HitReactionMiddleMontage;
		case EReactionLevel::Light: return HitReactionLightMontage;
		default: return nullptr;
	}
}

void UHitReactionAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	//BlockReaction 후처리에 필요한 값을 Super 호출 전에 미리 캡처
	bool bShouldReactivateBlock = false;
	FGameplayAbilitySpecHandle BlockAbilityHandle;

	//BlockReaction 동안 부여한 리젠 차단 태그 제거 (BlockAbility 재활성화 전에 정리)
	if (bAddedStaminaRegenBlockedTag)
	{
		ActorInfo->AbilitySystemComponent->RemoveLooseGameplayTag(StateStaminaRegenBlockedTag);
		bAddedStaminaRegenBlockedTag = false;
		DEBUG_LOG(TEXT("State.StaminaRegenBlocked tag removed after BlockReaction"));
	}

	//가드 + 가드 브레이크 시 방어 유지
	if (bIsBlockReaction || bIsGuardBreakReaction)
	{
		//State.Blocking 태그 제거
		if (StateAbilityBlockingTag.IsValid())
		{
			ActorInfo->AbilitySystemComponent->RemoveLooseGameplayTag(StateAbilityBlockingTag);
			DEBUG_LOG(TEXT("State.Blocking tag removed after BlockReaction"));
		}

		DEBUG_LOG(TEXT("bWasCancelled=%d"), bWasCancelled);

		//BlockAbility Spec 찾기
		for (FGameplayAbilitySpec& Spec : ActorInfo->AbilitySystemComponent->GetActivatableAbilities())
		{
			if (Spec.Ability && Spec.Ability->GetAssetTags().HasTag(AbilityBlockTag))
			{
				BlockAbilityHandle = Spec.Handle;
				break;
			}
		}

		if (BlockAbilityHandle.IsValid())
		{
			if (AActionPracticeCharacter* Character = Cast<AActionPracticeCharacter>(ActorInfo->AvatarActor.Get()))
			{
				bShouldReactivateBlock = Character->IsBlockInputPressed();
			}
			DEBUG_LOG(TEXT("bIsBlockInputPressed=%d (real-time check)"), bShouldReactivateBlock);
		}
	}

	//Super 먼저 호출 → HitReaction 태그/블로킹 태그 정리
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	//HitReaction이 완전히 종료된 후 BlockAbility 재활성화
	if (bShouldReactivateBlock)
	{
		DEBUG_LOG(TEXT("Block input still pressed, reactivating BlockAbility"));
		ActorInfo->AbilitySystemComponent->TryActivateAbility(BlockAbilityHandle);
	}
}