#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "ActionPracticePlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class AActionPracticeCharacter;
class ABonfire;
class UMasterHUDWidget;
class UAbilitySystemComponent;
class ABossCharacter;
class UBaseItemDataAsset;

/**
 *  PlayerController for ActionPractice
 *  Manages input mappings and input bindings
 */
UCLASS(abstract)
class AActionPracticePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
#pragma region "Public Functions"

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void AcknowledgePossession(APawn* P) override;
	virtual void OnRep_Pawn() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	FORCEINLINE UInputAction* GetIA_Move() const { return IA_Move; }
	FORCEINLINE UInputAction* GetIA_Block() const { return IA_Block; }

	void SetLastActivatedBonfire(ABonfire* NewBonfire);
	FORCEINLINE ABonfire* GetLastActivatedBonfire() const { return LastActivatedBonfire.Get(); }

	//보스 캐릭터에서 호출 — 로컬 HUD에 보스 HP바 표시/숨김
	void ShowBossHealth(ABossCharacter* Boss);
	void HideBossHealth();

	//아이템 획득 알림을 소유 클라이언트에 전달 — 서버에서 호출
	UFUNCTION(Client, Reliable)
	void Client_NotifyItemAcquired(UBaseItemDataAsset* InItemDA, int32 InCount);

#pragma endregion

protected:
#pragma region "Protected Variables"

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category ="Input", meta = (AllowPrivateAccess = "true"))
	TArray<UInputMappingContext*> DefaultMappingContexts;

	// ====== Input Actions ======
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Jump = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Move = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Look = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_LockOn = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Interact = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Sprint = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Crouch = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Roll = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Attack = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Block = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_CycleRightWeapon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_CycleLeftWeapon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_ChargeAttack = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_UseItem = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UInputAction> IA_SpecialAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_CycleQuickSlot = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	TObjectPtr<UInputAction> IA_Pause = nullptr;

	// ===== UI =====
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UMasterHUDWidget> MasterHUDWidgetClass = nullptr;

	UPROPERTY()
	TObjectPtr<UMasterHUDWidget> MasterHUDWidget = nullptr;

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> CachedDeathUIASC = nullptr;

	FGameplayTag StateDeadTag;
	FDelegateHandle DeadTagChangedHandle;

	//BindPlayerHUDData 지연 호출용 — 동일 핸들 재사용으로 중복 방지
	FTimerHandle BindHUDTimerHandle;

	//AcknowledgePossession+OnRep_Pawn 타이밍 경쟁으로 인한 중복 바인딩 방지
	bool bHUDDataBound = false;

	// ===== Interaction Prompt Dimming =====
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> CachedRecoveringUIASC = nullptr;

	FGameplayTag StateRecoveringLocalTag;
	FDelegateHandle RecoveringTagChangedHandle;

	//프롬프트 표시 상태 추적
	bool bIsInteractionPromptVisible = false;

#pragma endregion

#pragma region "Protected Functions"

	/** Input mapping context + action binding setup */
	virtual void SetupInputComponent() override;

	//휴식 중 아날로그 축을 제외한 아무 키 입력 시 일어서기 이벤트 전송 (일시정지 키 제외), 이후 기본 입력 처리
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

	// ===== Input Handlers =====
	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleToggleLockOn();
	
	//마우스 휠 스크롤 (Axis1D): 양수=위, 음수=아래
	void HandleCycleQuickSlot(const FInputActionValue& Value);
	
	//Shift+휠: 양수=RightWeapon, 음수=LeftWeapon
	void HandleCycleWeapon(const FInputActionValue& Value);
	void HandleGASInputPressed(const UInputAction* InputAction);
	void HandleGASInputReleased(const UInputAction* InputAction);

	void UpdateLockOnCamera();
	void OnInteractInput();

	// ===== Bonfire =====
	//게임 시작 시 LastActivatedBonfire가 없으면 맵에서 기본 Bonfire를 탐색해 설정
	void InitializeDefaultBonfire();

	// ===== UI =====
	void InitializeMasterHUD();
	void BindPlayerHUDData();

	void BindDeathStateTagEvent();
	void UnbindDeathStateTagEvent();
	void RefreshDeathScreenVisibilityFromASC();
	void HandleDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount);

	//InteractionComponent 델리게이트 바인딩/해제
	void BindInteractionPromptEvent();
	void UnbindInteractionPromptEvent();

	//OnInteractableChanged 콜백
	UFUNCTION()
	void OnInteractableChanged(AActor* NewInteractable);

	// ===== Recovering Tag → Interaction Prompt Dimming =====
	void BindRecoveringTagEvent();
	void UnbindRecoveringTagEvent();
	void HandleRecoveringTagChanged(const FGameplayTag CallbackTag, int32 NewCount);

	// ===== Pause Menu =====
	void OnPauseInput();

	//일시정지 메뉴의 계속하기 버튼 — ESC 토글과 같은 경로로 닫고 입력 모드 복원
	void HandlePauseMenuResumeRequested();

	//메뉴 표시 상태에 맞춰 커서·입력 모드 적용
	void ApplyPauseMenuInputMode();

	// ===== Debug =====
	//"6" 키: 보스룸(ABossArena)에 가장 가까운 Bonfire로 이동 (Shipping 빌드에서는 바인딩·동작 안 함)
	void OnDebugTeleportToBossBonfire();

	//이동은 서버 권한으로 처리 (CMC 위치 보정 방지)
	UFUNCTION(Server, Reliable)
	void Server_DebugTeleportToBossBonfire();

	//"7" 키: 플레이어 무한 HP 토글 (Shipping 빌드에서는 바인딩·동작 안 함)
	void OnDebugToggleInfiniteHealth();

	//HP 감소 차단은 서버 어트리뷰트 셋에서 처리 — 현재 폰의 플래그를 반전해 리스폰·폰 교체 후에도 상태가 어긋나지 않게
	UFUNCTION(Server, Reliable)
	void Server_DebugToggleInfiniteHealth();

	//서버에서 확정된 무한 HP 상태를 소유 클라이언트 화면에 표시
	UFUNCTION(Client, Reliable)
	void Client_DebugNotifyInfiniteHealth(bool bEnabled);

	//"8" 키: 촬영용 전체 UI 숨김 토글 — 엔진 Slate.GameLayer.AllCanvasesVisible CVar 사용 (Shipping·Test 빌드에는 CVar 없음)
	void OnDebugToggleAllUI();

	//PIE 간 CVar 값이 유지되므로 종료 시 UI 표시 복원
	void RestoreDebugHiddenUI();

#pragma endregion

private:
#pragma region "Private Variables"

	UPROPERTY()
	TObjectPtr<AActionPracticeCharacter> CachedCharacter = nullptr;

	TWeakObjectPtr<ABonfire> LastActivatedBonfire = nullptr;

	bool bIsSprintPressed = false;

	//디버그 UI 숨김 로컬 상태 (무한 HP 상태는 서버 어트리뷰트 셋이 보유)
	bool bDebugUIHidden = false;
#pragma endregion

#pragma region "Private Functions"

	// ===== Rest =====
	bool IsResting() const;
	bool IsPauseKey(const FKey& Key) const;

	//RestAbility의 종료 대기(Ability.Rest 이벤트) 트리거
	void SendExitRestEvent();

	// ===== GAS Input Binding Wrappers =====
	void OnJumpPressed()          { HandleGASInputPressed(IA_Jump); }
	void OnSprintPressed();		//Triggered이지만 입력을 시작 시 한 번만 받도록
	void OnSprintReleased();     
	void OnCrouchPressed()        { HandleGASInputPressed(IA_Crouch); }
	void OnRollPressed()          { HandleGASInputPressed(IA_Roll); }
	void OnAttackPressed()        { HandleGASInputPressed(IA_Attack); }
	void OnBlockPressed()         { HandleGASInputPressed(IA_Block); }
	void OnBlockReleased()        { HandleGASInputReleased(IA_Block); }
	void OnChargeAttackPressed()  { HandleGASInputPressed(IA_ChargeAttack); }
	void OnChargeAttackReleased()    { HandleGASInputReleased(IA_ChargeAttack); }
	void OnUseItemPressed()          { HandleGASInputPressed(IA_UseItem); }
	void OnSpecialActionPressed()    { HandleGASInputPressed(IA_SpecialAction); }

#pragma endregion
};
