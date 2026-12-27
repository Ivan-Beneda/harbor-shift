#pragma once

#include "CoreMinimal.h"
#include "Yard.h"

class ACameraActor;
class UExponentialHeightFogComponent;
class UMaterialInterface;
class UDirectionalLightComponent;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMesh;
class UWorld;

// World units are centimetres. X goes towards open water, Y runs along
// the quay, and Z is the elevation above the platform.
struct FPort
{
    static constexpr double Span = 303.0;
    static constexpr double Height = 122.0;
    static constexpr double Waterline = -151.0;
    static constexpr double HomeAngle = -11.0;
    static constexpr uint32 Paint[5] = {0xC5D8DB, 0xED543A, 0x129EAA, 0xFFBD32, 0x6E69CE};
    static FLinearColor Ink(uint32 RGB);
    static FVector CargoAt(int Bay, int Layer, int Bays);

    UWorld* World = nullptr;
    UStaticMesh* Cube = nullptr;
    UStaticMesh* Drum = nullptr;
    UStaticMesh* Cone = nullptr;
    UMaterialInterface* Surface = nullptr;
    ACameraActor* View = nullptr;
    UExponentialHeightFogComponent* Haze = nullptr;

    TArray<AActor*> Scenery;
    TArray<AActor*> Crates;
    AActor* Truck = nullptr;
    AActor* Grab = nullptr;
    AActor* Ropes = nullptr;
    AActor* Moving = nullptr;
    AActor* Pointer = nullptr;
    AActor* Barricade = nullptr;
    UDirectionalLightComponent* Sun[4]{};
    UPointLightComponent* Lamps[8]{};
    bool Night = false;
    bool Balance = false;
    bool BuiltWinch = false;
    AActor* Pulley = nullptr;
    AActor* Weight = nullptr;
    AActor* Chain = nullptr;
    AActor* GoalFlag = nullptr;
    AActor* Wings[3][2]{};
    int Notch = 0;
    int PreviousNotch = 0;
    int TargetNotch = 0;
    double WeightZ(double Stop) const { return 94. + (Head - 243.) * Stop / 6.; }
    int Closed = -1;
    AActor* Tugboat = nullptr;
    AActor* Foam = nullptr;
    AActor* Launch = nullptr;
    AActor* Lighthouse = nullptr;
    AActor* Marker[2]{};
    FVector MarkerAt[2]{};
    UProceduralMeshComponent* Sea = nullptr;
    TArray<FVector> Waves;
    TArray<FVector> Slopes;
    TArray<FVector> Glints[2];
    int BoatTriangles = 0;
    int RigStart = 0;
    int Count = 0;
    int Depth = 0;
    Harbor::Move Last;
    double FromY = 0;
    FVector Pickup = FVector::ZeroVector;
    FVector Drop = FVector::ZeroVector;
    double Seconds = 0;
    double LastTide = -1;
    double CurrentY = 0;
    double Progress = 1;
    double Travel = 458.0;
    double Head = 650.0;
    double EndY = 891.0;
    bool Reduced = false;

    bool Busy() const { return Progress < 1.0; }
    void Init(APlayerController* Player);
    void Rebuild(const Harbor::Shift& Game);
    void SetLight(bool NightWatch, bool Dawn);
    void BeginTransfer(const Harbor::Shift& Game, Harbor::Move M);
    void Update(double Dt, double Angle, int Mark, double Aspect);
    void Cleanup();

private:
    void ClearFreight();
    void Lighting();
    void Coast();
    void Quay();
    void Crane();
    void Winch();
    void UpdateWinch();
    void Deck();
    AActor* Freight(int Color);
    int BuildTug();
    void MakeSea(AActor* Parent);
    void Ripples();
    void Traffic();
};
