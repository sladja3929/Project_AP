#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "AttackData.generated.h"

class UAnimMontage;

UENUM(BlueprintType)
enum class EAttackDamageType : uint8
{
	None UMETA(DisplayName = "None"),
	Slash UMETA(DisplayName = "Slash"),
	Strike UMETA(DisplayName = "Strike"),
	Pierce UMETA(DisplayName = "Pierce")
};

//DA 레벨 공격 유형 분류 (에디터 조건부 필드 노출용)
UENUM(BlueprintType)
enum class EComboAttackType : uint8
{
	Normal UMETA(DisplayName = "Normal"),
	Charge UMETA(DisplayName = "Charge"),
	Lunge  UMETA(DisplayName = "Lunge"),
	Projectile UMETA(DisplayName = "Projectile"),
};

//개별 공격에서 사용할 소켓 설정 (소켓 이름 + Radius)
USTRUCT(BlueprintType)
struct FAttackSocketConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Socket", meta = (GetOptions = "GetSocketGroupNames"))
	FName SocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Socket")
	float TraceRadius = 10.0f;

	//HitDetectionBurst 노티파이 시점에 이 소켓 그룹 위치에서 한 번 판정할 반경 (0이면 사용 안 함)
	//예: 발이 땅에 닿는 순간 주변 충격 범위. 소켓 경로 판정과 같은 공격으로 취급되어 이미 맞은 대상은 다시 맞지 않음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Socket", meta = (ClampMin = "0.0"))
	float BurstRadius = 0.0f;
};

//개별 공격 데이터
USTRUCT(BlueprintType)
struct FAttackStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	EAttackDamageType DamageType = EAttackDamageType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TArray<FAttackSocketConfig> UsingSocketConfigs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float DamageMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float PoiseDamage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float StaminaCost = 10.0f;

	//패리 불가 공격 여부
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	bool bUnparriable = false;
	//필요에 따라 경직도, 사운드, 파티클 이펙트 등의 데이터를 여기에 추가
};

//하나의 콤보 단위 (몽타주 - 데이터 - 보조몽타주를 하나로 묶음)
USTRUCT(BlueprintType)
struct FComboAttackUnit
{
	GENERATED_BODY()

	//메인 공격 몽타주
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (AssetBundles = "Combat"))
	TSoftObjectPtr<UAnimMontage> AttackMontage;

	//이 콤보의 공격 데이터
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	FAttackStats AttackData;

	//보조 몽타주 (차지 액션 등, 필요한 경우만 사용)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (AssetBundles = "Combat"))
	TSoftObjectPtr<UAnimMontage> SubAttackMontage;
};

USTRUCT(BlueprintType)
struct FFinalAttackData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	EAttackDamageType DamageType = EAttackDamageType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float FinalDamage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	float PoiseDamage = 10.0f;

	//패리 불가 공격 여부
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	bool bUnparriable = false;

	//공격이 들어온 기준점 (피격 리액션이 이 지점 반대 방향으로 밀려나도록 회전, 피격 시 AttributeSet이 채움)
	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	FVector HitOrigin = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	bool bHasHitOrigin = false;
};

//Hit Detection 소켓 정보
USTRUCT(BlueprintType)
struct FHitSocketInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Socket")
	FName HitSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Socket")
	int32 HitSocketCount = 2;
};