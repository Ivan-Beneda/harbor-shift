#include "HarborHUD.h"

#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#if !UE_BUILD_SHIPPING
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#endif

void AHarborHUD::VerifyFrame()
{
    const bool TestAll = FParse::Param(FCommandLine::Get(),TEXT("HarborChecks"));
    ++Frames;
    if (TestAll)
    {
        if (Port.BoatTriangles!=5548 || !Port.Sea || Port.Waves.Num()<5000 || !Port.Surface || !Port.Haze)
        {
            FPlatformMisc::RequestExitWithStatus(false, 14);
            return;
        }
        const bool Plates = FParse::Param(FCommandLine::Get(),TEXT("HarborPlates"));
        const auto Ready = [this,Plates](int Level)
        {
            Load(Level);
            Book.Demonstrating = true;
            Autowait = Plates ? 1.0 : 0.;
        };
        if (Frames==1) Ready(0);
        if (!Port.Busy())
        {
            if (Book.Night != Port.Night || Port.Closed != Book.Blocked(Game) || Missed() ||
                Book.Balance != Game.Balance || Port.Balance != Game.Balance || Book.Minimum(Game.Level) != Game.Par)
            {
                FPlatformMisc::RequestExitWithStatus(false,15);
                return;
            }
            if (Game.Balance && (!IsValid(Port.Weight) || !IsValid(Port.Pulley) || !IsValid(Port.Chain) ||
                !IsValid(Port.GoalFlag) || Port.Notch != Game.Notch ||
                !FMath::IsNearlyEqual(Port.Weight->GetActorLocation().Z,Port.WeightZ(Game.Notch),.01) ||
                !FMath::IsNearlyEqual(Port.GoalFlag->GetActorLocation().Z,Port.WeightZ(Harbor::Assignments[Game.Level].Target),.01)))
            {
                FPlatformMisc::RequestExitWithStatus(false,16);
                return;
            }
            if (Plates && !Game.Turns() && Autowait>0. && Autowait<=.18)
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Plate%s%02d.png"),
                    Book.Balance ? TEXT("Weight") : Book.Night ? TEXT("Night") : TEXT("Day"),Game.Level+1),true,false);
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
                if (Game.Level==Harbor::Logbook::Count-1)
                {
                    if (!Book.Night && !Book.Balance)
                    {
                        UE_LOG(LogTemp,Display,TEXT("All 12 harbor shifts checked in game"));
                        ChangeService();
                        Ready(0);
                    }
                    else if (Book.Night)
                    {
                        UE_LOG(LogTemp,Display,TEXT("All 12 night watches checked in game"));
                        ChangeService(true);
                        Ready(0);
                    }
                    else
                    {
                        UE_LOG(LogTemp,Display,TEXT("All 12 counterweights checked in game"));
                        FPlatformMisc::RequestExit(false);
                    }
                }
                else Ready(Game.Level+1);
            }
        }
        if (Frames>5200) FPlatformMisc::RequestExitWithStatus(false, 13);
    }
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborBalanceQA"))) BalanceCheck();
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
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborProfileRead"))) ProfileCheck(true);
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborProfileWrite"))) ProfileCheck(false);
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborBalanceFilm"))) BalanceFilm();
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborShowcase"))) Showcase();
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborBoard"))) BoardCheck();
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborWatch"))) WatchCheck();
    else if (FParse::Param(FCommandLine::Get(),TEXT("HarborReel")))
    {
        if (Frames == 60) { Book.Demonstrating = true; Autowait = 0.28; }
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
        if (Frames == 108) FScreenshotRequest::RequestScreenshot(TEXT("HintQA.png"),true,false);
        if (Frames == 112 && Advice.Valid()) Transfer(Advice);
        if (Frames == 132) FScreenshotRequest::RequestScreenshot(TEXT("LiftQA.png"),true,false);
        if (Frames == 172) FScreenshotRequest::RequestScreenshot(TEXT("Crane.png"),true,false);
        if (Frames > 220 && !Port.Busy())
        {
            UE_LOG(LogTemp, Display, TEXT("Harbor presentation check. Turn %d, remaining %d"), Game.Turns(), Game.Hint().Distance);
            FPlatformMisc::RequestExitWithStatus(false, Game.Turns()==1 && Game.Hint().Distance==Game.Par-1 ? 0 : 22);
        }
    }
#endif
}

#if !UE_BUILD_SHIPPING
// -HarborShowcase records twenty seconds of real input at 30 Hz, with
// a slow camera orbit. Frame numbers are independent of disk or GPU speed.
void AHarborHUD::Showcase()
{
    const int Frame = Frames-60;
    if (Frames==1) { Load(1); Port.Reduced=false; Angle=FPort::HomeAngle; }
    if (Frame<0) return;
    const auto Tap = [this,Frame](int At, const FKey& Key)
    {
        if (Frame!=At && Frame!=At+2) return;
        const bool Down = Frame==At;
        PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    if (Frame<245) Angle = -11.0+21.0*Frame/245;
    if (Frame>=362) Angle = 10.0-20.0*(Frame-362)/238;
    Tap(21,EKeys::H);
    Tap(56,EKeys::Enter);
    Tap(103,EKeys::One);
    Tap(126,EKeys::Two);
    Tap(174,EKeys::Three);
    Tap(194,EKeys::One);
    Tap(280,EKeys::Tab);
    Tap(305,EKeys::Down);
    Tap(318,EKeys::Down);
    Tap(331,EKeys::Right);
    Tap(360,EKeys::Enter);
    Tap(380,EKeys::H);
    Tap(411,EKeys::Enter);
    Tap(456,EKeys::V);
    Tap(479,EKeys::H);
    Tap(511,EKeys::V);
    Tap(535,EKeys::Enter);
    if (Frame<600)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Quay%04d.png"),Frame),true,false);
    if (Frame==605)
    {
        const bool Valid = Book.Best[1]==3 && Game.Level==8 && Game.Turns()==2 &&
            Game.Hint().Distance==Game.Par-2 && !Diagram && !Port.Busy();
        UE_LOG(LogTemp,Display,TEXT("Harbor showcase verified %d"),Valid?1:0);
        FPlatformMisc::RequestExitWithStatus(false,Valid?0:47);
    }
}

// Explicit, isolated two-process save test. Never use a default user profile.
void AHarborHUD::ProfileCheck(bool Reading)
{
    if (Frames!=12) return;
    FString Sandbox;
    if (!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Sandbox) || Sandbox.IsEmpty() ||
        !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),FPaths::ConvertRelativePathToFull(Sandbox)))
    {
        UE_LOG(LogTemp,Error,TEXT("An isolated -UserDir is required for the profile test."));
        FPlatformMisc::RequestExitWithStatus(false,60);
        return;
    }
    bool Valid=true;
    if (!Reading)
    {
        Slovak = LargePrint = Diagram = Port.Reduced = true;
        Sound = false;
        Book.Lift(Game,Book.Suggest(Game));
        Book.Record(Game);
        Load(1);
        Book.Lift(Game,Book.Suggest(Game));
        ChangeService();
        Book.Lift(Game,Book.Suggest(Game));
        ChangeService(true);
        Load(0);
        while (!Game.Done()) Book.Lift(Game,Book.Suggest(Game));
        Book.Record(Game);
        Load(1);
        Book.Lift(Game,Book.Suggest(Game));
        Book.ToggleDemo(Game);
        ProfileReady=true;
        SaveProfile();
        ProfileReady=false;
    }
    else
    {
        int First = 1, Service = 0;
        ReadProfile(First, Service);
        Valid = First==2 && Service==2 && Slovak && LargePrint && Diagram && Port.Reduced && !Sound;
        Valid &= Book.Best[0]==1 && BalanceBook.Best[0]==2 && !OtherBook.Best[0];
        Book.Restore(Game,1);
        Valid &= Game.Turns()==1 && Game.Undo().Valid();
        OtherBook.Restore(Game,1);
        Valid &= Game.Turns()==1 && Game.Undo().Valid();
        BalanceBook.Restore(Game,1);
        Valid &= Game.Turns()==1 && Game.Notch==4 && Game.Undo().Valid() && Game.Notch==5;
    }
    UE_LOG(LogTemp,Display,TEXT("Harbor offline profile %s verified %d"),Reading?TEXT("read"):TEXT("write"),Valid?1:0);
    FPlatformMisc::RequestExitWithStatus(false,Valid?0:61);
}

#endif

// Also exercise the actual packaged controls. This explicit test switch
// uses an isolated state and does not read or write player progress.
void AHarborHUD::BalanceCheck()
{
    const auto Tap = [this](int At, const FKey& Key)
    {
        if (Frames!=At && Frames!=At+2) return;
        const bool Down = Frames==At;
        PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    const auto Shot = [this](int At, const TCHAR* File)
    {
        if (Frames==At) FScreenshotRequest::RequestScreenshot(File,true,false);
    };
    const auto Expect = [this](int At, bool Condition)
    {
        if (Frames==At && !Condition)
        {
            UE_LOG(LogTemp,Error,TEXT("Counterweight check failed at %d"),At);
            FPlatformMisc::RequestExitWithStatus(false,54);
        }
    };
    if (Frames==1) { Load(1); Port.Reduced=true; }
    Tap(14,EKeys::B);
    Expect(29,Book.Balance && Game.Notch==5 && Game.Par==5);
    Tap(33,EKeys::One);
    Tap(39,EKeys::Two);
    Expect(44,Game.Turns()==0 && Game.Notch==5 && Flash>0 && Source==0);
    Shot(49,TEXT("RailLimit.png"));
    Tap(55,EKeys::One);
    Tap(65,EKeys::Three);
    Tap(70,EKeys::Two);
    Expect(74,Game.Turns()==1 && Game.Notch==4);
    Tap(77,EKeys::F);
    Expect(80,Sheet==EHarborSheet::Planner && !CandidateMoves.IsEmpty());
    Shot(84,TEXT("Compare.png"));
    Tap(88,EKeys::Right);
    Tap(95,EKeys::Enter);
    Expect(101,Playing() && Advice.Valid() && Game.Turns()==1 && Source==Advice.From);
    Tap(107,EKeys::Enter);
    Expect(113,Game.Turns()==2);
    Tap(115,EKeys::Z);
    Expect(120,Game.Turns()==1 && Game.Notch==4);
    Tap(124,EKeys::D);
    Tap(153,EKeys::D);
    Expect(158,!Book.Demonstrating && Game.Notch==4 && Game.Turns()==1);
    Tap(165,EKeys::N);
    Expect(171,!Book.Balance && Book.Night && Game.Turns()==0);
    Tap(174,EKeys::B);
    Expect(180,Book.Balance && Game.Notch==4 && Game.Turns()==1);
    Tap(183,EKeys::Tab);
    Shot(189,TEXT("WeightLog.png"));
    Tap(193,EKeys::Right);
    Tap(199,EKeys::Enter);
    Expect(204,Game.Level==2 && !Game.Done() && Game.Sorted() && Game.Notch==5);
    Shot(207,TEXT("Sorted.png"));
    Tap(211,EKeys::P);
    Shot(217,TEXT("WeightHelp.png"));
    Tap(221,EKeys::P);
    Tap(227,EKeys::Tab);
    Tap(231,EKeys::Down);
    Tap(235,EKeys::Down);
    Tap(239,EKeys::Enter);
    Expect(247,Game.Level==8 && Game.Notch==5);
    Shot(260,TEXT("Weight9.png"));
    Tap(264,EKeys::Three);
    Shot(272,TEXT("WeightChoice.png"));
    Tap(277,EKeys::V);
    Tap(282,EKeys::H);
    Shot(289,TEXT("WeightPlan.png"));
    Tap(292,EKeys::V);
    Tap(298,EKeys::M);
    Tap(303,EKeys::Enter);
    Shot(322,TEXT("WeightLift.png"));
    Expect(347,Game.Turns()==1 && Game.Notch==2 && Port.Notch==2 && !Port.Busy());
    Tap(351,EKeys::Tab);
    Tap(357,EKeys::Home);
    Tap(361,EKeys::Enter);
    Tap(367,EKeys::M);
    Tap(371,EKeys::NumPadThree);
    Tap(375,EKeys::One);
    Tap(380,EKeys::Three);
    Tap(385,EKeys::Two);
    Expect(391,Game.Done() && Game.Notch==2 && Book.Finished(true)==1);
    Shot(397,TEXT("WeightClear.png"));
    Tap(403,EKeys::Enter);
    Expect(408,Game.Level==1 && Game.Turns()==1 && Game.Notch==4);
    if (Frames==411 && Book.Balance && Game.Level==1 && Game.Turns()==1 && Game.Notch==4)
        FScreenshotRequest::RequestScreenshot(TEXT("Resumed.png"),true,false);
    if (Frames==413)
    {
        UE_LOG(LogTemp,Display,TEXT("Harbor counterweight verified"));
        FPlatformMisc::RequestExitWithStatus(false,0);
    }
}

#if !UE_BUILD_SHIPPING
void AHarborHUD::BalanceFilm()
{
    const int Frame = Frames-70;
    if (Frames==1)
    {
        Load(0);
        ChangeService(true);
        Port.Reduced=false;
        Angle=-13.;
        FilmAudio.SetNumZeroed(25*24000);
    }
    if (Frame<0) return;
    const auto Tap = [this,Frame](int At, const FKey& Key)
    {
        if (Frame!=At && Frame!=At+2) return;
        const bool Down = Frame==At;
        PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    if (Frame<300) Angle = -13.+20.*Frame/300.;
    if (Frame>=380) Angle = 7.-22.*(Frame-380)/370.;
    Tap(37,EKeys::Three);
    Tap(95,EKeys::One);
    Tap(161,EKeys::Three);
    Tap(194,EKeys::Two);
    Tap(276,EKeys::Tab);
    Tap(306,EKeys::Down);
    Tap(321,EKeys::Down);
    Tap(336,EKeys::Right);
    Tap(351,EKeys::Right);
    Tap(376,EKeys::Enter);
    Tap(413,EKeys::H);
    Tap(459,EKeys::Enter);
    Tap(514,EKeys::F);
    Tap(591,EKeys::F);
    Tap(600,EKeys::V);
    Tap(613,EKeys::H);
    Tap(648,EKeys::V);
    Tap(663,EKeys::Enter);
    if (Frame<750)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Weight%04d.png"),Frame),true,false);
    if (Frame==755)
    {
        const auto Audio = MakeArrayView(reinterpret_cast<const uint8*>(FilmAudio.GetData()),FilmAudio.Num()*2);
        const bool Saved = FFileHelper::SaveArrayToFile(Audio,*(FPaths::ProjectSavedDir()/TEXT("Weight.raw")));
        const bool Valid = Saved && Book.Balance && Book.Best[0]==2 && Game.Level==8 && Game.Turns()==2 &&
            Game.Notch==4 && Game.Hint().Distance==Game.Par-2 && !Diagram && !Port.Busy();
        UE_LOG(LogTemp,Display,TEXT("Counterweight film verified %d"),Valid?1:0);
        FPlatformMisc::RequestExitWithStatus(false,Valid?0:55);
    }
}

void AHarborHUD::WatchCheck()
{
    const auto Tap = [this](int At, const FKey& Key)
    {
        if (Frames!=At && Frames!=At+2) return;
        const bool Down = Frames==At;
        PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    const auto Shot = [this](int At, const TCHAR* File)
    {
        if (Frames==At) FScreenshotRequest::RequestScreenshot(File,true,false);
    };
    const auto Expect = [this](int At, bool Condition)
    {
        if (Frames==At && !Condition)
        {
            UE_LOG(LogTemp,Error,TEXT("Watch check failed at %d"),At);
            FPlatformMisc::RequestExitWithStatus(false,53);
        }
    };
    if (Frames==1) { Load(11); Port.Reduced=true; }
    Tap(21,EKeys::H);
    Tap(30,EKeys::Enter);
    if (Frames==40) CheckState=Game.State;
    Tap(49,EKeys::N);
    Expect(70, Book.Night && Port.Night && Game.Turns()==0 && Port.Closed==1);
    Shot(72,TEXT("Watch.png"));
    Tap(75,EKeys::Two);
    Expect(80, Flash>0 && Source<0 && Game.Turns()==0);
    Shot(82,TEXT("Closed.png"));
    Tap(85,EKeys::One);
    Tap(90,EKeys::Two);
    Expect(95, Source==0 && Game.Turns()==0 && Flash>0);
    Tap(98,EKeys::Three);
    Tap(103,EKeys::One);
    Tap(108,EKeys::Three);
    Tap(113,EKeys::Five);
    Expect(120, Missed() && Game.Turns()==1);
    Shot(121,TEXT("Missed.png"));
    Tap(125,EKeys::Enter);
    Expect(132, !Missed() && Game.Turns()==0 && Port.Closed==1);
    Tap(134,EKeys::V);
    Tap(141,EKeys::H);
    Shot(149,TEXT("WatchPlan.png"));
    Tap(153,EKeys::V);
    Tap(157,EKeys::M);
    Tap(162,EKeys::Enter);
    Shot(181,TEXT("NightLift.png"));
    Expect(206, Game.Turns()==1 && Port.Closed==3 && !Port.Busy());
    Tap(210,EKeys::N);
    Expect(218, !Port.Night && Game.State==CheckState && Game.Turns()==1);
    Tap(224,EKeys::N);
    Expect(233, Port.Night && Port.Closed==3 && Game.Turns()==1);
    Tap(238,EKeys::D);
    Tap(282,EKeys::D);
    Expect(291, Game.Turns()==1 && !Book.Demonstrating);
    Tap(287,EKeys::T);
    Tap(294,EKeys::P);
    const bool InitialSize = FParse::Param(FCommandLine::Get(),TEXT("HarborLarge"));
    Expect(301, LargePrint != InitialSize);
    Shot(301,TEXT("WatchGuide.png"));
    Tap(306,EKeys::P);
    Tap(309,EKeys::T);
    Tap(312,EKeys::Tab);
    Expect(319, LargePrint == InitialSize);
    Shot(319,TEXT("WatchLog.png"));
    Tap(323,EKeys::Home);
    Tap(330,EKeys::Enter);
    Tap(337,EKeys::H);
    Tap(345,EKeys::Enter);
    Expect(390, Book.Finished()==1 && OtherBook.Finished()==0 && Finished());
    Shot(395,TEXT("WatchClear.png"));
    if (Frames==406)
    {
        UE_LOG(LogTemp,Display,TEXT("Harbor night watch input verified"));
        FPlatformMisc::RequestExitWithStatus(false,0);
    }
}

void AHarborHUD::BoardCheck()
{
    const auto Tap = [this](int At, const FKey& Key)
    {
        if (Frames!=At && Frames!=At+2) return;
        const bool Down = Frames==At;
        PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    const auto Shot = [this](int At, const TCHAR* File)
    {
        if (Frames==At) FScreenshotRequest::RequestScreenshot(File,true,false);
    };
    const auto Expect = [this](int At, bool Condition, int Code)
    {
        if (Frames!=At || Condition) return;
        UE_LOG(LogTemp,Error,TEXT("Board check failed on frame %d, exit %d"),At,Code);
        FPlatformMisc::RequestExitWithStatus(false,static_cast<uint8>(Code));
    };
    if (Frames==1)
    {
        Load(0);
        Port.Reduced = false;
    }
    Shot(55,TEXT("First.png"));
    Tap(70,EKeys::H);
    Expect(82,Advice.Valid() && Source==Advice.From,30);
    Shot(85,TEXT("Tip.png"));
    Tap(90,EKeys::Enter);
    Shot(110,TEXT("Carry.png"));
    Expect(139,Finished() && Book.Best[0]==1,31);
    Shot(148,TEXT("Clear.png"));

    Tap(152,EKeys::Tab);
    Tap(162,EKeys::End);
    Tap(172,EKeys::Enter);
    Expect(178,Playing() && Game.Level==11 && !Game.Turns(),32);
    Shot(183,TEXT("West.png"));
    Tap(185,EKeys::H);
    Tap(193,EKeys::Enter);
    Shot(213,TEXT("Bridge.png"));
    Tap(235,EKeys::V);
    Expect(246,Game.Turns()==1 && Diagram,33);
    Shot(248,TEXT("Plan.png"));
    Tap(254,EKeys::V);
    Tap(260,EKeys::H);
    Shot(272,TEXT("Advice.png"));
    Tap(282,EKeys::M);
    Tap(288,EKeys::Enter);
    Expect(295,Port.Reduced && !Port.Busy() && !Diagram && Game.Turns()==2,34);
    if (Frames==296) { CheckState=Game.State; CheckTide=Port.Seconds; }
    Tap(303,EKeys::P);
    Shot(310,TEXT("Menu.png"));
    Tap(315,EKeys::Tab);
    Expect(326,Sheet==EHarborSheet::Logbook && Book.InProgress(Game,11),35);
    Shot(328,TEXT("Picker.png"));
    Tap(335,EKeys::Up);
    Tap(344,EKeys::Enter);
    Expect(352,Game.Level==8 && Playing() && Book.InProgress(Game,11),36);
    Shot(358,TEXT("Deep.png"));
    Tap(360,EKeys::Tab);
    Tap(370,EKeys::End);
    Tap(380,EKeys::Enter);
    Expect(390,Game.Level==11 && Playing() && Game.State==CheckState && Game.Turns()==2,37);
    Tap(398,EKeys::D);
    Expect(430,Book.Demonstrating && Game.Turns()==1,38);
    Tap(438,EKeys::D);
    Expect(443,!Book.Demonstrating && Game.State==CheckState && Game.Turns()==2 && Port.Seconds==CheckTide,39);
    Tap(445,EKeys::M);
    Tap(450,EKeys::L);
    Shot(460,TEXT("Other.png"));
    Tap(465,EKeys::Z);
    Expect(506,Game.Turns()==1 && Game.Hint().Distance==Game.Par-1 && !Port.Busy() && Port.Seconds>CheckTide,40);

    const FKey Numbers[]{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
    const FKey Pad[]{EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive};
    if (Frames==507) CheckMove = Game.Hint().Next;
    if (CheckMove.Valid())
    {
        Tap(510,Numbers[CheckMove.From]);
        Expect(516,Source==CheckMove.From,41);
        Tap(520,Pad[CheckMove.To]);
    }
    Expect(563,Game.State==CheckState && Game.Turns()==2 && !Book.Best[11] && !Port.Busy(),42);

    // Probe the same hit tests as a real mouse using logical viewport
    // coordinates only. The unattended game never moves the desktop cursor.
    Tap(565,EKeys::V);
    if (Frames==570)
    {
        CheckMove = Game.Hint().Next;
        Mouse = FVector2D(Wide*.5 + 196.*(CheckMove.From-(Game.Board().Bays()-1)*.5),High*.5);
        Clicking = true;
        Plan();
    }
    Expect(571,Diagram && Source==CheckMove.From,43);
    Tap(575,EKeys::V);
    if (Frames==581)
    {
        const double Along = FPort::CargoAt(CheckMove.To,0,Game.Board().Bays()).Y;
        FVector2D Front;
        if (PlayerOwner->ProjectWorldLocationToScreen({-234,Along,13},Front))
        {
            Mouse = Front/Scale;
            Mouse.Y = FMath::Min(High-146.,Mouse.Y);
            Clicking = true;
            MarkBays();
        }
    }
    Expect(585,!Diagram && Game.Turns()==3 && Port.Busy(),44);
    if (Frames==624)
    {
        const bool Complete = Game.Hint().Distance==Game.Par-3 && !Port.Busy();
        UE_LOG(LogTemp,Display,TEXT("Harbor logbook, chart, reduced motion, demo, number keys and mouse verified %d"),Complete?1:0);
        FPlatformMisc::RequestExitWithStatus(false,Complete?0:45);
    }
}
#endif
