#include "HarborHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Internationalization/Culture.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"
#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#endif

namespace
{
constexpr uint32 Night = 0x0C2732;
constexpr uint32 Raised = 0x234D58;
constexpr uint32 White = 0xFFF9E6;
constexpr uint32 Sand = 0xFFCA45;
constexpr uint32 Mist = 0xB4D9D7;
constexpr int Shifts = static_cast<int>(Harbor::Schedule.size());
}

AHarborHUD::AHarborHUD()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Drum(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    BoxAsset = Cube.Object;
    CylinderAsset = Drum.Object;
    MaterialAsset = Surface.Object;
}

FString AHarborHUD::T(const TCHAR* SK, const TCHAR* EN) const
{
    return Slovak ? FString(SK) : FString(EN);
}

void AHarborHUD::BeginPlay()
{
    Super::BeginPlay();
    PlayerOwner->bShowMouseCursor = true;
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PlayerOwner->SetInputMode(Mode);
    Slovak = FInternationalization::Get().GetCurrentCulture()->GetTwoLetterISOLanguageName() == TEXT("sk");
    Port.Cube = BoxAsset;
    Port.Drum = CylinderAsset;
    Port.Surface = MaterialAsset;
    Port.Init(PlayerOwner);
    int First = 1;
    FParse::Value(FCommandLine::Get(),TEXT("Shift="),First);
    Load(FMath::Clamp(First-1, 0, Shifts-1));
    Port.Update(0, Angle, -1, 1.6);
}

void AHarborHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Reason != EEndPlayReason::Quit && Reason != EEndPlayReason::LevelTransition) Port.Cleanup();
    Super::EndPlay(Reason);
}

FString AHarborHUD::RecordName() const
{
    return FString::Printf(TEXT("Shift%02d"), Game.Level + 1);
}

void AHarborHUD::Load(int Number, int NewVariation)
{
    if (Number < 0 || Number >= Shifts) return;
    Game.Load(Number, static_cast<unsigned>(NewVariation));
    Variation = NewVariation;
    Source = -1;
    Advice = {};
    Best = 0;
    if (!Variation) GConfig->GetInt(TEXT("HarborShift.Records"), *RecordName(), Best, GGameUserSettingsIni);
    DidSave = false;
    Flash = 0;
    Auto = false;
    Paused = false;
    Port.Rebuild(Game);
    UE_LOG(LogTemp, Display, TEXT("Harbor ready. Shift %d, par %d, %d bays"), Game.Level+1, Game.Par, Game.Board().Bays());
}

void AHarborHUD::SaveResult()
{
    if (DidSave) return;
    DidSave = true;
    if (!Auto && !Variation && (!Best || Best>Game.Turns()))
    {
        Best = Game.Turns();
        GConfig->SetInt(TEXT("HarborShift.Records"), *RecordName(), Best, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    UE_LOG(LogTemp, Display, TEXT("Shift complete. Moves %d, optimum %d"), Game.Turns(), Game.Par);
}

void AHarborHUD::Notice(FString Line)
{
    Flash = 2.3;
    Message = MoveTemp(Line);
}

void AHarborHUD::Select(int Bay)
{
    if (!Game.Board().IsBay(Bay) || Port.Busy() || Game.Done() || Paused || Auto) return;
    if (Source == Bay) { Source = -1; Advice = {}; Flash=0; return; }
    if (Source == -1)
    {
        if (!Game.Board().Height(Game.State,Bay))
            Notice(T(TEXT("Tento stoh je prázdny."),TEXT("Pick a stack with cargo.")));
        else { Source = Bay; Advice = {}; Flash = 0; }
    }
    else Transfer({Source,Bay});
}

void AHarborHUD::Transfer(Harbor::Move M)
{
    if (Port.Busy() || Paused || Game.Done()) return;
    if (!Game.Lift(M)) { Notice(T(TEXT("Tu už nie je miesto."), TEXT("That stack is full."))); return; }
    Port.BeginTransfer(Game,M);
    Source = -1;
    Advice = {};
    Flash = 0;
    Autowait = .52;
}

void AHarborHUD::Back()
{
    if (Port.Busy() || Paused || Auto) return;
    const auto Return = Game.Undo();
    if (Return.Valid()) Port.BeginTransfer(Game,Return);
    Source = -1;
    DidSave = false;
    Advice = {};
    Flash = 0;
}

void AHarborHUD::Hint()
{
    if (Port.Busy() || Game.Done() || Paused || Auto) return;
    Advice = Game.Hint().Next;
    Source = Advice.From;
    Flash = 0;
}

void AHarborHUD::Input(double Dt)
{
    const auto Pressed = [this](const FKey& Key){ return PlayerOwner->WasInputKeyJustPressed(Key); };
    if (Pressed(EKeys::Escape) || Pressed(EKeys::P)) { Paused = !Paused; return; }
    if (Paused) return;
    if (Pressed(EKeys::R)) { Load(Game.Level,Variation); return; }
    if (Pressed(EKeys::Left)) { Load(Game.Level-1); return; }
    if (Pressed(EKeys::Right)) { Load(Game.Level+1); return; }
    if (Pressed(EKeys::L)) Slovak = !Slovak;
    if (Pressed(EKeys::C)) Angle = -13;
    if (PlayerOwner->IsInputKeyDown(EKeys::Q)) Angle -= 32*Dt;
    if (PlayerOwner->IsInputKeyDown(EKeys::E)) Angle += 32*Dt;
    Angle = FMath::Clamp(Angle,-32.0,32.0);
    if (Port.Busy()) return;
    if (Auto && !Game.Done())
    {
        Autowait -= Dt;
        if (Autowait<=0) Transfer(Game.Hint().Next);
        return;
    }
    if (Pressed(EKeys::Z)) Back();
    if (Pressed(EKeys::H)) Hint();
    if (Pressed(EKeys::Enter) || Pressed(EKeys::SpaceBar))
    {
        if (Game.Done()) { Load((Game.Level+1)%Shifts); return; }
        if (Advice.Valid()) Transfer(Advice);
    }
    if (Pressed(EKeys::RightMouseButton)) { Source = -1; Advice = {}; }
    const FKey Numbers[] = {EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    for (int I=0; I<Game.Board().Bays(); ++I)
        if (Pressed(Numbers[I])) Select(I);
}

bool AHarborHUD::Hit(float X,float Y,float W,float H) const
{
    return Mouse.X >= X && Mouse.X < X+W && Mouse.Y >= Y && Mouse.Y < Y+H;
}

void AHarborHUD::Solid(float X, float Y, float W, float H, uint32 RGB, float Alpha)
{
    FLinearColor Color = FPort::Ink(RGB);
    Color.A = Alpha;
    DrawRect(Color, OriginX + X*Scale, OriginY + Y*Scale, W*Scale, H*Scale);
}

void AHarborHUD::Label(FString Value, float X, float Y, float Size, uint32 RGB, bool Center)
{
    auto* Font = GEngine->GetLargeFont();
    float Width = 0, Height = 0;
    GetTextSize(TEXT("Hg"),Width,Height,Font,1);
    const float TextScale = Size*Scale/FMath::Max(1.f,Height);
    GetTextSize(Value,Width,Height,Font,TextScale);
    DrawText(Value,FPort::Ink(RGB), OriginX+Scale*X-(Center?Width*.5f:0), OriginY+Scale*Y-Height*.5f,Font,TextScale);
}

bool AHarborHUD::Button(FString Title, float X, float Y, float W, bool Active, bool Enabled)
{
    const bool Hot = Enabled && Hit(X,Y,W,48);
    Solid(X,Y,W,48,Active ? Sand : Hot ? 0x3D6F73 : Raised,Enabled?1.f:.55f);
    Label(Title,X+W*.5f,Y+24,21,Active?Night:Enabled?White:Mist,true);
    if (Hot && Clicking) { Clicking = false; return true; }
    return false;
}

void AHarborHUD::MarkBays()
{
    const int Count = Game.Board().Bays();
    for (int I=0; I<Count; ++I)
    {
        const double Along = FPort::CargoAt(I,0,Count).Y;
        FVector2D Front, Top;
        const double Height = Game.Board().Height(Game.State,I)*FPort::Height;
        if (!PlayerOwner->ProjectWorldLocationToScreen({-294,Along,26},Front) ||
            !PlayerOwner->ProjectWorldLocationToScreen({0,Along,Height+38},Top)) continue;
        const float X = (Front.X-OriginX)/Scale;
        // Bay numbers must stay above the controls, even on a steep orbit.
        const float Y = FMath::Min(731.f,static_cast<float>((Front.Y-OriginY)/Scale));
        const float TX = (Top.X-OriginX)/Scale;
        const float TY = (Top.Y-OriginY)/Scale;
        const bool Target = Advice.To == I;
        const bool Hot = !Paused && !Game.Done() && !Port.Busy() && !Auto && (
            Hit(X-73,Y-23,146,49) ||
            (Mouse.Y>=TY && Mouse.Y<=Y && FMath::Abs(Mouse.X-FMath::Lerp(TX,X,
                FMath::Clamp((Mouse.Y-TY)/FMath::Max(1.f,Y-TY),0.0,1.0)))<77));
        Solid(X-69,Y-21,138,44,Target || Source==I ? Sand : Hot ? Raised : Night);
        Solid(X-64,Y-16,34,34,FPort::Paint[I==Count-1?0:I+1]);
        Label(FString::FromInt(I+1),X-47,Y,22,Night,true);
        const uint32 FontColor = Target || Source==I ? Night : White;
        if (I==Count-1)
            Label(T(TEXT("REZERVA"),TEXT("BUFFER")),X+17,Y,17,FontColor,true);
        else
            for (int J=0; J<=I; ++J)
                Solid(X+14+(J-I*0.5f)*13,Y-10,7,21,FontColor);
        if (Hot && Clicking) { Clicking=false; Select(I); }
    }
}

void AHarborHUD::Interface()
{
    Solid(24,22,386,76,Night);
    for (int I=0; I<3; ++I)
        Solid(45+I*15,42,10,37,Sand);
    Label(TEXT("HARBOR SHIFT"),106,55,33,White);
    Label(T(TEXT("NÁKLADNÝ PRÍSTAV"),TEXT("PORT OPERATIONS")),108,81,15,Mist);
    Solid(463,22,522,76,Night);
    Label(T(TEXT("ZMENA"),TEXT("SHIFT")),547,44,18,Mist,true);
    Label(FString::Printf(TEXT("%02d / %02d"),Game.Level+1,Shifts),547,76,29,White,true);
    Label(T(TEXT("ŤAHY"),TEXT("LIFTS")),698,44,18,Mist,true);
    Label(FString::FromInt(Game.Turns()),698,76,29,White,true);
    Label(T(TEXT("CIEĽ"),TEXT("PAR")),812,44,18,Mist,true);
    Label(FString::FromInt(Game.Par),812,76,29,Sand,true);
    Label(T(TEXT("REKORD"),TEXT("BEST")),924,44,18,Mist,true);
    Label(Best ? FString::FromInt(Best) : TEXT("–"),924,76,29,White,true);
    if (Button(TEXT("<"),1020,35,59,false,!Paused && Game.Level>0)) Load(Game.Level-1);
    if (Button(TEXT(">"),1088,35,59,false,!Paused && Game.Level<Shifts-1)) Load(Game.Level+1);
    if (Button(Slovak?TEXT("EN"):TEXT("SK"),1156,35,69)) Slovak=!Slovak;
    if (Button(T(TEXT("Menu"),TEXT("Menu")),1234,35,180,Paused)) Paused=!Paused;

    if (!Paused) MarkBays();
    const bool Free = !Port.Busy() && !Paused;
    Solid(24,772,1391,103,Night);
    FString Line;
    if (Flash>0) Line=Message;
    else if (Auto) Line=T(TEXT("Ukážka najkratšieho riešenia"), TEXT("Demonstrating a shortest solution"));
    else if (Port.Busy()) Line=T(TEXT("Presúvam náklad…"),TEXT("Moving freight…"));
    else if (Advice.Valid())
        Line = Slovak ? FString::Printf(TEXT("Presuň %d na %d. Enter potvrdí ťah."), Advice.From+1, Advice.To+1)
            : FString::Printf(TEXT("Move %d to %d. Press Enter to confirm."), Advice.From+1, Advice.To+1);
    else if (Source>=0)
        Line = T(TEXT("Vyber cieľ. Druhým kliknutím zrušíš výber."), TEXT("Choose a destination. Click the same stack to cancel."));
    else
        Line = T(TEXT("Zoraď kontajnery podľa pruhov. Vyber dva stohy."),TEXT("Match the stripes on the quay. Pick two stacks."));
    Label(Line,46,810,24,White);
    Label(T(TEXT("Myš alebo čísla 1 – 5     Q / E  pohľad     C  stred"), TEXT("Click or use 1 – 5     Q / E  orbit     C  centre")),47,847,19,Mist);
    if (Button(T(TEXT("Späť  Z"),TEXT("Undo  Z")),734,798,138,false,Free && Game.Turns()>0 && !Auto)) Back();
    if (Button(T(TEXT("Tip  H"),TEXT("Hint  H")),884,798,135,Advice.Valid(),Free && !Game.Done() && !Auto)) Hint();
    if (Button(T(TEXT("Odznova  R"),TEXT("Restart  R")),1030,798,168,false,!Paused)) Load(Game.Level,Variation);
    if (Button(Auto?T(TEXT("Zastaviť"),TEXT("Stop demo")):T(TEXT("Ukážka"),TEXT("Demo")),1210,798,181,Auto,!Paused))
    {
        const bool Play = !Auto;
        Load(Game.Level,Variation);
        Auto = Play;
        Autowait = .7;
    }
    if (!Paused && Game.Done() && !Port.Busy())
    {
        SaveResult();
        Solid(430,315,580,256,Night);
        Solid(430,315,580,7,Sand);
        Label(Auto?T(TEXT("Koniec ukážky"),TEXT("Demo complete")):T(TEXT("Loď môže odplávať"),TEXT("Cleared for departure")),720,379,40,White,true);
        Label(Slovak ? FString::Printf(TEXT("Ťahy  %d     /     Cieľ  %d"),Game.Turns(),Game.Par)
            : FString::Printf(TEXT("Lifts  %d     /     Par  %d"),Game.Turns(),Game.Par),720,438,24,Mist,true);
        if (Button(T(TEXT("Znova"),TEXT("Replay")),478,485,210)) Load(Game.Level,Variation);
        if (Button(Game.Level==Shifts-1?T(TEXT("Na začiatok"),TEXT("First shift")):T(TEXT("Ďalšia zmena"),TEXT("Next shift")),700,485,255,true)) Load((Game.Level+1)%Shifts);
    }
    if (Paused)
    {
        Solid(408,206,624,484,Night);
        Solid(408,206,624,6,Sand);
        Label(T(TEXT("Prestávka"),TEXT("On break")),720,267,39,White,true);
        Label(T(TEXT("Úplne vpravo je dočasné miesto."),TEXT("The rightmost bay is temporary storage.")),720,324,22,Mist,true);
        Label(T(TEXT("Presunúť môžeš iba horný kontajner."),TEXT("Only the top container can be moved.")),720,358,22,Mist,true);
        Label(T(TEXT("Na každom stanovišti nechaj rovnaké pruhy."),TEXT("Match each container to its marked bay.")),720,392,22,Mist,true);
        if (Button(T(TEXT("Pokračovať"),TEXT("Resume")),480,433,480,true)) Paused=false;
        if (Button(T(TEXT("Nové rozloženie"),TEXT("Shuffle this shift")),480,495,480)) Load(Game.Level,Variation+1);
        if (Button(T(TEXT("Pôvodné rozloženie"),TEXT("Original layout")),480,557,480)) Load(Game.Level);
        if (Button(T(TEXT("Ukončiť hru"),TEXT("Quit game")),480,619,480))
            UKismetSystemLibrary::QuitGame(GetWorld(),PlayerOwner,EQuitPreference::Quit,false);
    }
}

void AHarborHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!PlayerOwner || !Canvas || !Port.World || Canvas->ClipX<=0 || Canvas->ClipY<=0) return;
    Scale = FMath::Min(Canvas->ClipX/1440.f,Canvas->ClipY/900.f);
    OriginX = (Canvas->ClipX-1440.f*Scale)*.5f;
    OriginY = (Canvas->ClipY-900.f*Scale)*.5f;
    double Dt = FMath::Min(.08,static_cast<double>(GetWorld()->GetDeltaSeconds()));
    const bool TestAll = FParse::Param(FCommandLine::Get(),TEXT("HarborChecks"));
    if (TestAll) Dt = 0.18;
#if !UE_BUILD_SHIPPING
    const bool Film = FParse::Param(FCommandLine::Get(),TEXT("HarborReel"));
    if (Film) Dt = 1.0/30.0;
#endif
    Flash = FMath::Max(Flash-Dt,0.);
    float X=-1,Y=-1;
    PlayerOwner->GetMousePosition(X,Y);
    Mouse={(X-OriginX)/Scale,(Y-OriginY)/Scale};
    Clicking=PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if (TestAll) Clicking = false;
    Input(Dt);
    Port.Update(Paused?0:Dt, Angle, Source, Canvas->ClipX/Canvas->ClipY);
    Interface();
    ++Frames;
    if (TestAll)
    {
        if (Frames==1) { Load(0); Auto = true; Autowait = 0; }
        if (!Port.Busy())
        {
            int Expected = 1; // The first actor is the dock.
            for (int I=0; I<Game.Board().Bays(); ++I)
            for (int H=0; H<Game.Board().Height(Game.State,I); ++H)
            {
                const FVector At = FPort::CargoAt(I,H,Game.Board().Bays());
                int Matches=0;
                for (auto* Bin : Port.Crates)
                    if (Bin->GetActorLocation().Equals(At,0.5)) ++Matches;
                if (Matches != 1) { FPlatformMisc::RequestExitWithStatus(false, 10); return; }
                ++Expected;
            }
            if (Expected!=Port.Crates.Num()) { FPlatformMisc::RequestExitWithStatus(false, 11); return; }
            if (Game.Done())
            {
                if (Game.Turns()!=Game.Par) { FPlatformMisc::RequestExitWithStatus(false, 12); return; }
                if (Game.Level==Shifts-1)
                {
                    UE_LOG(LogTemp,Display,TEXT("All 12 harbor shifts checked in game"));
                    FPlatformMisc::RequestExit(false);
                }
                else { Load(Game.Level+1); Auto = true; Autowait = 0; }
            }
        }
        if (Frames>2600) FPlatformMisc::RequestExitWithStatus(false, 13);
    }
#if !UE_BUILD_SHIPPING
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborKeys")))
    {
        const auto Stroke = [this](const FKey& Key, bool Down)
        {
            PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
        };
        if (Frames==12) Load(2);
        if (Frames==20 || Frames==23) Stroke(EKeys::H,Frames==20);
        if (Frames==30 && !Advice.Valid()) { FPlatformMisc::RequestExitWithStatus(false, 20); return; }
        if (Frames==32 || Frames==35) Stroke(EKeys::Enter,Frames==32);
        if (Frames==45)
        {
            const bool Works = Game.Turns()==1 && Game.Hint().Distance==Game.Par-1;
            UE_LOG(LogTemp,Display,TEXT("Keyboard hint and confirmation verified %d"),Works?1:0);
            FPlatformMisc::RequestExitWithStatus(false,Works?0:21);
        }
    }
    else if (Film)
    {
        if (Frames == 60) { Auto = true; Autowait = 0.28; }
        if (Frames >= 60 && Frames < 300)
        {
            Angle = -13 + (Frames-60)*0.084;
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Shift%04d.png"),Frames-60),true,false);
        }
        if (Frames==304) FPlatformMisc::RequestExit(false);
    }
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborQA")))
    {
        if (Frames == 70) FScreenshotRequest::RequestScreenshot(TEXT("Dock.png"),true,false);
        if (Frames == 95) Hint();
        if (Frames == 112 && Advice.Valid()) Transfer(Advice);
        if (Frames == 172) FScreenshotRequest::RequestScreenshot(TEXT("Crane.png"),true,false);
        if (Frames > 220 && !Port.Busy())
        {
            UE_LOG(LogTemp, Display, TEXT("Harbor presentation check. Turn %d, remaining %d"), Game.Turns(), Game.Hint().Distance);
            FPlatformMisc::RequestExit(false);
        }
    }
#endif
}
