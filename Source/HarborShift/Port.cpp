#include "Port.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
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
            // Metallic fraction, roughness, salt exposure. Paint and rubber are
            // dielectrics. Bare tracks and coupling pins catch the working lights.
            const FLinearColor Finish = RGB==Zinc ? FLinearColor(.94f,.31f,.54f) :
                RGB==Iron || RGB==0xB7C7BF ? FLinearColor(.85f,.38f,.76f) :
                RGB==Glass ? FLinearColor(0,.15f,.12f) :
                RGB==Rubber ? FLinearColor(0,.86f,.22f) :
                RGB==Cream ? FLinearColor(0,.53f,.07f) :
                RGB==Navy ? FLinearColor(0,.43f,.27f) :
                RGB==0xB2BFB7 || RGB==0x748990 ? FLinearColor(0,.82f,.39f) :
                FLinearColor(0,.47f,.61f);
            Tint->SetVectorParameterValue(TEXT("Finish"), Finish);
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
    Lens->PostProcessSettings.AutoExposureBias = -0.24f;
    Lens->PostProcessSettings.bOverride_ScreenSpaceReflectionIntensity = true;
    Lens->PostProcessSettings.ScreenSpaceReflectionIntensity = 53.f;
    Lens->PostProcessSettings.bOverride_ScreenSpaceReflectionMaxRoughness = true;
    Lens->PostProcessSettings.ScreenSpaceReflectionMaxRoughness = .46f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionIntensity = true;
    Lens->PostProcessSettings.AmbientOcclusionIntensity = .83f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionRadius = true;
    Lens->PostProcessSettings.AmbientOcclusionRadius = 86.f;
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
        Key->SetForwardShadingPriority(Shadows ? 1 : 0);
        Key->SetDynamicShadowDistanceMovableLight(6000.0f);
        Source->SetActorRotation(Direction);
        Scenery.Add(Source);
    };
    Directional(0, FRotator(-51, 36, 0), true);
    Directional(1, FRotator(-25, -124, 0), false);
    Directional(2, FRotator(-20, -32, 0), false);
    Directional(3, FRotator(23, 12, 0), false);

    // Keep sea mist behind the working area. The start plane follows the lens.
    auto* Bank = World->SpawnActor<AActor>();
    Haze = NewObject<UExponentialHeightFogComponent>(Bank);
    Bank->SetRootComponent(Haze);
    Bank->AddInstanceComponent(Haze);
    Haze->SetMobility(EComponentMobility::Movable);
    Haze->RegisterComponent();
    Haze->SetFogHeightFalloff(.28f);
    Haze->SetFogMaxOpacity(.49f);
    Scenery.Add(Bank);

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
    SetLight(false,false);
}

void FPort::SetLight(bool NightWatch, bool Dawn)
{
    Night = NightWatch;
    Balance = Dawn;
    Haze->SetFogInscatteringColor(Ink(Balance ? 0xECB999 : Night ? 0x3D6387 : 0xA7BEC6));
    Haze->SetFogDensity(Balance ? .122f : .087f);
    const uint32 Sunrise[] = {0xFFD398, 0xF5C2B2, 0xB7D0F9, 0xFFDEC4};
    const float DawnLux[] = {5.4f, 2.7f, 1.52f, .49f};
    Sun[0]->GetOwner()->SetActorRotation(Balance?FRotator(-32,53,0):FRotator(-51,36,0));
    const uint32 Daylight[] = {0xFFE2BE, 0xB6D7FF, 0xD5EDFF, 0xACF5E9};
    const uint32 Moonlight[] = {0x78ABFF, 0x69A1FD, 0xA7BEFD, 0x69BAEA};
    const float DayLux[] = {5.55f, 2.62f, 1.61f, .42f};
    const float NightLux[] = {1.24f, 1.53f, .54f, .19f};
    for (int I = 0; I < 4; ++I)
    {
        Sun[I]->SetIntensity(Balance ? DawnLux[I] : Night ? NightLux[I] : DayLux[I]);
        Sun[I]->SetLightColor(Ink(Balance ? Sunrise[I] : Night ? Moonlight[I] : Daylight[I]));
    }
    for (auto* Lamp : Lamps) Lamp->SetVisibility(Night || Balance);
    const uint32 DawnWater[] = {0x2F5A70, 0xD7886A, 0xFFE1AC};
    const uint32 DayWater[] = {0x245B63, 0x448892, 0x91C9C5};
    const uint32 NightWater[] = {0x245867, 0x4C8CA0, 0x9CC8E1};
    for (int I = 0; I < 3; ++I)
        if (auto* Tint = Cast<UMaterialInstanceDynamic>(Sea->GetMaterial(I)))
            Tint->SetVectorParameterValue(TEXT("Color"), Ink(Balance ? DawnWater[I] : Night ? NightWater[I] : DayWater[I]));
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
        for (int End : {-1,1})
        {
            Land.Cylinder(Zinc,-363,Y+End*19,-64,6,5,FRotator(90,0,0));
            Land.Cylinder(Zinc,-363,Y+End*19,-129,6,5,FRotator(90,0,0));
            Land.Box(Rubber,-326,Y+End*43,-100,4,3,118);
        }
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
    const uint32 Enamel = Balance ? 0xCC482E : 0xEAA329;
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
            Gantry.Beam(Enamel,Base,Tip,47);
            Gantry.Beam(Navy,Base,FMath::Lerp(Base,Tip,.16),50);
            for (int K : {1,3,5})
                Gantry.Beam(Enamel,FMath::Lerp(Base,Tip,.023*K),FMath::Lerp(Base,Tip,.023*(K+1)),51.2);
            Gantry.Beam(Enamel,FMath::Lerp(Base,Tip,.51),{Front*54.0,Y-S*139.0,Head-9},14);
        }
        Gantry.Box(Enamel,0,Y,Head*.45,309,39,26);
        Gantry.Box(Navy,0,Y,63,469,69,34);
        Gantry.Box(Navy,0,Y,Head-12,203,100,74);
        Gantry.Box(Enamel,0,Y,Head+4,205,101,28);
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
        Gantry.Box(Enamel,S*59,0,Head,42,2*EndY+157,55);
        Gantry.Box(Navy,S*59,0,Head+32,42,2*EndY+157,10);
        Gantry.Box(Balance?0xBC3D32:0xE08A23,S*81,0,Head-6,5,2*EndY,25);
        Gantry.Box(Enamel,S*84,0,Head+51,5,2*EndY,5);
        const int Panels = Count*4+3;
        const double Width = 2*EndY/Panels;
        for (int I=0; I<Panels; ++I)
        {
            const double Y = -EndY+Width*(I+.5);
            Gantry.Box(Enamel,S*84,Y,Head+41,5,5,24);
            Gantry.Box(Iron,S*86,Y-14,Head-4,5,8,47);
            Gantry.Box(Zinc,S*89,Y-14,Head+11,4,5,6);
            Gantry.Box(Zinc,S*89,Y-14,Head-18,4,5,6);
            Gantry.Box(Iron,S*54,Y,Head+38,12,Width-3,3);
            // The travelling cable hangs in scallops behind the front brace.
            if (S>0)
            {
                const double Drape = (I%2?25.:19.);
                for (int K=0; K<6; ++K)
                {
                    const auto Bend = [&](int Step)
                    {
                        const double T = Step/6.;
                        return FVector(89.,Y+Width*(T-.5),Head-27.-Drape*4.*T*(1.-T));
                    };
                    Gantry.Beam(Rubber,Bend(K),Bend(K+1),3.);
                }
            }
            Gantry.Part(false,Balance?0xFF9363:0xF9B131,{S*84.0,Y,Head-3},{4,7,37},FRotator(0,0,I%2?34:-34));
        }
    }

    // The operator stays in a glazed cabin at the left shoulder. Only the
    // carriage and spreader move, keeping the opening above the board clear.
    const double Cab = -EndY+31;
    Gantry.Box(Navy,-179,Cab,Head-108,146,153,16);
    Gantry.Box(Enamel,-179,Cab,Head-82,119,135,40);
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
    Gantry.Beam(Navy,{-246,Cab-10,Head-56},{-246,Cab+20,Head-22},4);
    Gantry.Beam(Iron,{-246,Cab+9,Head-29},{-246,Cab+34,Head-19},3);
    for (int I=0; I<6; ++I)
    {
        Gantry.Box(Iron,-242,Cab-46+I*6,Head-82,5,3,18);
        Gantry.Box(Zinc,-243,Cab+20+I*5,Head-88,4,2,9);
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
    for (int Y : {-1,1})
    {
        Cable.Cylinder(Iron,42*X,51*Y,-50,5,100);
        Cable.Cylinder(Navy,42*X,66*Y,-50,3,100);
        Lift.Cylinder(Iron,42*X,58*Y,42,19,12,FRotator(90,0,0));
        Lift.Cylinder(Zinc,50*X,58*Y,42,7,5,FRotator(90,0,0));
    }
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

// A brass sheave, a sliding iron mass and a pair of white witnesses make
// the extra state legible in the world as well as on the HUD. The winch is
// mounted outboard of the right support so it never covers a container.
void FPort::Winch()
{
    constexpr uint32 Brass = 0xFF9C2E;
    constexpr uint32 Dark = 0x152338;
    constexpr uint32 Mint = 0x68F5DB;
    const double Y = EndY + 12;
    FAssembly Frame(*this);
    Frame.Box(Dark,-282,Y,Head*.5,38,151,Head-60);
    Frame.Box(0x29354E,-303,Y,Head*.5,8,121,Head-89);
    Frame.Box(Dark,-289,Y,35,111,186,37);
    Frame.Box(Brass,-300,Y,56,110,183,12);
    for (int S : {-1,1})
    {
        Frame.Box(Brass,-302,Y+S*72,Head*.5,16,10,Head-79);
        Frame.Beam(Dark,{-265.,Y+S*56.,Head-69.},{-58.,Y+S*39.,Head+8.},28);
        Frame.Box(Zinc,-312,Y-24+S*32,Head*.5-13,8,6,Head-124);
    }
    for (int I=0; I<7; ++I)
    {
        Frame.Box(Cream,-313,Y+41,WeightZ(I),9,I%3?28:42,7);
        Frame.Box(Dark,-318,Y+58,WeightZ(I),6,4,7);
    }

    FAssembly Wheel(*this);
    Pulley = Wheel.Body;
    const FRotator Axis(90,0,0);
    Wheel.Cylinder(Dark,0,0,0,139,47,Axis);
    Wheel.Cylinder(Brass,-18,0,0,124,28,Axis);
    Wheel.Cylinder(0x854031,-31,0,0,96,7,Axis);
    for (int I=0; I<12; ++I)
    {
        const double A = I*UE_PI/6.;
        const double C = FMath::Cos(A), S = FMath::Sin(A);
        Wheel.Part(0,Brass,{-16,65*C,65*S},{31,17,14},FRotator(0,0,-30.*I));
        if (I%2 == 0) Wheel.Beam(Brass,{-36.,0.,0.},{-36.,52*C,52*S},11);
        Wheel.Cylinder(Cream,-35,54*C,54*S,6,5,Axis);
    }
    Wheel.Cylinder(Dark,-40,0,0,41,20,Axis);
    Wheel.Cylinder(Brass,-52,0,0,26,9,Axis);
    Wheel.Cylinder(Cream,-58,0,0,14,7,Axis);
    Pulley->SetActorLocation({-330.,Y+19.,Head-56.});

    FAssembly Block(*this);
    Weight = Block.Body;
    Block.Box(Dark,0,0,0,65,99,53);
    Block.Box(Brass,-5,0,0,69,104,33);
    for (int I=-1; I<=1; ++I)
        Block.Part(0,Dark,{-41.,I*27.,0.},{4,11,30},FRotator(0,0,-27));
    for (int S : {-1,1}) Block.Box(Cream,-39,S*46,0,6,6,20);
    Block.Beam(Cream,{-8.,-24.,27.},{-8.,0.,43.},7);
    Block.Beam(Cream,{-8.,24.,27.},{-8.,0.,43.},7);
    FAssembly Cable(*this);
    Chain = Cable.Body;
    for (int I : {-1,1}) Cable.Box(I>0?Zinc:Dark,0,I*4,50,5,4,100);
    FAssembly MarkerFlag(*this);
    GoalFlag = MarkerFlag.Body;
    MarkerFlag.Box(Dark,0,0,0,31,51,46);
    MarkerFlag.Box(Mint,-18,0,0,12,43,33);
    MarkerFlag.Beam(Dark,{-26.,-8.,0.},{-26.,0.,-7.},5);
    MarkerFlag.Beam(Dark,{-26.,0.,-7.},{-26.,12.,8.},5);

    // A streak of low sun on the channel, picked out by the wave ribbons.
    for (int I=0; I<5; ++I)
    {
        auto* Pool = NewObject<UPointLightComponent>(Frame.Body);
        Frame.Body->AddInstanceComponent(Pool);
        Pool->SetupAttachment(Frame.Body->GetRootComponent());
        Pool->SetMobility(EComponentMobility::Movable);
        Pool->SetIntensityUnits(ELightUnits::Candelas);
        Pool->SetIntensity(42.f);
        Pool->SetAttenuationRadius(645.f);
        Pool->SetSourceRadius(100.f);
        Pool->SetLightColor(Ink(0xFF7836));
        Pool->SetCastShadows(false);
        Pool->SetRelativeLocation({-645.+I*482.,-EndY-310.-I*15.,Waterline+260.});
        Pool->RegisterComponent();
    }
    // Gulls bank together over the channel. The wing tips follow a slower
    // cycle than the lift and stop completely with reduced motion enabled.
    for (int I=0; I<3; ++I)
    for (int S : {-1,1})
    {
        FAssembly Wing(*this,true,false);
        Wings[I][(S+1)/2] = Wing.Body;
        Wing.Beam(Cream,{0.,0.,0.},{S*32.,-4.,12.},7);
        Wing.Beam(Cream,{S*32.,-4.,12.},{S*57.,-16.,3.},6);
        Wing.Beam(Dark,{S*57.,-16.,3.},{S*67.,-22.,-2.},4);
        if (S>0)
        {
            Wing.Box(Cream,0,0,0,9,38,10);
            Wing.Box(Brass,0,20,0,6,10,4);
        }
    }
}

void FPort::UpdateWinch()
{
    const double T = Ease((Progress-.42)/.26);
    const double N = PreviousNotch + (Notch-PreviousNotch)*T;
    const double Y = EndY+12;
    const double Z = WeightZ(N);
    Weight->SetActorLocation({-341.,Y-27.,Z});
    Chain->SetActorLocation({-335.,Y-27.,Z+35.});
    Chain->SetActorScale3D({1.,1.,(Head-56.-Z-35.)/100.});
    Pulley->SetActorRotation(FRotator(0,0,Z*180./(UE_PI*61.)));
    GoalFlag->SetActorLocation({-332.,Y+69.,WeightZ(TargetNotch)});
    const double Along = FMath::Fmod(Seconds*92. + 1440.,3940.)-1970.;
    for (int J=0; J<3; ++J)
    {
        const double Fly = FMath::Sin(Seconds*4.+J*1.7)*12.;
        const FVector At{790.+101.*J+65.*FMath::Sin(Seconds*.28),Along+J*143.,59.+21.*FMath::Cos(Seconds*.55+J)};
        for (int I=0; I<2; ++I)
            Wings[J][I]->SetActorLocationAndRotation(At,FRotator((I?1:-1)*Fly,0,0));
    }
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
    // Corner castings, inspection stencils and oxidation under the locking rail.
    for (int End : {-1,1})
    {
        Bin.Box(Hull,-82,End*111,0,4,5,110);
        Bin.Box(Zinc,-84,End*111,45,5,7,4);
        Bin.Box(Navy,-84,End*113,-45,5,8,3);
        Bin.Box(Navy,-82,End*89,60,8,39,2);
        for (int Hinge : {-1,1})
        {
            Bin.Box(Iron,-81,End*122,Hinge*35,6,11,8);
            Bin.Box(Rubber,-85,End*122,Hinge*55,3,8,5);
        }
    }
    for (int I=0; I<5; ++I) Bin.Box(Cream,-83,85,32-I*5,3,33-(I%3)*6,2);
    Bin.Box(0x834A35,-83,60,-45,3,41,2);
    Bin.Box(0x85402C,-83,-95,-47,3,31,2);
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
    PreviousNotch = Notch = Game.Notch;
    TargetNotch = Game.Balance ? Harbor::Assignments[Game.Level].Target : 0;
    if (Game.Board().Bays() != Count || Game.Board().Depth != Depth || BuiltWinch != Balance)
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
        BuiltWinch = Balance;
        if (Balance) Winch();
    }
    if (Balance) UpdateWinch();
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
    PreviousNotch = Notch;
    Notch = Game.Notch;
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
    const double Vertical = (Head+342.0)/.624;
    const double Horizontal = (EndY+155.0)*2.0/.82;
    const double SpanAtFocus = FMath::Max(Horizontal, Vertical * Aspect) *
        (1.0 + FMath::Max(0.0, FMath::Abs(Angle)-12.0) * .009);
    const double Distance = SpanAtFocus / (2 * FMath::Tan(FMath::DegreesToRadians(17.0)));
    const double Radius = Distance * FMath::Cos(Elevation);
    const FVector Focus(0,0,Head*.5-64);
    const FVector At = Focus + FVector(-Radius*FMath::Cos(Bearing), Radius*FMath::Sin(Bearing),
        Distance*FMath::Sin(Elevation));
    View->SetActorLocationAndRotation(At,(Focus-At).Rotation());
    const float ClearDistance = float(Distance+170.);
    if (!FMath::IsNearlyEqual(Haze->StartDistance,ClearDistance,1.f))
        Haze->SetStartDistance(ClearDistance);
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
    if (Balance) UpdateWinch();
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
