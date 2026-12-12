#include "Port.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr uint32 Cream = 0xF5EAD2;
constexpr uint32 Navy = 0x183744;
constexpr uint32 Iron = 0x365568;
constexpr uint32 Gold = 0xFFB32C;
constexpr uint32 Red = 0xD85134;
constexpr uint32 Rubber = 0x112732;
constexpr uint32 Zinc = 0xA4B5AF;
constexpr uint32 Glass = 0x429CA9;

// An instance batch is shared by every shape with the same paint on one rigid body.
class FAssembly
{
public:
    FPort& Port;
    AActor* Body;
    TMap<uint32, UInstancedStaticMeshComponent*> Batches;

    explicit FAssembly(FPort& Scene, bool Fixed = true) : Port(Scene)
    {
        Body = Port.World->SpawnActor<AActor>();
        USceneComponent* Pivot = NewObject<USceneComponent>(Body);
        Body->SetRootComponent(Pivot);
        Body->AddInstanceComponent(Pivot);
        Pivot->SetMobility(EComponentMobility::Movable);
        Pivot->RegisterComponent();
        if (Fixed) Port.Scenery.Add(Body);
    }

    void Part(bool Round, uint32 RGB, FVector At, FVector Size, FRotator Rotation = FRotator::ZeroRotator)
    {
        const uint32 Key = RGB | (Round ? 0x1000000 : 0);
        auto*& Batch = Batches.FindOrAdd(Key);
        if (!Batch)
        {
            Batch = NewObject<UInstancedStaticMeshComponent>(Body);
            Body->AddInstanceComponent(Batch);
            Batch->SetupAttachment(Body->GetRootComponent());
            Batch->SetMobility(EComponentMobility::Movable);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCanEverAffectNavigation(false);
            Batch->SetStaticMesh(Round ? Port.Drum : Port.Cube);
            auto* Tint = UMaterialInstanceDynamic::Create(Port.Surface, Batch);
            Tint->SetVectorParameterValue(TEXT("Color"), FPort::Ink(RGB));
            Batch->SetMaterial(0, Tint);
            Batch->RegisterComponent();
        }
        Batch->AddInstance(FTransform(Rotation, At, Size / 100.0));
    }
    void Box(uint32 RGB, double X, double Y, double Z, double DX, double DY, double DZ, double Yaw=0)
    {
        Part(false, RGB, {X,Y,Z}, {DX,DY,DZ}, FRotator(0,Yaw,0));
    }
    void Cylinder(uint32 RGB, double X, double Y, double Z, double Diameter, double H, FRotator R = FRotator::ZeroRotator)
    {
        Part(true, RGB, {X,Y,Z}, {Diameter,Diameter,H}, R);
    }
    void Beam(uint32 RGB, FVector A, FVector B, double Thickness)
    {
        Part(false, RGB, (A+B)*0.5, {(B-A).Size(), Thickness, Thickness}, (B-A).Rotation());
    }
};

double Ease(double A)
{
    A = FMath::Clamp(A, 0.0, 1.0);
    return A*A*(3-2*A);
}
}

FLinearColor FPort::Ink(uint32 RGB)
{
    return FLinearColor::FromSRGBColor(FColor((RGB >> 16) & 255, (RGB >> 8) & 255, RGB & 255));
}

FVector FPort::CargoAt(int Bay, int Layer, int Bays)
{
    return FVector(0, (Bay - (Bays-1) * 0.5) * Span, 17 + Height * (0.5 + Layer));
}

void FPort::Init(APlayerController* Player)
{
    World = Player->GetWorld();
    Player->bAutoManageActiveCameraTarget = false;
    View = World->SpawnActor<ACameraActor>();
    auto* Lens = View->GetCameraComponent();
    Lens->bConstrainAspectRatio = false;
    Lens->SetFieldOfView(51.0f);
    Lens->PostProcessSettings.bOverride_AutoExposureMethod = true;
    Lens->PostProcessSettings.AutoExposureMethod = AEM_Manual;
    Lens->PostProcessSettings.bOverride_AutoExposureBias = true;
    Lens->PostProcessSettings.AutoExposureBias = 0.2f;
    Lens->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    Lens->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
    Player->SetViewTarget(View);
    Lighting();
    Coast();
    Crane();
}

void FPort::Lighting()
{
    auto Sun = [this](FRotator Direction, float Strength, uint32 RGB, bool Shadows)
    {
        auto* Source = World->SpawnActor<ADirectionalLight>();
        auto* Key = CastChecked<UDirectionalLightComponent>(Source->GetLightComponent());
        Key->SetMobility(EComponentMobility::Movable);
        Key->SetIntensity(Strength);
        Key->SetLightColor(Ink(RGB));
        Key->SetCastShadows(Shadows);
        Key->SetDynamicShadowDistanceMovableLight(6000.0f);
        Source->SetActorRotation(Direction);
        Scenery.Add(Source);
    };
    Sun(FRotator(-47, 33, 0), 6.4f, 0xFFE6C5, true);
    Sun(FRotator(-24, -120, 0), 3.2f, 0xCCE9FC, false);
    Sun(FRotator(-18, -38, 0), 1.7f, 0xD6EEFF, false);
}

void FPort::Coast()
{
    FAssembly Land(*this);
    Land.Box(0x158A94, 0,0,-169, 18000,18000,30);
    FRandomStream Dice(1008);
    FAssembly Glints(*this);
    for (int I=0; I<400; ++I)
    {
        const double X = Dice.FRandRange(-1650,3300);
        const double Y = Dice.FRandRange(-3000,3000);
        Glints.Box((I%9==0) ? 0x9DE1D6 : (I%2?0x37B1B1:0x10727D), X,Y,-151+(I%5)*0.3,
            Dice.FRandRange(4,17), Dice.FRandRange(32,134), 1.3, (I%3)*3.0);
    }
    Shimmer = Glints.Body;

    // Concrete quay, rubber fenders, walkways and the two crane rails.
    Land.Box(0x596F74,0,0,-100,640,2010,174);
    Land.Box(0xB0BAB1,0,0,-15,651,2018,27);
    for (int I=-5; I<=5; ++I)
    {
        Land.Box(0x819491,0,I*181,0,645,3,2);
        Land.Box(Rubber,-333,I*172,-89,22,82,117);
        Land.Box(Iron,-347,I*172,-86,8,66,103);
        Land.Box(Cream,-350,I*172,-53,7,67,13);
    }
    for (int S : {-1,1})
    {
        Land.Box(0x758586,S*227,0,1.3,54,2015,3);
        Land.Box(Navy,S*226,0,4,14,2016,6);
        Land.Box(Zinc,S*226,0,8,8,2016,3);
        Land.Box(Gold,S*281,0,2,7,2000,3);
        for (int I=0; I<40; ++I)
            Land.Box(I%2 ? Navy : Gold,S*323,I*50-975,-5,9,50,21);
        for (int I=-4; I<=4; ++I)
        {
            Land.Cylinder(Navy,S*301,I*217,12,22,23);
            Land.Cylinder(Gold,S*301,I*217,26,29,9);
        }
    }
    // A harbour wall and stacked freight behind the main gantry.
    Land.Box(0x4C7279,2220,0,-92,1150,6600,138);
    Land.Box(0xA3B4AC,2218,0,-21,1150,6610,17);
    for (int I=-10; I<=10; ++I)
    {
        const int J = Dice.RandRange(1,3);
        for (int H=0; H<J; ++H)
        {
            const uint32 Tints[] = {0x4E828B,0x45747C,0x85A8A2,0xBD7854,0xC4A267};
            Land.Box(Tints[Dice.RandRange(0,4)],1950,I*274,43+H*116,164,267,112);
            for (int Rib=-3; Rib<=3; ++Rib)
                Land.Box(0x486873,1866,I*274+Rib*35,44+H*116,5,4,93);
        }
        Land.Box(Rubber,1640,I*274,-112,34,40,130);
    }
    // Tugboat. Its hull, deckhouse and mast follow one transform.
    FAssembly Tug(*this);
    Tug.Box(0x952F20,0,0,15,160,358,60);
    Tug.Box(Navy,0,0,50,168,380,46);
    Tug.Box(Cream,0,0,76,166,378,8);
    Tug.Box(Red,0,-28,103,114,169,52);
    Tug.Box(Cream,0,7,150,106,120,54);
    for (int S : {-1,1})
    {
        for (int I=-1; I<=1; ++I) Tug.Box(Navy,54*S,6+I*34,155,4,29,27);
        for (int I=0; I<4; ++I) Tug.Cylinder(Rubber,86*S,-134+89*I,43,38,12,FRotator(90,0,0));
    }
    Tug.Box(Red,0,7,181,125,133,10);
    Tug.Cylinder(Navy,0,0,207,6,56);
    Tug.Box(Gold,0,-23,225,3,42,19);
    Tug.Cylinder(Rubber,0,-119,142,36,142);
    Tug.Cylinder(Cream,0,-119,187,37,18);
    Tugboat = Tug.Body;
}

void FPort::Crane()
{
    FAssembly Gantry(*this);
    for (int S : {-1,1})
    {
        const double Y = S*891;
        for (int Front : {-1,1})
        {
            Gantry.Box(Navy,Front*226,Y,32,89,146,40);
            for (int End : {-1,1})
                Gantry.Cylinder(Rubber,226*Front,Y+End*42,25,48,70,FRotator(90,0,0));
            Gantry.Beam(Gold,{Front*224.0,Y,51},{Front*53.0,Y,650},48);
            Gantry.Beam(Red,{Front*224.0,Y,51},{Front*192.0,Y,164},50);
            Gantry.Beam(Gold,{Front*156.0,Y,270},{Front*53.0,Y*(0.78),633},15);
        }
        Gantry.Box(Gold,0,Y,268,309,39,26);
        Gantry.Box(Navy,0,Y,58,469,69,34);
        Gantry.Box(Navy,0,Y,635,196,95,80);
        Gantry.Cylinder(Red,0,Y,722,18,51);
        Gantry.Cylinder(Cream,0,Y,747,19,15);
    }
    for (int S : {-1,1})
    {
        Gantry.Box(Gold,S*59,0,649,42,2002,57);
        Gantry.Box(Navy,S*59,0,682,42,2002,8);
        Gantry.Box(Cream,S*79,0,637,5,1995,6);
        Gantry.Box(Gold,S*74,0,720,7,1998,7);
        for (int I=-15; I<=15; ++I)
            Gantry.Box(Gold,S*74,I*65,703,6,6,37);
    }
    FAssembly Motor(*this);
    Motor.Box(Navy,0,0,685,211,172,26);
    Motor.Box(Red,0,0,722,169,135,58);
    for (int I=-3; I<=3; ++I)
        Motor.Box(Navy,-85,I*14,718,4,7,28);
    Motor.Box(Cream,-121,0,645,86,120,115);
    Motor.Box(Glass,-125,0,649,86,124,71);
    Motor.Box(Navy,-172,0,650,8,7,76);
    Motor.Box(Red,-125,0,704,104,144,14);
    Motor.Box(Navy,-125,0,583,112,140,11);
    Truck = Motor.Body;
    FAssembly Lift(*this);
    Lift.Box(Navy,0,0,15,145,202,26);
    Lift.Box(Gold,0,0,27,168,250,27);
    Lift.Box(Navy,0,0,44,74,145,12);
    for (int I=0; I<10; ++I)
    {
        Lift.Part(false, Rubber, {-85.0, -110.0+I*24.0, 27.0}, {3,13,25}, FRotator(0,0,-28));
    }
    for (int X : {-1,1})
    for (int Y : {-1,1}) Lift.Box(Red,70*X,116*Y,12,23,21,24);
    Grab = Lift.Body;
    FAssembly Cable(*this);
    for (int X : {-1,1})
    for (int Y : {-1,1}) Cable.Box(Navy,42*X,51*Y,-50,5,5,100);
    Ropes = Cable.Body;
    FAssembly Cursor(*this);
    for (int Side : {-1,1})
    {
        Cursor.Box(Cream,Side*99,0,17,7,275,9);
        Cursor.Box(Cream,0,Side*134,17,199,7,9);
    }
    Pointer = Cursor.Body;
}

AActor* FPort::Freight(int Color)
{
    FAssembly Bin(*this,false);
    const uint32 Hull = Paint[Color];
    Bin.Box(Hull,0,0,0,152,246,112);
    for (int S : {-1,1})
    {
        for (int J=-7; J<=7; ++J)
            Bin.Box(Hull,S*78,J*15,0,7,7,101);
        Bin.Box(Hull,0,0,S*55,166,256,11);
        Bin.Box(Navy,0,S*123,0,155,4,100);
        for (int D : {-1,1})
        {
            Bin.Box(Hull,D*37,S*126,0,69,8,99);
            Bin.Box(Zinc,D*25,S*131,0,4,4,92);
            Bin.Box(Rubber,D*35,S*133,-18,24,3,7);
            Bin.Box(Hull,D*76,S*122,0,14,14,116);
            for (int End : {-1,1}) Bin.Box(Navy,D*76,S*122,End*55,16,16,10);
        }
    }
    // Marks are redundant with colour, from one to four bars.
    Bin.Box(Navy,-83,0,0,5,91,60);
    for (int I=0; I<Color; ++I) Bin.Box(Cream,-87, (I-(Color-1)*0.5)*16,0,5,9,36);
    Bin.Box(Cream,-82,-87,27,6,38,28);
    for (int I=0; I<4; ++I) Bin.Box(Navy,-86,-99+I*8,27,4,3,18);
    for (int J=-6; J<=6; ++J)
        Bin.Box(Hull,0,J*17,60,130,8,3);
    return Bin.Body;
}

void FPort::ClearFreight()
{
    for (auto* A : Crates) if (IsValid(A)) A->Destroy();
    Crates.Empty();
    Moving = nullptr;
    Progress = 1;
}

void FPort::Deck()
{
    FAssembly Stands(*this,false);
    for (int I=0; I<Count; ++I)
    {
        const double Y = CargoAt(I,0,Count).Y;
        const uint32 Hue = I==Count-1?Paint[0]:Paint[I+1];
        Stands.Box(Iron,0,Y,7,244,279,17);
        Stands.Box(Hue,-155,Y,6,60,279,13);
        Stands.Box(Hue,140,Y,6,41,279,13);
        for (int K : {-1,1})
        {
            Stands.Box(Hue,0,Y+K*138,11,245,8,11);
            Stands.Box(Cream,-156,Y+K*115,14,39,6,4);
        }
        if (I != Count-1)
            for (int J=0; J<=I; ++J) Stands.Box(Navy,-156,Y+(J-I*0.5)*18,16,34,10,5);
        else
            for (int J=-2; J<=2; ++J) Stands.Box(Iron,-156,Y+J*35,16,45,13,4,26);
    }
    Crates.Add(Stands.Body);
}

void FPort::Rebuild(const Harbor::Shift& Game)
{
    ClearFreight();
    Count = Game.Board().Bays();
    Deck();
    for (int I=0; I<Count; ++I)
        for (int H=0; H<Game.Board().Height(Game.State,I); ++H)
        {
            auto* Bin = Freight(Game.Board().At(Game.State,I,H));
            Bin->SetActorLocation(CargoAt(I,H,Count));
            Crates.Add(Bin);
        }
    CurrentY = 0;
    Pointer->SetActorHiddenInGame(true);
}

// Apply the validated move to the board first. These heights are post-move.
void FPort::BeginTransfer(const Harbor::Shift& Game, Harbor::Move M)
{
    Last = M;
    Pickup = CargoAt(M.From, Game.Board().Height(Game.State,M.From), Count);
    Drop = CargoAt(M.To, Game.Board().Height(Game.State,M.To)-1, Count);
    FromY = CurrentY;
    Moving = nullptr;
    for (auto* Actor : Crates)
    {
        if (Actor->GetActorLocation().Equals(Pickup,1.0))
        {
            Moving = Actor;
            break;
        }
    }
    if (Moving) Progress = 0;
    else Rebuild(Game);
}

void FPort::Update(double Dt, double Angle, int Mark, double Aspect)
{
    Seconds += Dt;
    const double Range = FMath::Max(1.0,Aspect / 1.64);
    const double Radius = 2195.0 * Range;
    const double Bearing = FMath::DegreesToRadians(Angle);
    const FVector At(-Radius*FMath::Cos(Bearing), Radius*FMath::Sin(Bearing), 262+Radius*0.63);
    View->SetActorLocationAndRotation(At,(FVector(0,0,262)-At).Rotation());
    Tugboat->SetActorLocationAndRotation({911.0,780.0*FMath::Sin(Seconds*0.074+0.9),-152.0+FMath::Sin(Seconds*1.76)*4},
        FRotator(1.5*FMath::Sin(Seconds*1.37), -12.0,1.6*FMath::Cos(Seconds*1.8)));
    Shimmer->SetActorLocation({FMath::Cos(Seconds*0.24)*17, FMath::Sin(Seconds*0.17)*49, 0});
    const double Limit = Travel+Height*.5;
    double HookZ = Limit;
    if (Busy() && Moving)
    {
        Progress = FMath::Min(1.0, Progress+Dt/1.26);
        const double T = Progress;
        // Approach empty, latch, lift clear, traverse, lower, release, retract.
        const double Go = Ease((T-.42)/.26);
        const double Up = Ease((T-.245)/.175);
        const double Down = Ease((T-.68)/.17);
        CurrentY = FMath::Lerp(FMath::Lerp(FromY,Pickup.Y,Ease(T/.14)), Drop.Y, Go);
        const double Z = FMath::Lerp(FMath::Lerp(Pickup.Z,Travel,Up), Drop.Z, Down);
        Moving->SetActorLocation({FMath::Lerp(Pickup.X,Drop.X,Go), FMath::Lerp(Pickup.Y,Drop.Y,Go), Z});
        if (T < .245) HookZ = FMath::Lerp(Limit,Pickup.Z+Height*.5,Ease((T-.14)/.105));
        else HookZ = FMath::Lerp(Z+Height*.5,Limit,Ease((T-.85)/.15));
        if (!Busy()) { Moving->SetActorLocation(Drop); Moving = nullptr; }
    }
    Truck->SetActorLocation({0,CurrentY,0});
    Grab->SetActorLocation({0,CurrentY,HookZ});
    Ropes->SetActorLocation({0,CurrentY,Head});
    Ropes->SetActorScale3D({1,1,(Head-HookZ-35.0)/100.0});
    Pointer->SetActorHiddenInGame(Mark<0 || Busy());
    if (Mark>=0) Pointer->SetActorLocation({0,CargoAt(Mark,0,Count).Y, 2+3*FMath::Sin(Seconds*5)});
}

void FPort::Cleanup()
{
    ClearFreight();
    for (auto* Actor : Scenery) if (IsValid(Actor)) Actor->Destroy();
    Scenery.Empty();
    if (IsValid(View)) View->Destroy();
}
