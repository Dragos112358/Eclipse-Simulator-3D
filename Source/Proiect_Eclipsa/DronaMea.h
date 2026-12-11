#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Blueprint/UserWidget.h"
#include "EclipseWidget.h"
#include "EclipseBrowserWidget.h"
#include "DronaMea.generated.h"

class UTouchInterface;

UCLASS()
class PROIECT_ECLIPSA_API ADronaMea : public APawn
{
    GENERATED_BODY()

public:
    ADronaMea();

    static bool bUseMultiplayer;
    static int32 GetMultiplayerPortBase();

    float CurrentFogIntensity = 0.0f; // intensitate subunitara, ca si pentru ploaie si ninsoare

protected:
    virtual void BeginPlay() override;
    void TeleportToMoonSurface();
    class AExponentialHeightFog* FogActorRef;

public:
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
    FProcHandle PythonServerHandle;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // Parti drona
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    class UStaticMeshComponent* DroneMesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    class UStaticMeshComponent* PropellerFL;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    class UStaticMeshComponent* PropellerFR;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    class UStaticMeshComponent* PropellerBL;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    class UStaticMeshComponent* PropellerBR;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    class USpringArmComponent* SpringArm;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    class UCameraComponent* Camera;
    float AirDrag;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FlightPhysics")
    FVector CurrentVelocity;
    FVector InputDirection;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FlightPhysics")
    float Acceleration;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FlightPhysics")
    float MaxSpeed;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MapMode")
    USpringArmComponent* MapSpringArm;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MapMode")
    UCameraComponent* MapCamera;
    bool bMapModeActive;

    UPROPERTY()
    UMainMenuWidget* MainMenuWidget;

    // Functii pentru deplasare si rotatie
    void MoveForward(float Val);
    void MoveRight(float Val);
    void MoveUp(float Val);
    void Turn(float Val);
    void LookUp(float Val);
    void AdjustSpeed(float Val);
    void HandleEclipseInput();
    UFUNCTION()
    void ToggleHelpMenu();
    void ToggleMap();
    void MapZoom(float Val);
    void TeleportClick();
    void UpdateEclipseWidgetText(FString NewText);

    UPROPERTY()
    UEclipseWidget* EclipseInfoWidget;
    bool bSearchingForGround = false;
    float SearchTimeout = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Optics")
    FString TrackingTarget = "Libera (Niciunul)";
    UPROPERTY()
    AActor* SunActorRef;
    UPROPERTY()
    AActor* MoonActorRef;
    void UpdateAutoTracking(float DeltaTime);

    // Meniul overlays si telemetrie
    bool bShowAzimuthGrid = false;
    bool bShowEquatorialGrid = false;
    bool bShowPlanets = false;
    bool bShowAstroText = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setari Control")
    float SensibilitateMouse = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Setari Control")
    bool bInvertMouseY = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vreme")
    class UNiagaraComponent* RainComponent;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vreme")
    class UNiagaraComponent* SnowComponent;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MapCapture")
    class USceneCaptureComponent2D* MapCaptureComponent;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MapCapture")
    class UTextureRenderTarget2D* MapRenderTarget;
    UFUNCTION()
    void Export2DMapToDisk();

    UPROPERTY()
    bool bShowEclipsePath = false;
    TArray<FVector> EclipsePathCentral;
    TArray<FVector> EclipsePathNorth;
    TArray<FVector> EclipsePathSouth;
    void GenerateTestEclipsePath();
    void DrawEclipsePathOnGlobe();

    const float RebuildInterval = 1.0f / 30.0f;
    float TimeSinceLastOriginRebase = 0.0f;
    bool bIsDraggingMap = false;
    bool bHasMovedDuringDrag = false;
    FVector2D LastMousePosition;
    FVector2D StartClickPosition;
    UPROPERTY(EditAnywhere, Category = "Map Controls")
    float MapDragSensitivity = 0.005f;
    void StartMapDrag();
    void StopMapDrag();
    void MoveMap(float ForwardVal, float RightVal);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minimap")
    class USpringArmComponent* MinimapSpringArm;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minimap")
    class USceneCaptureComponent2D* MinimapCapture;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minimap")
    class UTextureRenderTarget2D* MinimapRenderTarget;

    // Valori pentru cele patru butoane de sus din HUD
    float LastMapToggleTime = 0.0f;
    float LastXavToggleTime = 0.0f;
    float LastCloudToggleTime = 0.0f;
    float LastPauseToggleTime = 0.0f;

    // Alte valori reglabile
    float SavedTimeSpeed = 1.0f;
    float SavedFogValue = 0.0f;
    bool bIsRainActive = false;
    bool bIsSnowActive = false;
    float LastTeleportTime = 0.0f;
    float SavedMaxFPS;

    FVector2D AccumulatedMovement;
    bool bNeedsOriginUpdate = false;
    UPROPERTY()
    bool bDragThreadLagDisabled = false;
    UPROPERTY()
    int32 MapUpdateCounter = 0;
    UPROPERTY()
    FVector2D AccumulatedMapMovement = FVector2D::ZeroVector;
    UPROPERTY()
    float OriginRebaseInterval = 0.05f;

    UPROPERTY()
    UMaterialInterface* MaterialDronaSalvat;

    float SavedCloudSliderValue = 0.3f;
    float CurrentCloudDensity = -0.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather")
    float SavedCloudAltSliderValue = 0.4f;

    // Optiune din setari: afiseaza/ascunde ambele joystickuri virtuale.
    // Ramane activa implicit pentru a pastra comportamentul existent.
    bool bVirtualJoystickControlsEnabled = true;

    // Joystick virtual pentru deplasare orizontala.
    bool bVirtualJoystickVisible = false;
    bool bVirtualJoystickActive = false;
    FVector2D VirtualJoystickAxis = FVector2D::ZeroVector;

    // Al doilea joystick virtual: urcare/coborare si rotatie yaw.
    bool bVerticalJoystickActive = false;
    FVector2D VirtualJoystickControlAxis = FVector2D::ZeroVector;

    // Multitouch: fiecare joystick captureaza propriul deget.
    int32 MovementJoystickFingerIndex = INDEX_NONE;
    int32 VerticalJoystickFingerIndex = INDEX_NONE;

    // Atingere normala pentru click / drag in afara joystickurilor.
    int32 ActiveTouchFingerIndex = INDEX_NONE;
    bool bActiveTouchMoved = false;
    FVector2D ActiveTouchStartPosition = FVector2D::ZeroVector;
    FVector2D LastTouchPosition = FVector2D::ZeroVector;

    // Al doilea deget liber este folosit pentru pinch-to-zoom in modul multiplayer.
    // Nu modifica alocarea celor doua joystickuri existente.
    int32 PinchTouchFingerIndex = INDEX_NONE;
    bool bPinchGestureActive = false;
    float LastPinchDistance = 0.0f;

    // Starea celor zece degete touch disponibile in Unreal.
    TArray<uint8> TouchFingerWasDown;
    TArray<uint8> TouchFingerIgnored;

    void UpdateManualTouchControls();
    bool IsFreeFlightMode() const;

    // Geometrie comuna pentru desenare si detectarea atingerilor.
    // Movement = joystick stanga; Vertical/Control = joystick dreapta.
    float GetVirtualJoystickRadius(const FVector2D& ViewportSize) const;
    FVector2D GetMovementJoystickCenter(const FVector2D& ViewportSize) const;
    FVector2D GetVerticalJoystickCenter(const FVector2D& ViewportSize) const;

    bool IsVirtualJoystickPoint(
        const FVector2D& ScreenPosition,
        const FVector2D& ViewportSize
    ) const;

    bool IsVerticalVirtualJoystickPoint(
        const FVector2D& ScreenPosition,
        const FVector2D& ViewportSize
    ) const;

    void TeleportClickAtPosition(
        const FVector2D& ScreenPosition,
        bool bFromTouch
    );

    // Simulare cu mouse in editor, fara bUseMouseForTouch.
    bool bMouseJoystickActive = false;
    bool bMouseVerticalJoystickActive = false;
    bool bMouseLeftButtonWasDown = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Virtual Joystick",
        meta = (ClampMin = "0.25", ClampMax = "3.0",
            UIMin = "0.25", UIMax = "3.0"))
    float VirtualJoystickSizeMultiplier = 1.0f;

private:
    // Interfata nativa Unreal, pastrata pentru compatibilitate cu codul existent.
    UPROPERTY(Transient)
    TObjectPtr<UTouchInterface> DroneTouchInterface = nullptr;

    bool bTouchInterfaceVisible = false;
    void UpdateTouchInterfaceVisibility();
    void TurnFromStick(float Val);

protected:
    float TimeFlowSpeed = 0.0f;
    void SpeedUpTime();
    void SlowDownTime();
    void ResetTimeSpeed();
    void DrawAstronomicalGrids();
    void SetCameraTPV2();
};
