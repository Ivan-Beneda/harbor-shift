#include "HarborHUD.h"
#include "Engine/Canvas.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Internationalization/Culture.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundWaveProcedural.h"
#include "Materials/MaterialInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
FString RecordName(int Index)
{
    return FString::Printf(TEXT("Shift%02d"), Index + 1);
}
}

// The original daytime record keys are unchanged. No identity, timestamps,
// or machine paths are part of the save. Each new service has its own slots.
void AHarborHUD::ReadProfile(int& First, int& Service)
{
    const TCHAR* Settings = TEXT("HarborShift.Offline.1");
    const auto& Ini = GGameUserSettingsIni;
    int Value = 0;
    if (GConfig->GetInt(Settings,TEXT("Shift"),Value,Ini) && Value >= 1 && Value <= Harbor::Logbook::Count) First = Value;
    if (GConfig->GetInt(Settings,TEXT("Service"),Value,Ini) && Value >= 0 && Value <= 2) Service = Value;
    GConfig->GetBool(Settings,TEXT("Slovak"),Slovak,Ini);
    GConfig->GetBool(Settings,TEXT("Sound"),Sound,Ini);
    GConfig->GetBool(Settings,TEXT("Still"),Port.Reduced,Ini);
    GConfig->GetBool(Settings,TEXT("Large"),LargePrint,Ini);
    GConfig->GetBool(Settings,TEXT("Plan"),Diagram,Ini);
    for (auto* Log : {&Book, &OtherBook, &BalanceBook})
    {
        const TCHAR* Records = Log->Balance ? TEXT("HarborShift.Balance.1") :
            Log->Night ? TEXT("HarborShift.Night.1") : TEXT("HarborShift.Records");
        for (int I=0; I<Harbor::Logbook::Count; ++I)
        {
            if (GConfig->GetInt(Records,*RecordName(I),Value,Ini) && Value >= Log->Minimum(I) &&
                Value <= 999999 && (!Log->Night || Value == Log->Minimum(I))) Log->Best[I] = Value;
            FString Route;
            if (GConfig->GetString(Records,*FString::Printf(TEXT("Route%02d"),I+1),Route,Ini) && Route.Len() <= 8198)
                Log->Import(I,TCHAR_TO_UTF8(*Route));
        }
    }
}

void AHarborHUD::SaveProfile()
{
    if (!ProfileReady) return;
    SaveWait = -1.;
    const TCHAR* Settings = TEXT("HarborShift.Offline.1");
    const auto& Ini = GGameUserSettingsIni;
    GConfig->SetInt(Settings,TEXT("Shift"),Game.Level+1,Ini);
    GConfig->SetInt(Settings,TEXT("Service"),Book.Balance?2:Book.Night?1:0,Ini);
    GConfig->SetBool(Settings,TEXT("Slovak"),Slovak,Ini);
    GConfig->SetBool(Settings,TEXT("Sound"),Sound,Ini);
    GConfig->SetBool(Settings,TEXT("Still"),Port.Reduced,Ini);
    GConfig->SetBool(Settings,TEXT("Large"),LargePrint,Ini);
    GConfig->SetBool(Settings,TEXT("Plan"),Diagram,Ini);
    for (const auto* Log : {&Book, &OtherBook, &BalanceBook})
    {
        const TCHAR* Records = Log->Balance ? TEXT("HarborShift.Balance.1") :
            Log->Night ? TEXT("HarborShift.Night.1") : TEXT("HarborShift.Records");
        for (int I=0; I<Harbor::Logbook::Count; ++I)
        {
            if (Log->Best[I]) GConfig->SetInt(Records,*RecordName(I),Log->Best[I],Ini);
            const auto Route = Log->Snapshot(Game,I,Log == &Book);
            GConfig->SetString(Records,*FString::Printf(TEXT("Route%02d"),I+1),UTF8_TO_TCHAR(Route.c_str()),Ini);
        }
    }
    GConfig->Flush(false,Ini);
}

AHarborHUD::AHarborHUD()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Drum(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(TEXT("/Game/Quay/M_SaltSpray.M_SaltSpray"));
    BoxAsset = Cube.Object;
    CylinderAsset = Drum.Object;
    ConeAsset = Cone.Object;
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
    const auto* Args = FCommandLine::Get();
    Validation = FParse::Param(Args, TEXT("HarborChecks")) || FParse::Param(Args, TEXT("HarborBalanceQA"));
#if !UE_BUILD_SHIPPING
    Validation |= FParse::Param(Args, TEXT("HarborShowcase")) ||
        FParse::Param(Args, TEXT("HarborBoard")) || FParse::Param(Args, TEXT("HarborReel")) ||
        FParse::Param(Args, TEXT("HarborWatch")) ||
        FParse::Param(Args, TEXT("HarborProfileWrite")) || FParse::Param(Args, TEXT("HarborProfileRead")) ||
        FParse::Param(Args, TEXT("HarborBalanceFilm")) ||
        FParse::Param(Args, TEXT("HarborQA")) || FParse::Param(Args, TEXT("HarborKeys"));
#endif
    int First = 1;
    int Service = 0;
    BalanceBook.Balance = true;
    OtherBook.Night = true;
    if (!Validation) ReadProfile(First, Service); // QA sessions are isolated.
    if (FParse::Param(Args, TEXT("HarborSK"))) Slovak = true;
    if (FParse::Param(Args, TEXT("HarborEN"))) Slovak = false;
    Port.Cube = BoxAsset;
    Port.Drum = CylinderAsset;
    Port.Cone = ConeAsset;
    Port.Surface = MaterialAsset;
    Port.Reduced |= FParse::Param(Args, TEXT("HarborStill"));
    LargePrint |= FParse::Param(Args, TEXT("HarborLarge"));
    Port.Init(PlayerOwner);
    FParse::Value(Args, TEXT("Shift="), First);
    FParse::Value(Args, TEXT("Orbit="), Angle);
    Angle = FMath::Clamp(Angle, -32.0, 32.0);
    if (!Validation)
    {
        if (FParse::Param(Args, TEXT("HarborDay"))) Service = 0;
        if (FParse::Param(Args, TEXT("HarborNight"))) Service = 1;
        if (FParse::Param(Args, TEXT("HarborBalance"))) Service = 2;
    }
    if (Service == 1) std::swap(Book, OtherBook);
    if (Service == 2) std::swap(Book, BalanceBook);
    Port.SetLight(Book.Night, Book.Balance);
    Book.Restore(Game, FMath::Clamp(First, 1, Harbor::Logbook::Count)-1);
    ResetView();
    ProfileReady = !Validation;
    Port.Update(0, Angle, -1, 1.6);
}

void AHarborHUD::EndPlay(const EEndPlayReason::Type Reason)
{
    if (ProfileReady && SaveWait >= 0.) SaveProfile();
    if (Reason != EEndPlayReason::Quit && Reason != EEndPlayReason::LevelTransition) Port.Cleanup();
    Super::EndPlay(Reason);
}

bool AHarborHUD::Playing() const { return Sheet == EHarborSheet::Play; }
bool AHarborHUD::Finished() const { return Game.Done() && !Port.Busy(); }
bool AHarborHUD::Free() const { return Playing() && !Port.Busy() && !Book.Demonstrating && !Game.Done() && !Missed(); }
bool AHarborHUD::Missed() const { return Book.Night && !Game.Done() && !NextMove.Valid(); }

void AHarborHUD::ChangeService(bool Weight)
{
    if (Game.Done()) SaveResult();
    const bool ToBalance = Weight && !Book.Balance;
    const bool ToNight = !Weight && !Book.Night;
    // The active service borrows the day slot. Return it before changing
    // directly between the two special services.
    if (Book.Balance) Book.SwitchTo(Game, BalanceBook);
    else if (Book.Night) Book.SwitchTo(Game, OtherBook);
    if (ToBalance) Book.SwitchTo(Game, BalanceBook);
    if (ToNight) Book.SwitchTo(Game, OtherBook);
    Port.SetLight(Book.Night, Book.Balance);
    ResetView();
    Cue(EHarborCue::Select);
}

void AHarborHUD::UpdateService()
{
    // Recompute only at a board transition. Drawing a frame never searches.
    NextMove = Book.Suggest(Game);
    Port.Closed = Book.Blocked(Game);
}

void AHarborHUD::Load(int Number, unsigned Variation)
{
    Book.Start(Game, Number, Variation);
    ResetView();
}

void AHarborHUD::Visit(int Number)
{
    if (Game.Done()) SaveResult();
    if (Book.Visit(Game, Number)) ResetView();
    else Open(EHarborSheet::Play);
}

void AHarborHUD::ResetView()
{
    Cancel();
    DidSave = NewBest = false;
    Sheet = EHarborSheet::Play;
    UpdateService();
    Port.Rebuild(Game);
    Changed();
    UE_LOG(LogTemp, Display, TEXT("Harbor ready. Shift %d, par %d, %d bays"),
        Game.Level+1, Game.Par, Game.Board().Bays());
}

void AHarborHUD::Demo()
{
    Book.ToggleDemo(Game);
    Autowait = .7;
    ResetView();
}

void AHarborHUD::Advance()
{
    if (Book.Demonstrating) Demo();
    else Visit((Game.Level+1)%Harbor::Logbook::Count);
}

void AHarborHUD::SaveResult()
{
    if (DidSave) return;
    DidSave = true;
    NewBest = Book.Record(Game);
    if (ProfileReady) SaveProfile();
    Cue(EHarborCue::Clear);
    UE_LOG(LogTemp, Display, TEXT("Shift complete. Moves %d, optimum %d"), Game.Turns(), Game.Par);
}

void AHarborHUD::Cue(EHarborCue Kind)
{
    if (!Sound || (!Validation && !GetWorld()->AllowAudioPlayback())) return;
    constexpr int Rate = 24000;
    const bool Chord = Kind==EHarborCue::Clear;
    const bool Clank = Kind==EHarborCue::Place || Kind==EHarborCue::Catch;
    const bool Drive = Kind==EHarborCue::Drive;
    const double Seconds = Drive ? 1.05 : Chord ? .76 : Clank ? .32 : .23;
    FRandomStream Impact(Kind==EHarborCue::Place ? 1291 : 5721);
    double Air = 0;
    const double Pitch = Kind==EHarborCue::Reject ? 164.81 : Kind==EHarborCue::Place ? 130.81 :
        Kind==EHarborCue::Catch ? 261.63 : Kind==EHarborCue::Tip ? 783.99 : 523.25;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(FMath::RoundToInt(Seconds*Rate));
    for (int I=0; I<Samples.Num(); ++I)
    {
        const double Time = double(I)/Rate;
        // A struck bell with a short, inharmonic metallic attack.
        const auto Tone = [Clank](double T, double Hz)
        {
            if (T<0) return 0.;
            const double Phi = 2*UE_DOUBLE_PI*Hz*T;
            const double Ring = FMath::Sin(Phi) + .27*FMath::Sin(Phi*2.013) +
                (Clank ? .67 : .12)*FMath::Sin(Phi*5.31)*FMath::Exp(-65*T);
            return Ring*FMath::Min(1.,T*420.)*FMath::Exp(-(Clank?34.:18.)*T);
        };
        double Sample = Tone(Time,Pitch);
        const double Noise = Impact.FRandRange(-1.f,1.f);
        Air += (Noise-Air) * .22;
        if (Drive)
        {
            // Three strokes of the drive train with a rasping cable winding
            // against the guide and a low motor that winds down under load.
            auto Spin = [Time,Air](double Start,double Span,double RPM)
            {
                const double T = (Time-Start)/Span;
                if (T<=0 || T>=1) return 0.;
                const double Env = FMath::Sin(UE_DOUBLE_PI*T);
                const double Phase = RPM*Span*(T-.065*FMath::Sin(2.*UE_DOUBLE_PI*T));
                return Env*(.14*FMath::Sin(Phase)+.08*FMath::Sin(Phase*3.1)
                    +.07*FMath::Sin(Phase*6.02)+.26*Air*(1.+.65*FMath::Sin(Phase*.24)));
            };
            Sample = Spin(.0,.24,565.) + Spin(.245,.55,710.) + Spin(.75,.27,490.);
        }
        else if (Clank)
        {
            const double T = Time;
            const double Click = FMath::Max(0.,T-.035);
            const double Strike = FMath::Sin(T*2*UE_DOUBLE_PI*(87.+47.*FMath::Exp(-38.*T)));
            Sample = .42*Sample + Strike*FMath::Exp(-21.*T)
                + (Noise+Air)*.66*FMath::Exp(-76.*T)
                + .47*FMath::Sin(Click*2268.)*FMath::Exp(-38.*Click)
                + .24*FMath::Sin(T*10377.)*FMath::Exp(-32.*T);
        }
        if (Chord) Sample += Tone(Time-.108,659.26)+Tone(Time-.22,783.99)+Tone(Time-.36,1046.5);
        Samples[I] = int16(Sample * 5800. * FMath::Min(1.,(Seconds-Time)*120.));
    }
    auto* Bell = NewObject<USoundWaveProcedural>();
    Bell->SetSampleRate(Rate);
    Bell->NumChannels = 1;
    Bell->Duration = float(Seconds);
    Bell->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num()*2);
    if (Validation)
    {
#if !UE_BUILD_SHIPPING
        // Film captures contain only this synthesiser, never system audio.
        if (FilmAudio.Num())
        {
            const int Offset = (Frames+1-70)*(Rate/30);
            for (int I=0; I<Samples.Num(); ++I)
                if (FilmAudio.IsValidIndex(Offset+I))
                    FilmAudio[Offset+I]=int16(FMath::Clamp(int(FilmAudio[Offset+I])+Samples[I],-32768,32767));
        }
#endif
        // Exercise the synthesiser and queue without sending test audio to a device.
        if (Bell->GetAvailableAudioByteCount()!=Samples.Num()*2)
            FPlatformMisc::RequestExitWithStatus(false,46);
        return;
    }
    if (auto* Player = UGameplayStatics::SpawnSound2D(this,Bell,.52f))
        Player->StopDelayed(float(Seconds)+.06f);
}

void AHarborHUD::Notice(FString Line)
{
    Flash = 2.3;
    RailNudge = Port.Reduced ? 0.f : .32f;
    Message = MoveTemp(Line);
    Cue(EHarborCue::Reject);
}

void AHarborHUD::Cancel()
{
    Source = -1;
    Advice = {};
    Flash = 0;
}

void AHarborHUD::Select(int Bay)
{
    if (!Game.Board().IsBay(Bay) || !Free()) return;
    if (Port.Closed == Bay)
    {
        Notice(T(TEXT("Toto mólo je teraz uzavreté."), TEXT("That bay is closed for this lift.")));
        return;
    }
    if (Source == Bay) { Cancel(); return; }
    if (Source == -1)
    {
        if (!Game.Board().Height(Game.State,Bay))
            Notice(T(TEXT("Toto mólo je prázdne. Vyber iné."), TEXT("This bay is empty. Choose another.")));
        else
        {
            Source = Bay;
            Flash = 0;
            Cue(EHarborCue::Select);
        }
    }
    else Transfer({Source,Bay});
}

void AHarborHUD::Transfer(Harbor::Move M)
{
    if (Port.Busy() || !Playing() || Game.Done()) return;
    if (Book.Balance && Game.Board().Apply(Game.State,M) != Game.State && !Harbor::Counterweight::Fits(Game.Preview(M)))
    {
        const int N = Game.Preview(M);
        Notice(Slovak ? FString::Printf(TEXT("Výsledok %d je mimo rozsahu 0 – 6. Zmeň smer alebo náklad."),N) :
            FString::Printf(TEXT("Notch %d is outside 0–6. Change direction or cargo."),N));
        return;
    }
    if (!Book.Lift(Game,M))
    {
        Notice(T(TEXT("Na tomto móle už nie je miesto."), TEXT("That bay is full. Try another.")));
        return;
    }
    UpdateService();
    Port.BeginTransfer(Game,M);
    if (!Port.Reduced) Cue(EHarborCue::Drive);
    Changed();
    Cancel();
    Autowait = Port.Reduced ? 1.24 : .54;
}

void AHarborHUD::Back()
{
    if (Port.Busy() || !Playing() || Book.Demonstrating) return;
    const auto Return = Game.Undo();
    if (Return.Valid())
    {
        UpdateService();
        Port.BeginTransfer(Game,Return);
        if (!Port.Reduced) Cue(EHarborCue::Drive);
        Changed();
    }
    Cancel();
    DidSave = false;
}

void AHarborHUD::Hint()
{
    if (!Free()) return;
    const auto Step = Game.Hint();
    Advice = NextMove;
    Source = Advice.From;
    Remaining = Step.Distance;
    Flash = 0;
    Cue(EHarborCue::Tip);
}

void AHarborHUD::Open(EHarborSheet Page)
{
    FromBreak = Sheet == EHarborSheet::Break;
    Sheet = Page;
    Cursor = Page == EHarborSheet::Logbook ? Game.Level : 0;
    Flash = 0;
    Clicking = false;
}

void AHarborHUD::MenuAction(int Row)
{
    if (Row >= 4 && Row <= 7) Changed();
    switch (Row)
    {
        case 0: Open(EHarborSheet::Play); break;
        case 1: Open(EHarborSheet::Logbook); break;
        case 2: if (Book.Balance) ChangeService(true); else if (Book.Night) ChangeService(); else Load(Game.Level,Book.Variation+1); break;
        case 3: Load(Game.Level); break;
        case 4: Port.Reduced = !Port.Reduced; break;
        case 5: Sound = !Sound; Cue(EHarborCue::Select); break;
        case 6: Slovak = !Slovak; Flash = 0; break;
        case 7: LargePrint = !LargePrint; break;
        case 8: UKismetSystemLibrary::QuitGame(GetWorld(),PlayerOwner,EQuitPreference::Quit,false); break;
    }
}

void AHarborHUD::Input(double Dt)
{
    const auto Key = [this](const FKey& K){ return PlayerOwner->WasInputKeyJustPressed(K); };
    const bool Confirm = Key(EKeys::Enter) || Key(EKeys::SpaceBar);
    const bool Return = Key(EKeys::Escape) || Key(EKeys::P);
    if (Key(EKeys::N)) { ChangeService(); return; }
    if (Key(EKeys::B)) { ChangeService(true); return; }
    if (Key(EKeys::L)) MenuAction(6);
    if (Key(EKeys::T)) MenuAction(7);
    if (Key(EKeys::S)) MenuAction(5);
    if (Key(EKeys::M)) MenuAction(4);
    if (Sheet==EHarborSheet::Planner)
    {
        if (Return || Key(EKeys::F)) { Open(EHarborSheet::Play); return; }
        if (Key(EKeys::Up)) Cursor -= 3;
        if (Key(EKeys::Down)) Cursor += 3;
        if (Key(EKeys::Left)) --Cursor;
        if (Key(EKeys::Right)) ++Cursor;
        if (Key(EKeys::Home)) Cursor = 0;
        if (Key(EKeys::End)) Cursor = CandidateMoves.Num()-1;
        Cursor = FMath::Clamp(Cursor,0,CandidateMoves.Num()-1);
        if (Confirm) Compare(Cursor);
        return;
    }
    if (Sheet==EHarborSheet::Logbook)
    {
        if (Return || Key(EKeys::Tab))
        {
            Open(FromBreak ? EHarborSheet::Break : EHarborSheet::Play);
            return;
        }
        if (Key(EKeys::Up)) Cursor -= 3;
        if (Key(EKeys::Down)) Cursor += 3;
        if (Key(EKeys::Left)) --Cursor;
        if (Key(EKeys::Right)) ++Cursor;
        if (Key(EKeys::Home)) Cursor = 0;
        if (Key(EKeys::End)) Cursor = Harbor::Logbook::Count-1;
        Cursor = FMath::Clamp(Cursor,0,Harbor::Logbook::Count-1);
        if (Confirm) Visit(Cursor);
        return;
    }
    if (Key(EKeys::Tab)) { Open(EHarborSheet::Logbook); return; }
    if (Key(EKeys::F) && Book.Balance && Free()) { OpenPlanner(); return; }
    if (Sheet==EHarborSheet::Break)
    {
        if (Return) { Open(EHarborSheet::Play); return; }
        if (Key(EKeys::Up)) Cursor = (Cursor+MenuCount-1)%MenuCount;
        if (Key(EKeys::Down)) Cursor = (Cursor+1)%MenuCount;
        if (Confirm) MenuAction(Cursor);
        return;
    }
    if (Return)
    {
        if (Diagram && !Finished() && Key(EKeys::Escape)) Diagram = false;
        else Open(EHarborSheet::Break);
        return;
    }
    if (Key(EKeys::Left)) { Visit(Game.Level-1); return; }
    if (Key(EKeys::Right)) { Visit(Game.Level+1); return; }
    if (Key(EKeys::R) && !Book.Demonstrating) { Load(Game.Level,Book.Variation); return; }
    if (Finished() && Confirm) { Advance(); return; }
    if (Key(EKeys::D) && (Book.Demonstrating || Free() || Missed())) { Demo(); return; }
    if (Key(EKeys::V) && !Finished()) Diagram = !Diagram;
    if (Key(EKeys::C)) Angle = FPort::HomeAngle;
    if (PlayerOwner->IsInputKeyDown(EKeys::Q)) Angle -= 32*Dt;
    if (PlayerOwner->IsInputKeyDown(EKeys::E)) Angle += 32*Dt;
    Angle = FMath::Clamp(Angle,-32.0,32.0);
    if (Port.Busy()) return;
    if (Book.Demonstrating && !Game.Done())
    {
        Autowait -= Dt;
        if (Autowait<=0 && NextMove.Valid()) Transfer(NextMove);
        return;
    }
    if (Key(EKeys::Z) || (Confirm && Missed())) { Back(); return; }
    if (Key(EKeys::H)) Hint();
    if (Confirm && Advice.Valid()) { Transfer(Advice); return; }
    if (Key(EKeys::RightMouseButton)) Cancel();
    const FKey Numbers[]{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    const FKey Pad[]{EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive};
    for (int I=0; I<Game.Board().Bays(); ++I)
        if (Key(Numbers[I]) || Key(Pad[I])) Select(I);
}

void AHarborHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!PlayerOwner || !Canvas || !Port.World || Canvas->ClipX<=0 || Canvas->ClipY<=0) return;
    Scale = FMath::Min(Canvas->ClipX/1470.f,Canvas->ClipY/900.f);
    Wide = Canvas->ClipX/Scale;
    High = Canvas->ClipY/Scale;
    Margin = FMath::Max(34.f,(Wide-1512.f)*.5f);
    double Dt = FMath::Min(.08,static_cast<double>(GetWorld()->GetDeltaSeconds()));
    if (Validation) Dt = FParse::Param(FCommandLine::Get(),TEXT("HarborChecks")) ? .18 : 1./30.;
    if (Playing()) Flash = FMath::Max(Flash-Dt,0.);
    RailNudge = FMath::Max(0.f,RailNudge-float(Dt));
    LampHeat = Port.Reduced ? 1.f : FMath::Min(1.f,LampHeat+float(Dt)*2.5f);
    float X=-1,Y=-1;
    if (!Validation) PlayerOwner->GetMousePosition(X,Y);
    Mouse={X/Scale,Y/Scale};
    Hover = false;
    Clicking = !Validation && PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const bool PlanBefore = Diagram;
    Input(Dt);
    const double Before = Port.Progress;
    Port.Update(Playing()?Dt:0, Angle, Source, Canvas->ClipX/Canvas->ClipY);
    if (Before<.245 && Port.Progress>=.245 && !Port.Reduced) Cue(EHarborCue::Catch);
    if (Before<.85 && Port.Progress>=.85 && !Game.Done()) Cue(EHarborCue::Place);
    if (Playing() && Finished())
    {
        ArrivalTime = Port.Reduced ? 1. : FMath::Min(1.,ArrivalTime+Dt*4.);
        SaveResult();
    }
    else if (!Finished()) ArrivalTime = 0.;
    Interface();
    if (Diagram != PlanBefore) Changed();
    if (SaveWait >= 0. && (SaveWait -= Dt) <= 0.) SaveProfile();
    PlayerOwner->CurrentMouseCursor = Hover ? EMouseCursor::Hand : EMouseCursor::Default;
    if (Validation) VerifyFrame();
}
