#include "Port.h"

#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Tide
{
// The water patch covers every camera angle, with a matching flat plane
// below its distant edges. Only positions and normals change after startup.
constexpr int Rows = 97;
constexpr int Columns = 109;
constexpr int Strips = 360;
constexpr int Pairs = 6;
constexpr double Interval = 1.0 / 30.0;

TArray<int32> Grid(int32 R, int32 C)
{
    TArray<int32> Index;
    Index.Reserve((R - 1) * (C - 1) * 6);
    for (int32 I = 0; I + 1 < R; ++I)
    for (int32 J = 0; J + 1 < C; ++J)
    {
        const int32 V = I * C + J;
        Index.Append({V, V+1, V+C, V+C, V+1, V+C+1});
    }
    return Index;
}

TArray<int32> Ribbons()
{
    TArray<int32> Index;
    Index.Reserve(Strips * (Pairs - 1) * 6);
    for (int32 I = 0; I < Strips; ++I)
    for (int32 J = 0; J + 1 < Pairs; ++J)
    {
        const int32 V = 2 * (I * Pairs + J);
        Index.Append({V, V+2, V+1, V+2, V+3, V+1});
    }
    return Index;
}

// Return height in centimetres and the slope of three crossing wave trains.
double Surface(double X, double Y, double Time, FVector* Normal = nullptr)
{
    double A, B, C, U, V, W;
    FMath::SinCos(&A, &U, .018 * X + .004 * Y + .87 * Time);
    FMath::SinCos(&B, &V, .032 * X - .007 * Y - 1.18 * Time);
    FMath::SinCos(&C, &W, .009 * X + .021 * Y - .65 * Time);
    if (Normal)
    {
        // Slightly exaggerate the slope to keep reflected bands legible
        // behind dark container shadows.
        const double DX = .044 * U + .035 * V + .012 * W;
        const double DY = .010 * U - .008 * V + .027 * W;
        *Normal = FVector(-2.2 * DX, -2.2 * DY, 1).GetSafeNormal();
    }
    return FPort::Waterline + 2.45 * A + 1.1 * B + 1.3 * C;
}
}

void FPort::MakeSea(AActor* Parent)
{
    Sea = NewObject<UProceduralMeshComponent>(Parent);
    Parent->AddInstanceComponent(Sea);
    Sea->SetupAttachment(Parent->GetRootComponent());
    Sea->SetMobility(EComponentMobility::Movable);
    Sea->SetCanEverAffectNavigation(false);
    Sea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sea->SetCastShadow(false);

    const uint32 Colors[] = {0x107F8A, 0x37A3A6, 0x96E4D5};
    for (int I = 0; I < 3; ++I)
    {
        auto* Tint = UMaterialInstanceDynamic::Create(Surface, Sea);
        Tint->SetVectorParameterValue(TEXT("Color"), Ink(Colors[I]));
        Tint->SetVectorParameterValue(TEXT("Finish"), I ? FLinearColor(0,.31f,0) : FLinearColor(0,.26f,-1));
        Sea->SetMaterial(I, Tint);
    }
    Waves.SetNum(Tide::Rows * Tide::Columns);
    Slopes.SetNum(Waves.Num());
    for (auto& Strip : Glints) Strip.SetNum(2 * Tide::Strips * Tide::Pairs);
    Ripples();
    Sea->RegisterComponent();
}

void FPort::Ripples()
{
    const bool First = LastTide < 0;
    if (!First && Seconds - LastTide < Tide::Interval) return;
    LastTide = Seconds;
    if (auto* Water = Cast<UMaterialInstanceDynamic>(Sea->GetMaterial(0)))
        Water->SetScalarParameterValue(TEXT("WaterSeconds"),float(Seconds));
    using namespace Tide;
    for (int I = 0; I < Rows; ++I)
    for (int J = 0; J < Columns; ++J)
    {
        const double X = -1800 + 56.0 * I;
        const double Y = (J - Columns / 2) * 76.0;
        const int K = I * Columns + J;
        Waves[K] = {X, Y, Tide::Surface(X, Y, Seconds, &Slopes[K])};
    }

    // Long broken streaks follow the wave height. Each has an independent
    // phase, width and speed, so the water can also be frozen on any frame.
    FRandomStream Seed(3901);
    for (int Layer = 0; Layer < 2; ++Layer)
    for (int I = 0; I < Strips; ++I)
    {
        const double Phase = Seed.FRandRange(0, 6.28f);
        const double Drift = Seconds * Seed.FRandRange(.45f, 1.15f) + Phase;
        const double Bright = .5 + .5 * FMath::Cos(Drift * 1.74);
        const double X = Seed.FRandRange(-910, 2780) + 10 * FMath::Sin(Drift * .8);
        const bool DawnBand = Balance && I % 3 == 0;
        const double Y = (DawnBand ? -EndY-369.+Seed.FRandRange(-239,239) : Seed.FRandRange(-2650, 2650))
            + 38 * FMath::Cos(Drift * .42);
        const double Band = Seed.FRandRange(1.7f, 5.f) * (.22 + .78 * Bright) * (DawnBand ? 2.2 : 1.);
        const double Len = Seed.FRandRange(21, 100) * (Layer ? .6 : 1.2) * (.75 + Bright * .5);
        for (int J = 0; J < Pairs; ++J)
        {
            const double T = double(J) / (Pairs - 1);
            const double Offset = T * Len;
            const double U = X + 3.2 * FMath::Sin(T * 4.7 + Drift) + Offset * .055;
            const double V = Y + Offset;
            const double W = (.08 + T * (1 - T) * 3.68) * Band * (Layer ? .55 : 1.0);
            const double Z = Tide::Surface(U, V, Seconds) + 2.7 + Layer * .6;
            const int K = 2 * (I * Pairs + J);
            Glints[Layer][K] = {U-W, V, Z};
            Glints[Layer][K+1] = {U+W, V, Z};
        }
    }

    if (First)
    {
        TArray<FVector2D> UV;
        UV.Reserve(Waves.Num());
        for (int I=0; I<Rows; ++I)
            for (int J=0; J<Columns; ++J)
                UV.Emplace(double(I)/(Rows-1),double(J)/(Columns-1));
        Sea->CreateMeshSection(0, Waves, Grid(Rows, Columns), Slopes, UV, {}, {}, false);
        const auto Index = Ribbons();
        for (int I = 0; I < 2; ++I)
            Sea->CreateMeshSection(I+1, Glints[I], Index, {}, {}, {}, {}, false);
    }
    else
    {
        Sea->UpdateMeshSection(0, Waves, Slopes, {}, {}, {});
        for (int I = 0; I < 2; ++I)
            Sea->UpdateMeshSection(I+1, Glints[I], {}, {}, {}, {});
    }
}

void FPort::Traffic()
{
    Ripples();

    // Tangent heading keeps the bow and the wake aligned through a turn.
    const double Phase = .069 * Seconds + .35;
    const double X = 866 - 126 * FMath::Cos(Phase);
    const double Y = 753 * FMath::Sin(Phase);
    const double Heading = FMath::RadiansToDegrees(
        FMath::Atan2(-126 * FMath::Sin(Phase), 753 * FMath::Cos(Phase)));
    const double Water = Tide::Surface(X, Y, Seconds);
    const double Pitch = 1.15 * FMath::Sin(1.38 * Seconds);
    const double Roll = 1.56 * FMath::Cos(1.75 * Seconds);
    Tugboat->SetActorLocationAndRotation({X, Y, Water + Pitch},
        FRotator(Pitch, Heading, Roll));
    Foam->SetActorLocationAndRotation({X, Y, Waterline + 6.5}, FRotator(0, Heading, 0));
    Foam->SetActorScale3D({1.0 + .035 * FMath::Sin(Seconds*1.1),
        .67 + .33 * FMath::Abs(FMath::Cos(Phase)) + .065 * FMath::Cos(Seconds*2.7), 1.0});

    for (int I = 0; I < 2; ++I)
    {
        const auto& P = MarkerAt[I];
        Marker[I]->SetActorLocationAndRotation(
            {P.X, P.Y, Tide::Surface(P.X, P.Y, Seconds) + 2.8 * FMath::Cos(2*Seconds + I)},
            FRotator(3*FMath::Cos(1.68*Seconds+I), 8, 2*FMath::Sin(1.34*Seconds-I)));
    }
    Launch->SetActorLocationAndRotation(
        {1250.0, -873 - 93*FMath::Max(0,Count-3) + 24*FMath::Sin(.17*Seconds), Waterline + 3*FMath::Cos(1.7*Seconds)},
        FRotator(1.4*FMath::Sin(1.4*Seconds), -21 + 2*FMath::Sin(.51*Seconds), 1.3*FMath::Cos(1.9*Seconds)));
}
