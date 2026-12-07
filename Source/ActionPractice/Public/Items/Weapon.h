#pragma once

#include "Public/Items/WeaponEnums.h"
#include "Public/Items/AttackData.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "UObject/ObjectKey.h"
#include "Weapon.generated.h"

struct FOnAttributeChangeData;
class UCapsuleOverlapComponent;
class AActionPracticeCharacter;
class UWeaponDataAsset;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UPrimitiveComponent;
class UWeaponAttackComponent;
class UNiagaraComponent;
struct FGameplayTag;
struct FBlockActionData;
struct FTaggedAttackData;

UCLASS()
class AWeapon : public AActor
{
	GENERATED_BODY()

public:
#pragma region "Public Variables"

	//HitDetection에 WeaponTraceComponent를 사용할지, CapsuleOverlapComponent를 사용할지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bIsTraceDetectionOrNot = true;
	
#pragma endregion

#pragma region "Public Functions"
	AWeapon();
	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	// ===== Getter =====
	FORCEINLINE FString GetWeaponName() const {return WeaponName;}
	EWeaponEnums GetWeaponType() const;

	FORCEINLINE AActionPracticeCharacter* GetOwnerCharacter() const {return OwnerCharacter;}
	
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Weapon")
	const UWeaponDataAsset* GetWeaponData() const { return WeaponData.Get(); }
	
	const FBlockActionData* GetWeaponBlockData() const;
	const FTaggedAttackData* GetWeaponAttackDataByTag(const FGameplayTagContainer& AttackTags) const;
	
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Weapon")
	TScriptInterface<IHitDetectionInterface> GetHitDetectionComponent() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Weapon")
	FORCEINLINE float GetCalculatedDamage() const {return CalculatedDamage;}
	// ==================

	void CalculateCalculatedDamage();

	//one-handed grip 장착: CharacterMesh의 HandSocketName에 붙인 뒤 grip_oh_socket 기준으로 정렬
	void AttachToCharacterHandByGripSocket(USkeletalMeshComponent* CharacterMesh, const FName HandSocketName);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	virtual void EquipWeapon();

	//===== Trail =====
	//WeaponData->TrailEffect를 날 중점에 붙여 재생 (로컬 연출 전용, 데디케이티드 서버에서는 무시)
	//TrailKey: 구간을 연 주체(노티파이가 속한 애니메이션). 몽타주 블렌드로 구간이 겹쳐도 각자 자기 궤적만 끔
	//한계: 같은 몽타주가 끝나자마자 재시작되면 이전 인스턴스의 늦은 EndTrail이 새 궤적을 일찍 끌 수 있음 (연출만 짧아짐)
	void BeginTrail(const UObject* TrailKey);

	//새 파티클 생성을 멈추고 휘두른 궤적 전체를 한꺼번에 페이드
	void EndTrail(const UObject* TrailKey);

	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	//===== Replication =====
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#pragma endregion

protected:
#pragma region "Protected Variables"
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UWeaponAttackComponent> AttackTraceComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCapsuleOverlapComponent> OverlapComponent;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon Stats")
	FString WeaponName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Stats")
	TObjectPtr<UWeaponDataAsset> WeaponData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Stats", Replicated)
	float CalculatedDamage;

	//플레이어 근력/기량 Attribute가 바뀔 때
	FDelegateHandle PlayerStrengthChangedHandle;
	FDelegateHandle PlayerDexterityChangedHandle;

	//WeaponHit 델리게이트 핸들
	FDelegateHandle AttackTraceHitHandle;
	FDelegateHandle OverlapHitHandle;
	
#pragma endregion

#pragma region "Protected Functions"

	UFUNCTION()
	void HandleWeaponHit(AActor* HitActor, const FHitResult& HitResult, FFinalAttackData FinalAttackData);

	void OnStrengthChanged(const FOnAttributeChangeData& Data);
	void OnDexterityChanged(const FOnAttributeChangeData& Data);

#pragma endregion

private:
#pragma region "Private Variables"

	//WeaponMesh의 one-handed grip 소켓 이름
	static const FName GripSocketName;

	UPROPERTY()
	TObjectPtr<AActionPracticeCharacter> OwnerCharacter;

	//Niagara 유저 파라미터 이름 (리본 폭 = 날 길이, 페이드 시작 신호 0/1)
	static const FName TrailWidthParamName;
	static const FName TrailFadingParamName;

	//재생 중인 궤적 (키: BeginTrail의 TrailKey)
	TMap<TObjectKey<UObject>, TWeakObjectPtr<UNiagaraComponent>> ActiveTrails;

	//궤적 기준 소켓 (BeginTrail 시점에 WeaponData에서 해석)
	FName TrailBaseSocketName = NAME_None;
	FName TrailTipSocketName = NAME_None;

#pragma endregion

#pragma region "Private Functions"

	void BindDelegates();
	void UnbindDelegates();

	//WeaponData의 궤적 소켓 그룹에서 날 뿌리·끝 소켓을 찾아 캐싱, 실패 시 false
	bool ResolveTrailSockets();

	void StopAllTrails();

	//스폰 중지 + 궤적 전체 페이드 시작
	void FadeOutTrail(UNiagaraComponent* TrailComponent);

#pragma endregion
};