#include "HarborHUD.h"
#include "InstrumentPalette.h"

void AHarborHUD::Header()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const bool Live = Playing();
    const float R = Wide-Margin;
    const float X = R-1012;
    const uint32 State = Book.Balance ? Rust : Book.Night ? Mint : Sand;
    // The operator sees one rigid console in every view. Only the centre
    // of the second rail changes with the active service.
    Solid(0,0,Wide,161,Night);
    Solid(0,0,Wide,3,Edge);
    Solid(0,84,Wide,3,Deep);
    Solid(0,87,Wide,69,0x2C393C);
    Solid(0,87,Wide,1,Edge);
    Solid(0,156,Wide,4,0x586668);
    Solid(0,160,Wide,4,Deep);
    Solid(0,164,Wide,5,Deep,.4f);
    for (float At : {Margin-18,R+18})
        for (float Y : {17.f,69.f,122.f}) Bolt(At,Y);
    Logotype(Margin,13);
    if (Button(G::Left,TEXT(""),TEXT(""),X,13,54,57,false,Live && Game.Level>0)) Visit(Game.Level-1);
    if (Button(G::Right,TEXT(""),TEXT(""),X+248,13,54,57,false,Live && Game.Level<Stages-1)) Visit(Game.Level+1);
    const bool Hot = Live && Hit(X+56,13,190,57);
    Chassis(X+56,13,190,57,Hot?Glow:Blue);
    Solid(X+61,19,4,44,State);
    Label(T(TEXT("DENNÍK"),TEXT("LOGBOOK")),X+76,29,15,Mist,false,true,118);
    Label(FString::Printf(TEXT("%02d / %02d"),Game.Level+1,Stages),X+76,52,24,White);
    Icon(G::Down,X+217,41,White,.95f);
    if (Click(Hot)) Open(EHarborSheet::Logbook);
    Readout(X+325,8,355,69);
    const int Best = Book.Best[Game.Level];
    const auto Score = [&](const FString& Caption,int N,float At,uint32 Hue)
    {
        Label(Caption,At,25,16,Mist,true,true,107);
        Led(N,At,54,24,2,Hue);
    };
    for (int I : {1,2}) Solid(X+325+118*I,18,2,47,Edge,.69f);
    Score(T(TEXT("ŤAHY"),TEXT("LIFTS")),Game.Turns(),X+385,White);
    Score(Book.Night?T(TEXT("LIMIT"),TEXT("LIMIT")):T(TEXT("MINIMUM"),TEXT("PAR")),Game.Par,X+502,Sand);
    if (Book.Night) Score(T(TEXT("HOTOVO"),TEXT("CLEARED")),Book.Finished(),X+619,Mint);
    else Score(T(TEXT("REKORD"),TEXT("BEST")),Best && !Book.Variation?Best:-1,X+619,Mint);
    if (Button(Sound?G::Sound:G::Muted,TEXT(""),TEXT(""),R-300,14,54,56,false,Live)) MenuAction(5);
    if (Button(G::None,Slovak?TEXT("EN"):TEXT("SK"),TEXT(""),R-236,14,64,56,false,Live)) MenuAction(6);
    if (Button(G::Menu,TEXT("Menu"),TEXT("Esc"),R-162,14,162,56,false,Live)) Open(EHarborSheet::Break);

    if (Button(G::Chart,T(TEXT("Plán"),TEXT("Plan")),TEXT("V"),Margin,96,134,49,Diagram && !Finished(),Live && !Finished()))
        Diagram = !Diagram;
    if (Button(Book.Night?G::Sun:G::Moon,Book.Night?T(TEXT("Denná"),TEXT("Day")):
        T(TEXT("Nočná"),TEXT("Night")),TEXT("N"),Margin+143,96,151,49,false,Live))
        ChangeService();
    if (Button(Book.Balance?G::Sun:G::Weight,Book.Balance?T(TEXT("Denná zmena"),TEXT("Day shift")):
        T(TEXT("Protiváha"),TEXT("Counterweight")),TEXT("B"),Margin+303,96,214,49,false,Live))
        ChangeService(true);
    if (Book.Balance) Gauge();
    else if (Book.Night) Timetable();
    else
    {
        // A three-step work order doubles as the first-shift briefing.
        const float Origin = Wide*.5f-146;
        Readout(Origin,94,632,56);
        int Sorted=0;
        for (int I=0; I<Game.Board().Bays()-1; ++I)
        {
            bool Complete=true;
            for (int J=0; J<Game.Board().Depth; ++J)
                Complete &= Game.Board().At(Game.State,I,J)==I+1;
            Sorted+=Complete?1:0;
        }
        const int Step=Port.Busy() || Game.Done()?2:Source>=0?1:0;
        const FString Tasks[3]{T(TEXT("Vyber náklad"),TEXT("Pick cargo")),
            T(TEXT("Vyber cieľ"),TEXT("Place cargo")),Slovak ?
            FString::Printf(TEXT("Zoradené  %d / %d"),Sorted,Game.Board().Bays()-1) :
            FString::Printf(TEXT("Sorted  %d / %d"),Sorted,Game.Board().Bays()-1)};
        for (int I=0; I<3; ++I)
        {
            const float CX = Origin+30+I*204;
            const uint32 Light = Step==I?Sand:I<Step || I==2?Mint:Mist;
            if (I==2 || I<Step) Icon(G::Check,CX,122,Light,.85f);
            else Led(I+1,CX,122,17,1,Light);
            Label(Tasks[I],CX+25,122,18,Light,false,true,I==2?154:129);
            if (I<2) Icon(G::Right,CX+159,122,Edge,.59f);
        }
    }
    if (Button(G::OrbitLeft,TEXT(""),TEXT(""),R-163,96,51,49,false,Live && !Diagram)) Angle = FMath::Max(-32.,Angle-9.);
    if (Button(G::Centre,TEXT(""),TEXT(""),R-107,96,51,49,false,Live && !Diagram)) Angle = FPort::HomeAngle;
    if (Button(G::OrbitRight,TEXT(""),TEXT(""),R-51,96,51,49,false,Live && !Diagram)) Angle = FMath::Min(32.,Angle+9.);
}

void AHarborHUD::Timetable()
{
    using namespace HarborUI;
    const auto& W = Harbor::Watches[Game.Level];
    const int N = static_cast<int>(W.Signals.size());
    const float Left = Wide*.5f-146;
    Readout(Left,94,632,56);
    Icon(EHarborGlyph::Close,Left+26,122,Rust,.79f);
    Label(T(TEXT("UZÁVERA"),TEXT("CLOSED")),Left+47,122,17,White,false,true,103);
    const float Step = FMath::Min(40.f,461.f/N);
    for (int I=0; I<N; ++I)
    {
        const float CX = Left+154+Step*(I+.5f);
        const bool Now = Game.Turns()==I;
        const bool Past = Game.Turns()>I;
        if (Now) Solid(CX-16,101,32,41,Rust);
        else if (!Past) Solid(CX-16,101,32,41,Blue);
        Label(FString::FromInt(W.Closed(I)+1),CX,122,Now?25:22,Now?Deep:Past?Mist:White,true);
        if (Past) Line(CX-12,134,CX+12,110,2.6f,Mint);
    }
}

void AHarborHUD::Gauge()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const float X = Wide*.5f-146;
    const int Goal = Harbor::Assignments[Game.Level].Target;
    Readout(X,94,467,56);
    Label(T(TEXT("VÝŠKA"),TEXT("HEIGHT")),X+14,122,16,Mist,false,true,64);
    Led(Game.Notch,X+101,121,22,1,Flash>0?Rust:Sand);
    const auto At = [X](float Step){return X+137+34*Step;};
    Solid(At(0)-15,137,234,3,Edge);
    for (int I=0; I<7; ++I)
    {
        const float CX = At(float(I));
        const bool Here = I==Game.Notch;
        if (I==Goal) Solid(CX-16,99,32,34,Mint);
        Solid(CX-13,102,26,28,Here?Sand:Deep);
        Label(FString::FromInt(I),CX,116,Here?22:18,Here?Deep:White,true);
        if (I==Goal) Solid(CX-4,134,8,9,Mint);
    }
    // Link the scale's travelling pointer to the actual return pulley. The
    // numbered window still shows the committed state during a transfer.
    const float U = float(FMath::Clamp((Port.Progress-.42)/.26,0.,1.));
    const float Travel = FMath::Lerp(float(Port.PreviousNotch),float(Game.Notch),U*U*(3-2*U));
    const float Stop = At(Travel) + 10.f*RailNudge*FMath::Sin(RailNudge*65.f);
    Solid(Stop-10,134,20,9,Flash>0?Rust:Sand);
    Solid(Stop-2,135,4,7,Deep);
    Label(T(TEXT("CIEĽ"),TEXT("GOAL")),X+372,122,16,Mist,false,true,53);
    Led(Goal,X+443,121,22,1,Mint);
    if (Button(G::Ledger,T(TEXT("Rozbor"),TEXT("Compare")),TEXT("F"),X+474,96,158,49,false,Free()))
        OpenPlanner();
}
