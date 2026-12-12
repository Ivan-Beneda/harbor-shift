#pragma once
#include "CoreMinimal.h"
#include "Yard.h"

class ACameraActor;
class UMaterialInterface;
class UStaticMesh;
class UWorld;

// All scene dimensions are centimetres. X goes towards the open water,
// positive Y advances along the quay and Z is elevation above the platform.
struct FPort
{
    static constexpr double Span = 303.0;
    static constexpr double Height = 122.0;
    static constexpr double Travel = 458.0;
    static constexpr double Head = 650.0;

    static constexpr uint32 Paint[5] = {0xC5D8DB, 0xF35D3F, 0x119FA6, 0xFFBD32, 0x5C6ED0};
    static FLinearColor Ink(uint32 RGB);
    static FVector CargoAt(int Bay, int Layer, int Bays);

    UWorld* World = nullptr;
    UStaticMesh* Cube = nullptr;
    UStaticMesh* Drum = nullptr;
    UMaterialInterface* Surface = nullptr;
    ACameraActor* View = nullptr;

    TArray<AActor*> Scenery;
    TArray<AActor*> Crates;
    AActor* Truck = nullptr;
    AActor* Grab = nullptr;
    AActor* Ropes = nullptr;
    AActor* Tugboat = nullptr;
    AActor* Shimmer = nullptr;
    AActor* Moving = nullptr;
    AActor* Pointer = nullptr;
    Harbor::Move Last;
    double FromY = 0;
    FVector Pickup = FVector::ZeroVector;
    FVector Drop = FVector::ZeroVector;
    double Seconds = 0;
    double CurrentY = 0;
    double Progress = 1;
    int Count = 0;

    bool Busy() const { return Progress < 1.0; }
    void Init(APlayerController* Player);
    void Rebuild(const Harbor::Shift& Game);
    void BeginTransfer(const Harbor::Shift& Game, Harbor::Move M);
    void Update(double Dt, double Angle, int Mark, double Aspect);
    void Cleanup();
private:
    void ClearFreight();
    void Lighting();
    void Coast();
    void Crane();
    void Deck();
    AActor* Freight(int Color);
};
