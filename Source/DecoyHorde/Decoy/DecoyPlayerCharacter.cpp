// Decoy: Horde Protocol

#include "DecoyPlayerCharacter.h"
#include "DecoyGun.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "Engine/World.h"

ADecoyPlayerCharacter::ADecoyPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Move->SetCrouchedHalfHeight(60.0f);
}

void ADecoyPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
	FirstPersonMeshBaseZ = GetFirstPersonMesh()->GetRelativeLocation().Z;

	// wait one tick so the controller has bound the ammo HUD before the weapon reports its ammo
	GetWorldTimerManager().SetTimerForNextTick(this, &ADecoyPlayerCharacter::GiveStartingWeapon);
}

void ADecoyPlayerCharacter::GiveStartingWeapon()
{
	if (StartingWeaponClass && !IsDead())
	{
		AddWeaponClass(StartingWeaponClass);
	}
}

void ADecoyPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	GetCharacterMovement()->MaxWalkSpeed = IsSprinting() ? SprintSpeed : WalkSpeed;

	// the body mesh stays on the floor when the capsule shrinks, so lower the view separately
	const float TargetDrop = IsCrouched() ? CrouchViewDrop : 0.0f;
	if (!FMath::IsNearlyEqual(CurrentViewDrop, TargetDrop, 0.05f))
	{
		CurrentViewDrop = FMath::FInterpTo(CurrentViewDrop, TargetDrop, DeltaSeconds, 12.0f);
		FVector MeshLocation = GetFirstPersonMesh()->GetRelativeLocation();
		MeshLocation.Z = FirstPersonMeshBaseZ - CurrentViewDrop;
		GetFirstPersonMesh()->SetRelativeLocation(MeshLocation);
	}
}

void ADecoyPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &ADecoyPlayerCharacter::DoSprintStart);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &ADecoyPlayerCharacter::DoSprintEnd);
	PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &ADecoyPlayerCharacter::DoCrouchToggle);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ADecoyPlayerCharacter::DoReload);
}

bool ADecoyPlayerCharacter::IsSprinting() const
{
	// sprint only while moving mostly forward and standing
	return bWantsToSprint && !IsCrouched()
		&& (GetLastMovementInputVector().GetSafeNormal() | GetActorForwardVector()) > 0.5f;
}

void ADecoyPlayerCharacter::DoSprintStart()
{
	bWantsToSprint = true;
	UnCrouch();
}

void ADecoyPlayerCharacter::DoSprintEnd()
{
	bWantsToSprint = false;
}

void ADecoyPlayerCharacter::DoCrouchToggle()
{
	if (IsDead())
	{
		return;
	}

	if (IsCrouched())
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void ADecoyPlayerCharacter::DoReload()
{
	if (ADecoyGun* Gun = Cast<ADecoyGun>(CurrentWeapon))
	{
		Gun->Reload();
	}
}

AShooterWeapon* ADecoyPlayerCharacter::GetCurrentWeapon() const
{
	return CurrentWeapon;
}
