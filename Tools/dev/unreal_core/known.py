"""What the documentation does not tell but the check needs, from general knowledge of the engine."""

# How many arguments a function needs at least; its other parameters have defaults. {number of parameters: at least}
# when the overloads differ, or the types of the parameters that may be left out.
DEFAULTS = {
    "AActor::AddActorLocalOffset": 1, "AActor::AddActorLocalRotation": 1, "AActor::AddActorLocalTransform": 1,
    "AActor::AddActorWorldOffset": 1, "AActor::AddActorWorldRotation": 1, "AActor::AddActorWorldTransform": 1,
    "AActor::AttachToActor": 2, "AActor::AttachToComponent": 2, "AActor::Destroy": 0, "AActor::GetAttachedActors": 1,
    "AActor::GetOverlappingActors": 1, "AActor::SetActorLocation": 1, "AActor::SetActorLocationAndRotation": 2,
    "AActor::SetActorRotation": 1, "AActor::SetActorTransform": 1, "AActor::TeleportTo": 2,
    "ACharacter::Crouch": 0, "ACharacter::PlayAnimMontage": 1, "ACharacter::StopAnimMontage": 0, "ACharacter::UnCrouch": 0,
    "APawn::AddMovementInput": 1, "APawn::GetPendingMovementInputVector": 0,
    "APlayerController::ConsoleCommand": 1, "APlayerController::SetViewTargetWithBlend": 1,
    "FCollisionQueryParams::FCollisionQueryParams": {1: 1, 2: 1, 3: 1, 4: 2},
    "FTimerManager::SetTimer": ("float InFirstDelay", "bool InbLoop", "const FTimerManagerTimerParameters& InTimerParameters"),
    "UActorComponent::DestroyComponent": 0, "UActorComponent::SetActive": 1, "UActorComponent::Activate": 0,
    "UAudioComponent::FadeIn": 1, "UAudioComponent::FadeOut": 2, "UAudioComponent::Play": 0,
    "UEngine::AddOnScreenDebugMessage": 4,
    "UEnhancedInputComponent::BindAction": 4,
    "IEnhancedInputSubsystemInterface::AddMappingContext": 2, "IEnhancedInputSubsystemInterface::RemoveMappingContext": 1,
    "IEnhancedInputSubsystemInterface::ClearAllMappings": 0,
    "UEnhancedInputLocalPlayerSubsystem::AddMappingContext": 2, "UEnhancedInputLocalPlayerSubsystem::RemoveMappingContext": 1,
    "UGameplayStatics::ApplyDamage": 5, "UGameplayStatics::AsyncSaveGameToSlot": 3, "UGameplayStatics::AsyncLoadGameFromSlot": 3,
    "UGameplayStatics::GetPlayerCharacter": 2, "UGameplayStatics::GetPlayerController": 2, "UGameplayStatics::GetPlayerPawn": 2,
    "UGameplayStatics::OpenLevel": 2, "UGameplayStatics::PlaySound2D": 2, "UGameplayStatics::PlaySoundAtLocation": 3,
    "UGameplayStatics::SaveGameToSlot": 3, "UGameplayStatics::LoadGameFromSlot": 2, "UGameplayStatics::SetGamePaused": 2,
    "UGameplayStatics::SpawnEmitterAtLocation": 3, "UGameplayStatics::SpawnSoundAtLocation": 3, "UGameplayStatics::SpawnSound2D": 2,
    "UGameplayStatics::SpawnSoundAttached": 2,
    "UInstancedStaticMeshComponent::AddInstance": 1,
    "UKismetSystemLibrary::PrintString": 1, "UKismetSystemLibrary::QuitGame": 4,
    "UNiagaraFunctionLibrary::SpawnSystemAtLocation": 3, "UNiagaraFunctionLibrary::SpawnSystemAttached": 6,
    "UPrimitiveComponent::AddAngularImpulseInDegrees": 1, "UPrimitiveComponent::AddAngularImpulseInRadians": 1,
    "UPrimitiveComponent::AddForce": 1, "UPrimitiveComponent::AddForceAtLocation": 2, "UPrimitiveComponent::AddImpulse": 1,
    "UPrimitiveComponent::AddImpulseAtLocation": 2, "UPrimitiveComponent::AddTorqueInDegrees": 1,
    "UPrimitiveComponent::AddTorqueInRadians": 1, "UPrimitiveComponent::GetPhysicsAngularVelocityInDegrees": 0,
    "UPrimitiveComponent::GetPhysicsLinearVelocity": 0, "UPrimitiveComponent::SetPhysicsAngularVelocityInDegrees": 1,
    "UPrimitiveComponent::SetPhysicsLinearVelocity": 1, "UPrimitiveComponent::WakeRigidBody": 0,
    "UPrimitiveComponent::WakeAllRigidBodies": 0, "UPrimitiveComponent::SetCollisionProfileName": 1,
    "UPrimitiveComponent::CreateDynamicMaterialInstance": 1, "UPrimitiveComponent::GetBodyInstance": 0,
    "UPrimitiveComponent::SetMassOverrideInKg": 0,
    "USceneComponent::AddLocalOffset": 1, "USceneComponent::AddLocalRotation": 1, "USceneComponent::AddRelativeLocation": 1,
    "USceneComponent::AddRelativeRotation": 1, "USceneComponent::AddWorldOffset": 1, "USceneComponent::AddWorldRotation": 1,
    "USceneComponent::AttachToComponent": 2, "USceneComponent::SetHiddenInGame": 1, "USceneComponent::SetRelativeLocation": 1,
    "USceneComponent::SetRelativeLocationAndRotation": 2, "USceneComponent::SetRelativeRotation": 1,
    "USceneComponent::SetRelativeTransform": 1, "USceneComponent::SetupAttachment": 1, "USceneComponent::SetVisibility": 1,
    "USceneComponent::SetWorldLocation": 1, "USceneComponent::SetWorldLocationAndRotation": 2,
    "USceneComponent::SetWorldRotation": 1, "USceneComponent::SetWorldTransform": 1,
    "USkeletalMeshComponent::SetSkeletalMesh": 1, "USkinnedMeshComponent::SetSkinnedAssetAndUpdate": 1,
    "UUserWidget::AddToViewport": 0, "UUserWidget::PlayAnimation": 1, "UUserWidget::AddToPlayerScreen": 0,
    "UWorld::LineTraceMultiByChannel": 4, "UWorld::LineTraceMultiByObjectType": 4, "UWorld::LineTraceSingleByChannel": 4,
    "UWorld::LineTraceSingleByObjectType": 4, "UWorld::LineTraceTestByChannel": 3, "UWorld::OverlapMultiByChannel": 5,
    "UWorld::OverlapMultiByObjectType": 5, "UWorld::SweepMultiByChannel": 6, "UWorld::SweepSingleByChannel": 6,
    "UWorld::LineTraceSingleByProfile": 4,
    "UWorld::SpawnActor": ("const FActorSpawnParameters& SpawnParameters", "FVector const* Location", "FRotator const* Rotation"),
    "UWorld::SpawnActorDeferred": 2,
    "CreateWidget": 1, "DrawDebugBox": 4, "DrawDebugDirectionalArrow": 5, "DrawDebugLine": 4, "DrawDebugPoint": 4,
    "DrawDebugSphere": 5, "DrawDebugString": 3, "FlushPersistentDebugLines": 1,
}

# Parameters of dynamic delegates (the pages name the types, not their parameters).
PRIMITIVE_HIT = "UPrimitiveComponent*, AActor*, UPrimitiveComponent*"
DELEGATES = {
    "FComponentBeginOverlapSignature": PRIMITIVE_HIT + ", int32, bool, const FHitResult&",
    "FComponentEndOverlapSignature": PRIMITIVE_HIT + ", int32",
    "FComponentHitSignature": PRIMITIVE_HIT + ", FVector, const FHitResult&",
    "FComponentWakeSignature": "UPrimitiveComponent*, FName",
    "FComponentSleepSignature": "UPrimitiveComponent*, FName",
    "FComponentBeginCursorOverSignature": "UPrimitiveComponent*",
    "FComponentEndCursorOverSignature": "UPrimitiveComponent*",
    "FComponentOnClickedSignature": "UPrimitiveComponent*, FKey",
    "FComponentOnReleasedSignature": "UPrimitiveComponent*, FKey",
    "FActorBeginOverlapSignature": "AActor*, AActor*",
    "FActorEndOverlapSignature": "AActor*, AActor*",
    "FActorHitSignature": "AActor*, AActor*, FVector, const FHitResult&",
    "FTakeAnyDamageSignature": "AActor*, float, const UDamageType*, AController*, AActor*",
    "FActorDestroyedSignature": "AActor*",
    "FActorEndPlaySignature": "AActor*, EEndPlayReason::Type",
    "FTimerDynamicDelegate": "",
    "FOnAudioFinished": "",
    "FOnMontageEndedMCDelegate": "UAnimMontage*, bool",
    "FOnMontageStartedMCDelegate": "UAnimMontage*",
    "FMovementModeChangedSignature": "ACharacter*, EMovementMode, uint8",
    "FLandedSignature": "const FHitResult&",
    "FCharacterReachedApexSignature": "",
    "FCharacterMovementUpdatedSignature": "float, FVector, FVector",
    "FOnTimelineFloat": "float",
    "FOnTimelineEvent": "",
    "FOnTimelineVector": "FVector",
    "FOnTimelineLinearColor": "FLinearColor",
    "FOnPossessedPawnChanged": "APawn*, APawn*",
    "FOnSystemFinished": "UParticleSystemComponent*",
    "FConstraintBrokenSignature": "int32",
    "FOnNiagaraSystemFinished": "UNiagaraComponent*",
    "FOnButtonClickedEvent": "",
    "FOnButtonPressedEvent": "",
    "FOnButtonReleasedEvent": "",
    "FOnButtonHoverEvent": "",
    "FOnCheckBoxComponentStateChanged": "bool",
    "FOnFloatValueChangedEvent": "float",
    "FOnEditableTextBoxChangedEvent": "const FText&",
    "FOnEditableTextBoxCommittedEvent": "const FText&, ETextCommit::Type",
    "FWidgetAnimationDynamicEvent": "",
    "FOnChaosBreakEvent": "const FChaosBreakEvent&",
    "FOnChaosPhysicsCollision": "const FChaosPhysicsCollisionInfo&",
}

# Those of them that hold one function; the others hold many.
SINGLE_DELEGATES = {"FTimerDynamicDelegate", "FOnTimelineFloat", "FOnTimelineEvent", "FOnTimelineVector", "FOnTimelineLinearColor",
                    "FWidgetAnimationDynamicEvent"}

# Members that exist but have no line in the documentation: C++ lines with their access, by class.
ADDITIONS = {
    "AActor": [("protected", "TObjectPtr<USceneComponent> RootComponent;")],
}

# Members that exist in the editor only: a packaged game does not compile with them outside of #if WITH_EDITOR.
EDITOR_ONLY = {"PostEditChangeProperty", "PostEditChangeChainProperty", "PostEditMove", "PostEditUndo", "PostEditImport", "PreEditChange",
               "CanEditChange", "SetActorLabel", "GetActorLabel", "SetFolderPath", "GetFolderPath", "CheckForErrors", "GetMetaData",
               "SetIsTemporarilyHiddenInEditor", "IsTemporarilyHiddenInEditor"}

# Default arguments of class templates.
TEMPLATES = {
    "TJsonReader": "template<class CharType = TCHAR>",
    "TJsonReaderFactory": "template<class CharType = TCHAR>",
    "TJsonWriter": "template<class CharType = TCHAR, class PrintPolicy = TPrettyJsonPrintPolicy<CharType>>",
    "TJsonWriterFactory": "template<class CharType = TCHAR, class PrintPolicy = TPrettyJsonPrintPolicy<CharType>>",
}

# The values of enums whose names the pages have lost.
ENUMS = {
    "EInputActionValueType": ["Boolean", "Axis1D", "Axis2D", "Axis3D"],
}

# Enums whose enumerators need no EName:: although their names do not show it, and the other way round.
PLAIN_ENUMS = {"EObjectFlags", "EPropertyFlags", "EFunctionFlags", "EPixelFormat"}
SCOPED_ENUMS = set()

# Headers that no class of the same name leads to: one documented name that stands in them.
HEADERS = {
    "Engine/EngineTypes.h": "ECollisionChannel",
    "Engine/EngineBaseTypes.h": "FTickFunction",
    "Engine/OverlapResult.h": "FOverlapResult",
    "CollisionQueryParams.h": "FCollisionQueryParams",
    "CollisionShape.h": "FCollisionShape",
    "DrawDebugHelpers.h": "DrawDebugLine",
    "EnhancedInputSubsystems.h": "UEnhancedInputLocalPlayerSubsystem",
    "InputCoreTypes.h": "EKeys",
    "WorldCollision.h": "FOverlapDatum",
    "Dom/JsonObject.h": "FJsonObject",
    "Serialization/JsonReader.h": "TJsonReader",
    "Serialization/JsonWriter.h": "TJsonWriter",
    "Serialization/JsonSerializer.h": "FJsonSerializer",
    "Policies/PrettyJsonPrintPolicy.h": "TPrettyJsonPrintPolicy",
    "Policies/CondensedJsonPrintPolicy.h": "TCondensedJsonPrintPolicy",
    "ShaderCompiler.h": "GShaderCompilingManager",
}

# Where to look for the header or the type that the listed modules do not have, the likely ones first.
MODULES = """Core CoreUObject Engine InputCore EnhancedInput ApplicationCore Json JsonUtilities PhysicsCore Chaos UMG Slate SlateCore
Niagara NiagaraCore MetasoundEngine MetasoundFrontend AudioMixer AudioExtensions SignalProcessing AIModule NavigationSystem GameplayTags
GameplayTasks GameplayAbilities DeveloperSettings EngineSettings NetCore RenderCore RHI RHICore Renderer Landscape Foliage
GeometryCollectionEngine FieldSystemEngine ChaosVehicles ChaosVehiclesCore ChaosSolverEngine CinematicCamera LevelSequence MovieScene
MovieSceneTracks MediaAssets AssetRegistry AnimGraphRuntime AnimationCore Projects HTTP Sockets Networking OnlineSubsystem
OnlineSubsystemUtils MeshDescription StaticMeshDescription ProceduralMeshComponent GeometryFramework GeometryCore GeometryScriptingCore
ImageCore ImageWrapper TraceLog TypedElementFramework TypedElementRuntime PropertyPath CommonUI CommonInput ModelViewViewModel PCG
MassEntity MassCommon MassSpawner MassMovement MassActors StateTreeModule SmartObjectsModule ControlRig MotionWarping PoseSearch Water
AudioCapture AudioLinkEngine StructUtils Voice UnrealEd EditorSubsystem EditorFramework LevelEditor ContentBrowser AssetTools MaterialEditor
MaterialUtilities MeshUtilities ToolMenus PropertyEditor BlueprintGraph Kismet EditorStyle EditorWidgets EditorScriptingUtilities
PythonScriptPlugin SourceControl TargetPlatform DesktopPlatform WorldPartitionEditor AutomationController FunctionalTesting""".split()
