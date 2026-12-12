#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Port.h"
#include "HarborHUD.generated.h"

UCLASS()
class HARBORSHIFT_API AHarborHUD final : public AHUD
{
    GENERATED_BODY()

public:
    AHarborHUD();
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY() TObjectPtr<UStaticMesh> BoxAsset;
    UPROPERTY() TObjectPtr<UStaticMesh> CylinderAsset;
    UPROPERTY() TObjectPtr<UMaterialInterface> MaterialAsset;
    FPort Port;
    Harbor::Shift Game;
    Harbor::Move Advice;
    int Source = -1;
    int Best = 0;
    int Variation = 0;
    bool Auto = false;
    bool Slovak = false;
    bool Paused = false;
    bool Clicking = false;
    bool DidSave = false;
    float OriginX = 0;
    float OriginY = 0;
    float Scale = 1;
    double Angle = -13;
    double Autowait = 0;
    double Flash = 0;
    FString Message;
    FVector2D Mouse;
    int Frames = 0;

    FString T(const TCHAR* SK, const TCHAR* EN) const;
    FString RecordName() const;
    void Load(int Number, int NewVariation = 0);
    void Select(int Bay);
    void Transfer(Harbor::Move Move);
    void Back();
    void Hint();
    void Input(double Dt);
    void Interface();
    void MarkBays();
    void SaveResult();
    void Notice(FString Line);
    void Solid(float X, float Y, float W, float H, uint32 RGB, float Alpha=1.0f);
    void Label(FString Value, float X, float Y, float Size, uint32 RGB, bool Center=false);
    bool Button(FString Title, float X, float Y, float W, bool Active=false, bool Enabled=true);
    bool Hit(float X, float Y, float W, float H) const;
};
