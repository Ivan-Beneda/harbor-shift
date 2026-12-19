#include "Port.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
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
constexpr uint32 Glass = 0x286181;

// An instance batch is shared by every shape with the same paint on one rigid body.
class FAssembly
{
public:
    FPort& Port;
    AActor* Body;
    TMap<uint32, UInstancedStaticMeshComponent*> Batches;

    bool Shadows;

    explicit FAssembly(FPort& Scene, bool Fixed = true, bool Casts = true) : Port(Scene), Shadows(Casts)
    {
        Body = Port.World->SpawnActor<AActor>();
        USceneComponent* Pivot = NewObject<USceneComponent>(Body);
        Body->SetRootComponent(Pivot);
        Body->AddInstanceComponent(Pivot);
        Pivot->SetMobility(EComponentMobility::Movable);
        Pivot->RegisterComponent();
        if (Fixed) Port.Scenery.Add(Body);
    }

    void Part(int Form, uint32 RGB, FVector At, FVector Size, FRotator Rotation = FRotator::ZeroRotator)
    {
        const uint32 Key = RGB | (uint32(Form) << 24);
        auto*& Batch = Batches.FindOrAdd(Key);
        if (!Batch)
        {
            Batch = NewObject<UInstancedStaticMeshComponent>(Body);
            Body->AddInstanceComponent(Batch);
            Batch->SetupAttachment(Body->GetRootComponent());
            Batch->SetMobility(EComponentMobility::Movable);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCanEverAffectNavigation(false);
            Batch->SetStaticMesh(Form == 2 ? Port.Cone : Form == 1 ? Port.Drum : Port.Cube);
            Batch->SetCastShadow(Shadows);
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
    Lens->SetFieldOfView(34.0f);
    Lens->PostProcessSettings.bOverride_AutoExposureMethod = true;
    Lens->PostProcessSettings.AutoExposureMethod = AEM_Manual;
    Lens->PostProcessSettings.bOverride_AutoExposureBias = true;
    Lens->PostProcessSettings.AutoExposureBias = -0.15f;
    Lens->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    Lens->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
    Player->SetViewTarget(View);
    Coast();
    Lighting();
    RigStart = Scenery.Num();
}

void FPort::Lighting()
{
    auto Directional = [this](int Index, FRotator Direction, bool Shadows)
    {
        auto* Source = World->SpawnActor<ADirectionalLight>();
        auto* Key = CastChecked<UDirectionalLightComponent>(Source->GetLightComponent());
        Key->SetMobility(EComponentMobility::Movable);
        Sun[Index] = Key;
        Key->SetCastShadows(Shadows);
        Key->SetDynamicShadowDistanceMovableLight(6000.0f);
        Source->SetActorRotation(Direction);
        Scenery.Add(Source);
    };
    Directional(0, FRotator(-51, 36, 0), true);
    Directional(1, FRotator(-25, -124, 0), false);
    Directional(2, FRotator(-20, -32, 0), false);
    Directional(3, FRotator(23, 12, 0), false);

    // Three work lights follow the width of the yard. The remaining pools
    // of light belong to the lantern, Brízka, the pier and the operator's cab.
    const float Power[] = {39,39,39,9,3.8f,6,6,2.1f};
    const float Reach[] = {780,780,780,400,310,360,360,151};
    for (int I = 0; I < 8; ++I)
    {
        auto* Owner = I==4 ? Tugboat : Lighthouse;
        auto* Lamp = NewObject<UPointLightComponent>(Owner);
        Lamps[I] = Lamp;
        Owner->AddInstanceComponent(Lamp);
        Lamp->SetupAttachment(Owner->GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetIntensityUnits(ELightUnits::Candelas);
        Lamp->SetIntensity(Power[I]);
        Lamp->SetAttenuationRadius(Reach[I]);
        Lamp->SetSourceRadius(I >= 3 ? 22.f : 40.f);
        Lamp->SetLightColor(Ink(I >= 3 ? 0xFFC36A : 0xFFDFB1));
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();
    }
    Lamps[3]->SetRelativeLocation({467.,1190.,181.});
    Lamps[4]->SetRelativeLocation({-94.,-37.,168.});
    SetNight(false);
}

void FPort::SetNight(bool Enabled)
{
    Night = Enabled;
    const uint32 Daylight[] = {0xFFE2BE, 0xB6D7FF, 0xD5EDFF, 0xACF5E9};
    const uint32 Moonlight[] = {0x78ABFF, 0x69A1FD, 0xA7BEFD, 0x69BAEA};
    const float DayLux[] = {5.1f, 3.1f, 2.55f, .62f};
    const float NightLux[] = {1.24f, 1.53f, .54f, .19f};
    for (int I = 0; I < 4; ++I)
    {
        Sun[I]->SetIntensity(Night ? NightLux[I] : DayLux[I]);
        Sun[I]->SetLightColor(Ink(Night ? Moonlight[I] : Daylight[I]));
    }
    for (auto* Lamp : Lamps) Lamp->SetVisibility(Night);
    const uint32 DayWater[] = {0x107F8A, 0x37A3A6, 0x96E4D5};
    const uint32 NightWater[] = {0x237C88, 0x429CA5, 0x91D4ED};
    for (int I = 0; I < 3; ++I)
        if (auto* Tint = Cast<UMaterialInstanceDynamic>(Sea->GetMaterial(I)))
            Tint->SetVectorParameterValue(TEXT("Color"), Ink(Night ? NightWater[I] : DayWater[I]));
}

void FPort::Coast()
{
    FAssembly Background(*this);
    Background.Box(0x107F8A,0,0,Waterline-30,18000,18000,25);
    MakeSea(Background.Body);

    // Low breakwater, sheds and freight on the far side of the channel.
    FRandomStream Dice(1008);
    Background.Box(0x476879,2620,-1250,-95,1120,3740,152);
    Background.Box(0x91ABB0,2617,-1250,-14,1134,3760,24);
    for (int I=0; I<20; ++I)
    {
        const double Y=492-I*186;
        Background.Box(0x224357,2035,Y,-90,26,49,121);
        Background.Box(0x7C989E,2028,Y,-45,22,44,13);
    }
    const uint32 FreightPaint[] = {0x427985,0x366475,0x79A5A4,0xB06247,0xC69057};
    for (int I=0; I<12; ++I)
    {
        const double Y=393-I*276;
        if (I==2 || I==6) continue;
        const int Layers=Dice.RandRange(1,2);
        for (int J=0; J<Layers; ++J)
        {
            const uint32 Hue=FreightPaint[Dice.RandRange(0,4)];
            Background.Box(Hue,2290,Y,51+J*105,156,262,103);
            for (int Rib=-6; Rib<=6; ++Rib)
                Background.Box(Hue,2210,Y+Rib*18,51+J*105,5,6,89);
            Background.Box(0x456470,2206,Y,J*105+2,9,258,5);
            Background.Box(0xB2B6AD,2206,Y-85,J*105+77,9,37,20);
        }
        Background.Cylinder(Iron,2114,Y,12,24,30);
        Background.Cylinder(0xFAAC49,2114,Y,28,30,7);
    }

    // A small headland. Tiers of basalt, a daymark and a glazed lantern.
    FAssembly Light(*this);
    Lighthouse = Light.Body;
    const auto Islet=[&](double X, double Y, double R)
    {
        Light.Cylinder(0x334F61,X,Y,-125,2.0*R,76);
        Light.Cylinder(0x56717A,X,Y,-82,1.94*R,39);
        Light.Cylinder(0x8DAB88,X,Y,-54,1.84*R,22);
        Light.Cylinder(0xAEC471,X,Y,-39,1.74*R,12);
        for (int I=0; I<19; ++I)
        {
            const double T=I*UE_TWO_PI/19.0;
            const double Width=Dice.FRandRange(40,108);
            const double A=X+R*FMath::Cos(T), B=Y+R*FMath::Sin(T);
            Light.Part(false, I%3==0 ? 0x395460 : 0x647D81, {A,B,-142.0+I%6*4.0},
                {Width, Width*1.25, Width}, FRotator(12+I%4*3,I*35,14+I%5*7));
        }
    };
    const auto Pine=[&](double X, double Y, double HeightCm)
    {
        Light.Cylinder(0x683F30,X,Y,-26,13,39);
        Light.Part(2,0x1C5554,{X,Y,-13+HeightCm*.29},{HeightCm*.55,HeightCm*.55,HeightCm*.64});
        Light.Part(2,0x227266,{X,Y,-9+HeightCm*.49},{HeightCm*.43,HeightCm*.43,HeightCm*.57});
        Light.Part(2,0x55925E,{X,Y,-7+HeightCm*.69},{HeightCm*.34,HeightCm*.34,HeightCm*.53});
    };
    const double A = 525;
    const double B = 1190;
    Islet(A,B,282);
    Pine(A+103,B+116,191);
    Pine(A+135,B+42,155);
    Pine(A-93,B+138,129);
    Pine(A-86,B-127,123);
    Pine(A-128,B-91,74);
    Light.Cylinder(0x677778,A,B,-18,205,31);
    Light.Cylinder(Navy,A,B,1,147,19);
    Light.Cylinder(Cream,A,B,39,119,62);
    Light.Cylinder(Red,A,B,87,117,43);
    Light.Cylinder(Cream,A,B,128,112,43);
    Light.Cylinder(Navy,A,B,153,146,11);
    Light.Cylinder(0xF5DF86,A,B,181,86,48);
    for (int I=0; I<8; ++I)
    {
        const double T=I*UE_PI/4;
        Light.Cylinder(Navy,A+43*FMath::Cos(T),B+43*FMath::Sin(T),181,5,50);
        Light.Cylinder(Navy,A+66*FMath::Cos(T),B+66*FMath::Sin(T),169,4,30);
        Light.Beam(Navy, {A+66*FMath::Cos(T),B+66*FMath::Sin(T),183},
            {A+66*FMath::Cos(T+UE_PI/4),B+66*FMath::Sin(T+UE_PI/4),183}, 4);
    }
    Light.Cylinder(Red,A,B,206,117,10);
    Light.Part(2,Red,{A,B,226},{122,122,43});
    Light.Cylinder(Gold,A,B,249,7,28);
    Light.Box(Navy,A-59,B,33,7,30,48);
    Light.Box(Glass,A-61,B,115,8,19,23);
    Islet(120,-1760,366);
    for (int I=-2; I<=2; ++I) Pine(I*109+90,-1690+FMath::Cos(I*6.7)*117,141+I*26);
    Islet(1920,2650,631);
    for (int I=0; I<14; ++I) Pine(Dice.FRandRange(1770,2210),Dice.FRandRange(2250,2940),Dice.FRandRange(90,244));

    // Brízka, built from the same twelve-finish export as the web game.
    FAssembly Boat(*this);
    Tugboat = Boat.Body;
    BoatTriangles = BuildTug();
    if (BoatTriangles != 5548)
    {
        UE_LOG(LogTemp, Error, TEXT("Incomplete Brizka geometry: %d triangles"), BoatTriangles);
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("Brizka ready. 12 finishes, %d triangles"), BoatTriangles);
    }
    FAssembly Trail(*this,true,false);
    Foam = Trail.Body;
    for (int S : {-1,1})
    {
        Trail.Beam(0xB4EAD8,{S*42.0,191,0},{S*103.0,84,0},5);
        Trail.Beam(0x6CBEBD,{S*103.0,84,0},{S*119.0,-117,0},7);
        Trail.Beam(0xD4EFE2,{S*102.0,-126,0},{S*124.0,-218,0},7);
        Trail.Beam(0x80D4CB,{S*124.0,-218,0},{S*149.0,-423,0},4);
        for (int I=0; I<19; ++I)
            Trail.Box(I%3 ? 0x4AB3AF : 0xB5E4D6,S*Dice.FRandRange(9,115),
                Dice.FRandRange(-454,-181),.2, Dice.FRandRange(3,10), Dice.FRandRange(9,45),1.2,S*9);
    }

    // Buoys and the little cutter are well clear of the cargo area.
    for (int I=0; I<2; ++I)
    {
        FAssembly Buoy(*this);
        uint32 Hue=I ? 0x168263 : 0xCC412D;
        Buoy.Cylinder(Navy,0,0,1,79,20);
        Buoy.Cylinder(Hue,0,0,19,76,21);
        Buoy.Cylinder(Cream,0,0,34,73,11);
        Buoy.Cylinder(Hue,0,0,47,63,18);
        Buoy.Cylinder(Navy,0,0,68,13,36);
        Buoy.Cylinder(Gold,0,0,91,23,19);
        Marker[I] = Buoy.Body;
        MarkerAt[I] = I ? FVector(112,1095,0) : FVector(527,-1207,0);
    }
    FAssembly Skiff(*this);
    Skiff.Box(Navy,0,0,4,104,235,37);
    Skiff.Box(Cream,0,0,29,111,247,18);
    Skiff.Box(0xAF7047,0,0,41,98,220,9);
    Skiff.Box(0xDFE8DD,0,-13,67,86,102,43);
    Skiff.Box(Glass,0,-13,98,81,98,23);
    Skiff.Box(0x34758A,0,-13,114,97,121,11);
    Skiff.Cylinder(Red,0,-14,151,5,68);
    Skiff.Box(Gold,0,-35,178,4,43,17);
    for (int I=-1; I<=1; ++I) Skiff.Cylinder(Rubber,-55,I*70,25,26,12,FRotator(90,0,0));
    Launch=Skiff.Body;
    Traffic();
}

void FPort::Quay()
{
    FAssembly Land(*this);
    const double Edge = EndY + 105;
    Land.Box(0x496074,0,0,-104,644,2*Edge,179);
    Land.Box(0xB2BFB7,0,0,-16,653,2*Edge+6,30);
    Land.Box(0x748990,-326,0,-78,9,2*Edge,80);
    Land.Box(0x2F4858,-331,0,-127,10,2*Edge,24);
    const int Spans = Count+5;
    for (int I=0; I<=Spans; ++I)
    {
        const double Y=(Edge-59)*(2.0*I/Spans-1.0);
        Land.Box(0x84938C,0,Y,0,643,2,2);
        Land.Box(Rubber,-343,Y,-87,23,77,122);
        Land.Box(Iron,-356,Y,-86,8,58,102);
        Land.Box(Cream,-361,Y,-49,5,58,10);
        Land.Box(Navy,-361,Y,-95,5,48,5);
        Land.Box(Navy,-361,Y,-114,5,48,5);
    }
    for (int S : {-1,1})
    {
        // Hooded pier lights sit midway between the rubber fenders.
        const double LampY = S*(Edge-59)*(1.-5./Spans);
        Land.Box(Navy,-333,LampY,-64,12,64,36);
        Land.Box(Cream,-341,LampY,-64,7,48,20);
        Land.Box(Iron,-344,LampY,-48,32,69,6);
        for (int I : {-1,1}) Land.Box(Iron,-346,LampY+12*I,-64,4,3,23);
        Lamps[S<0 ? 5 : 6]->SetWorldLocation({-377.,LampY,-66.});
        Land.Box(0x6A7E82,S*229,0,1.3,52,2*Edge,3);
        Land.Box(Navy,S*229,0,4,15,2*Edge,7);
        Land.Box(Zinc,S*229,0,8,8,2*Edge,4);
        Land.Box(Gold,S*281,0,2,7,2*Edge-22,3);
        const int Blocks = 4*Count + 18;
        const double SpanY = Edge * 2 / Blocks;
        for (int I=0; I<Blocks; ++I)
        {
            const double Y = SpanY*(I+.5)-Edge;
            Land.Box(I%2 ? Navy : Gold,S*324,Y,-6,9,SpanY,22);
            Land.Box(Iron,S*216,Y,3,11,7,3);
        }
        for (int I=0; I<=Count+1; ++I)
        {
            const double Y=(Edge-53)*(2.0*I/(Count+1)-1.0);
            Land.Cylinder(Navy,S*302,Y,11,23,25);
            Land.Cylinder(Gold,S*302,Y,25,31,9);
        }
    }
}

void FPort::Crane()
{
    FAssembly Gantry(*this);
    for (int S : {-1,1})
    {
        const double Y = S * EndY;
        for (int Front : {-1,1})
        {
            Gantry.Box(Navy,Front*229,Y,33,86,143,41);
            for (int End : {-1,1})
            {
                Gantry.Cylinder(Rubber,229*Front,Y+End*42,25,48,70,FRotator(90,0,0));
                Gantry.Cylinder(Iron,268*Front,Y+End*42,26,26,12,FRotator(90,0,0));
            }
            const FVector Base(Front*224.0,Y,51);
            const FVector Tip(Front*54.0,Y,Head);
            Gantry.Beam(Gold,Base,Tip,47);
            Gantry.Beam(Navy,Base,FMath::Lerp(Base,Tip,.16),50);
            for (int K : {1,3,5})
                Gantry.Beam(Gold,FMath::Lerp(Base,Tip,.023*K),FMath::Lerp(Base,Tip,.023*(K+1)),51.2);
            Gantry.Beam(Gold,FMath::Lerp(Base,Tip,.51),{Front*54.0,Y-S*139.0,Head-9},14);
        }
        Gantry.Box(Gold,0,Y,Head*.45,309,39,26);
        Gantry.Box(Navy,0,Y,63,469,69,34);
        Gantry.Box(Navy,0,Y,Head-12,203,100,74);
        Gantry.Box(Gold,0,Y,Head+4,205,101,28);
        Gantry.Cylinder(Red,0,Y,Head+59,15,37);
        Gantry.Cylinder(Cream,0,Y,Head+79,18,14);
        for (int I : {-1,1})
        {
            Gantry.Box(Navy,0,Y+I*33,Head*.27,5,4,Head*.33);
            Gantry.Box(Navy,0,Y+I*33,Head*.55,5,4,Head*.39);
        }
        for (int J=0; J<13; ++J)
            Gantry.Box(Iron,-3,Y,93+J*(Head-190)/12,5,69,4);
    }

    // Twin rails and a continuous gold truss, with dark twist-locks below.
    for (int S : {-1,1})
    {
        Gantry.Box(Gold,S*59,0,Head,42,2*EndY+157,55);
        Gantry.Box(Navy,S*59,0,Head+32,42,2*EndY+157,10);
        Gantry.Box(0xE08A23,S*81,0,Head-6,5,2*EndY,25);
        Gantry.Box(Gold,S*84,0,Head+51,5,2*EndY,5);
        const int Panels = Count*4+3;
        const double Width = 2*EndY/Panels;
        for (int I=0; I<Panels; ++I)
        {
            const double Y = -EndY+Width*(I+.5);
            Gantry.Box(Gold,S*84,Y,Head+41,5,5,24);
            Gantry.Part(false,0xF9B131,{S*84.0,Y,Head-3},{4,7,37},FRotator(0,0,I%2?34:-34));
        }
    }

    // The operator stays in a glazed cabin at the left shoulder. Only the
    // carriage and spreader move, keeping the opening above the board clear.
    const double Cab = -EndY+31;
    Gantry.Box(Navy,-179,Cab,Head-108,146,153,16);
    Gantry.Box(Gold,-179,Cab,Head-82,119,135,40);
    Gantry.Box(Glass,-180,Cab,Head-28,117,129,76);
    Gantry.Box(Cream,-181,Cab,Head+14,144,157,15);
    Gantry.Box(Red,-181,Cab,Head+24,137,159,10);
    for (int S : {-1,1})
    {
        Gantry.Box(Navy,-181,Cab+S*65,Head-29,120,6,79);
        Gantry.Box(Navy,-240,Cab+S*32,Head-29,5,6,75);
        Gantry.Box(Navy,-242,Cab+S*59,Head-28,7,7,78);
        Gantry.Box(Navy,-241,Cab,Head-29+S*35,5,135,5);
    }
    Gantry.Cylinder(Navy,-184,Cab-29,Head+48,6,47);
    Gantry.Cylinder(Cream,-184,Cab-29,Head+68,12,11);

    FAssembly Motor(*this);
    Motor.Box(Navy,0,0,Head+12,212,176,25);
    Motor.Box(0xF5A720,0,0,Head+39,183,148,52);
    Motor.Box(Red,0,0,Head+65,143,103,10);
    Motor.Box(Navy,-91,0,Head+36,7,108,27);
    for (int I=-3; I<=3; ++I)
        Motor.Box(Iron,-97,I*13,Head+36,5,6,19);
    for (int S : {-1,1})
    {
        Motor.Box(Gold,S*103,0,Head-14,35,142,58);
        for (int End : {-1,1})
        {
            Motor.Cylinder(Navy,119*S,End*47,Head+3,42,22,FRotator(90,0,0));
            Motor.Cylinder(0xB7C7BF,129*S,End*47,Head+3,17,7,FRotator(90,0,0));
            Motor.Box(Cream,118*S,End*48,Head-31,10,19,10);
        }
    }
    Truck = Motor.Body;
    FAssembly Lift(*this);
    Lift.Box(Navy,0,0,15,145,202,26);
    Lift.Box(Gold,0,0,27,168,250,27);
    Lift.Box(Navy,0,0,44,74,145,12);
    for (int I=0; I<10; ++I)
        Lift.Part(false, Rubber, {-85.0, -110.0+I*24.0, 27.0}, {3,13,25}, FRotator(0,0,-28));
    for (int X : {-1,1})
    for (int Y : {-1,1}) Lift.Box(Red,70*X,116*Y,12,23,21,24);
    Grab = Lift.Body;
    FAssembly Cable(*this);
    for (int X : {-1,1})
    for (int Y : {-1,1}) Cable.Box(Navy,42*X,51*Y,-50,5,5,100);
    Ropes = Cable.Body;
    FAssembly Cursor(*this,true,false);
    for (int Side : {-1,1})
    {
        Cursor.Box(Cream,Side*101,0,17,10,275,9);
        Cursor.Box(Cream,0,Side*135,17,208,10,9);
    }
    Pointer = Cursor.Body;

    FAssembly Gate(*this, true, false);
    Barricade = Gate.Body;
    Gate.Box(Cream, -154, 0, 49, 12, 247, 26);
    for (int I = -2; I <= 2; ++I)
        Gate.Part(false, Red, {-154., I*47., 49.}, {14., 24., 28.}, FRotator(0,0,-22));
    for (int S : {-1,1})
    {
        Gate.Box(Navy, -154, S*117, 41, 18, 19, 67);
        Gate.Cylinder(Gold, -154, S*117, 79, 16, 11);
    }
    Barricade->SetActorHiddenInGame(true);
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
    Bin.Box(Navy,-83,0,0,6,101,63);
    for (int I=0; I<Color; ++I) Bin.Box(Cream,-87, (I-(Color-1)*0.5)*16,0,5,9,36);
    Bin.Box(Cream,-82,-87,27,6,38,28);
    Bin.Box(0xF9D79A,-84,97,-33,6,16,16);
    for (int I=0; I<4; ++I) Bin.Box(Navy,-86,-99+I*8,27,4,3,18);
    for (int J=-6; J<=6; ++J)
        Bin.Box(Hull,0,J*17,61,126,9,4);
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
    if (Game.Board().Bays() != Count || Game.Board().Depth != Depth)
    {
        for (int I=RigStart; I<Scenery.Num(); ++I)
            if (IsValid(Scenery[I])) Scenery[I]->Destroy();
        Scenery.SetNum(RigStart);
        Count = Game.Board().Bays();
        Depth = Game.Board().Depth;
        EndY = (Count-1) * Span * .5 + 255;
        Travel = 17 + Depth * Height + 72;
        Head = Travel + 193;
        Lighthouse->SetActorLocation({0.,80.*(Count-3),0.});
        for (int I = 0; I < 3; ++I)
            Lamps[I]->SetWorldLocation({-262., (I-1)*EndY*.63, Head-112.});
        Lamps[7]->SetWorldLocation({-275.,31.-EndY,Head-32.});
        MarkerAt[1].Y = 1095.+55.*(Count-3);
        Traffic();
        Quay();
        Crane();
    }
    Deck();
    for (int I=0; I<Count; ++I)
        for (int H=0; H<Game.Board().Height(Game.State,I); ++H)
        {
            auto* Bin = Freight(Game.Board().At(Game.State,I,H));
            Bin->SetActorLocation(CargoAt(I,H,Count));
            Crates.Add(Bin);
        }
    CurrentY = CargoAt(0,0,Count).Y;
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
    if (!Reduced) Seconds += Dt;
    // Keep the entire gantry in view. Tall boards need more headroom and
    // the five-bay layout needs more horizontal room, especially on 4:3.
    const double Bearing = FMath::DegreesToRadians(Angle);
    const double Elevation = FMath::DegreesToRadians(27.5);
    const double Vertical = (Head+342.0)/.69;
    const double Horizontal = (EndY+139.0)*2.0/.83;
    const double SpanAtFocus = FMath::Max(Horizontal, Vertical * Aspect) *
        (1.0 + FMath::Max(0.0, FMath::Abs(Angle)-12.0) * .009);
    const double Distance = SpanAtFocus / (2 * FMath::Tan(FMath::DegreesToRadians(17.0)));
    const double Radius = Distance * FMath::Cos(Elevation);
    const FVector Focus(0,0,Head*.5-108);
    const FVector At = Focus + FVector(-Radius*FMath::Cos(Bearing), Radius*FMath::Sin(Bearing),
        Distance*FMath::Sin(Elevation));
    View->SetActorLocationAndRotation(At,(Focus-At).Rotation());
    if (!Reduced && Dt > 0) Traffic();
    const double Limit = Travel+Height*.5;
    double HookZ = Limit;
    if (Busy() && Moving)
    {
        Progress = Reduced && Dt > 0 ? 1.0 : FMath::Min(1.0, Progress+Dt/1.14);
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
    Barricade->SetActorHiddenInGame(Closed<0 || Busy());
    if (Closed>=0) Barricade->SetActorLocation({0,CargoAt(Closed,0,Count).Y,0});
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
