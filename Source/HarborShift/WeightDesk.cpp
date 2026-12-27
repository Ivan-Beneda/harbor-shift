#include "HarborHUD.h"

namespace WeightDesk
{
constexpr uint32 Well = 0x081E1D;
constexpr uint32 Blue = 0x244041;
constexpr uint32 Aqua = 0x74EBD4;
constexpr uint32 Coral = 0xFFA98A;
constexpr uint32 Gold = 0xFFCA62;
constexpr uint32 Bright = 0xFFF9EE;
constexpr uint32 Pale = 0xBFD5E3;
}

FString AHarborHUD::BalanceName(int Index) const
{
    static const TCHAR* Names[][2]{
        {TEXT("Prvý zdvih"),TEXT("First lift")},
        {TEXT("Horný doraz"),TEXT("Upper stop")},
        {TEXT("Okruh"),TEXT("Round trip")},
        {TEXT("Prvý stupeň"),TEXT("First notch")},
        {TEXT("Od nuly"),TEXT("From zero")},
        {TEXT("Plný bubon"),TEXT("Full drum")},
        {TEXT("Tri vrstvy"),TEXT("Three tiers")},
        {TEXT("Úzka medzera"),TEXT("Narrow gap")},
        {TEXT("Dvojité zlato"),TEXT("Twin gold")},
        {TEXT("V strede"),TEXT("Dead centre")},
        {TEXT("Ťažká dvojica"),TEXT("Heavy pair")},
        {TEXT("Odchod lode"),TEXT("Departure")}
    };
    return Names[Index][Slovak ? 0 : 1];
}

FString AHarborHUD::BalanceTip() const
{
    const int Goal = Harbor::Assignments[Game.Level].Target;
    if (Game.Sorted())
        return Slovak ? FString::Printf(TEXT("Náklad sedí. Presúvaj ho cez rezervu a skonči na %d."), Goal) :
            FString::Printf(TEXT("Sorted. Route cargo via the spare to finish at %d."), Goal);
    if (!Game.Turns() && Game.Level == 0)
        return T(TEXT("Začni na móle 3. Doľava odčítaj pruhy, doprava ich pripočítaj."),
            TEXT("Start at bay 3. Left subtracts stripes, right adds them."));
    if (!Game.Turns())
    {
        switch (Game.Level)
        {
            case 1: return T(TEXT("Z výšky 5 sa doprava zmestí len jeden pruh. Skús ísť doľava."),
                TEXT("At 5, only one stripe fits to the right. Try moving left."));
            case 3: return T(TEXT("Na výške 1 nemôžu dva pruhy ísť doľava. Najprv získaj výšku."),
                TEXT("At 1, two stripes cannot move left. Gain height first."));
            case 6: return T(TEXT("Pod hornou vrstvou hľadaj náklad pre tretie mólo."),
                TEXT("Look under the top tier for cargo bound for bay 3."));
            case 7: return T(TEXT("Uvoľni miesto nad dvojicou na druhom móle."),
                TEXT("Make room above the pair in bay 2."));
            case 8: return T(TEXT("Zlaté kontajnery na štvrtom móle potrebujú miesto na treťom."),
                TEXT("The gold pair at bay 4 needs space in bay 3."));
            case 11: return T(TEXT("Na rezervu zdvihneš len jeden pruh. Rozbor porovná obe možnosti."),
                TEXT("Only one stripe can move to the spare. Compare both options."));
            default: break;
        }
    }
    if (Game.Notch == 0)
        return T(TEXT("Si na nule. Presuň náklad doprava, aby sa závažie zdvihlo."),
            TEXT("At zero. Move right to raise the weight."));
    if (Game.Notch == 6)
        return T(TEXT("Si na hornom doraze. Závažie spustíš presunom doľava."),
            TEXT("At the upper stop. Move left to lower the weight."));
    if (Game.Level >= 9 && Game.Notch == 3)
        return T(TEXT("Zo stredu štyri pruhy nepresunieš. Najprv skús ľahší náklad."),
            TEXT("Four stripes cannot move from 3. Shift a lighter box first."));
    if (Game.Notch == Goal)
        return T(TEXT("Výška sedí. Zoraď náklad a vráť sa sem."),
            TEXT("On target. Sort the cargo and come back to this notch."));
    return T(TEXT("Zoraď pruhy a traf cieľ. Vľavo odčítaj pruhy, vpravo pripočítaj."),
        TEXT("Sort and reach the target. Left subtracts stripes, right adds."));
}

void AHarborHUD::OpenPlanner()
{
    if (!Book.Balance || !Free()) return;
    CandidateMoves.Reset();
    int Focus = -1;
    for (int A=0; A<Game.Board().Bays(); ++A)
    for (int B=0; B<Game.Board().Bays(); ++B)
    {
        const Harbor::Move M{A, B};
        if (Game.AfterLift(M)<0) continue;
        if ((A==Source && Focus<0) || (A==Advice.From && B==Advice.To)) Focus = CandidateMoves.Num();
        CandidateMoves.Add(M);
    }
    if (CandidateMoves.IsEmpty()) return;
    Open(EHarborSheet::Planner);
    Cursor = FMath::Max(0,Focus);
    Cue(EHarborCue::Select);
}

void AHarborHUD::Compare(int Index)
{
    if (!CandidateMoves.IsValidIndex(Index)) return;
    Open(EHarborSheet::Play);
    Advice = CandidateMoves[Index];
    Source = Advice.From;
    Remaining = 1 + Game.AfterLift(Advice);
    Cue(EHarborCue::Tip);
}

void AHarborHUD::Planner()
{
    using namespace WeightDesk;
    using G = EHarborGlyph;
    const float X = (Wide-1190)*.5f;
    const float Y = (High-655)*.5f;
    const int Goal = Harbor::Assignments[Game.Level].Target;
    const int Distance = Game.Hint().Distance;
    Shade(X,Y,1190,655);
    Readout(X+34,Y+24,1040,75);
    Icon(G::Ledger,X+65,Y+62,Gold,1.4f);
    Label(T(TEXT("Rozbor ťahov"),TEXT("Compare lifts")),X+106,Y+63,37,Bright);
    Label(Slovak ? FString::Printf(TEXT("Výška  %d      /      Cieľ  %d      /      Do cieľa  %d"),Game.Notch,Goal,Distance) :
        FString::Printf(TEXT("Height  %d      /      Goal  %d      /      Lifts left  %d"),Game.Notch,Goal,Distance),
        X+551,Y+64,21,Aqua,false,true,489);
    if (Button(G::Close,TEXT(""),TEXT(""),X+1097,Y+35,53,53)) { Open(EHarborSheet::Play); return; }
    Label(BalanceTip(),X+48,Y+121,21,Pale,false,false,1090);
    Solid(X+47,Y+157,1096,2,Blue);
    Label(T(TEXT("POVOLENÉ PRESUNY"),TEXT("LEGAL LIFTS")),X+48,Y+189,17,Gold);
    // At most nine legal transfers. There are at most three open bays in
    // a four-bay yard, or two in a five-bay yard.
    for (int I=0; I<CandidateMoves.Num(); ++I)
    {
        const auto M = CandidateMoves[I];
        const int After = Game.AfterLift(M);
        const int Height = Game.Preview(M);
        const float CX = X+46+242*(I%3), CY = Y+218+111*(I/3);
        const bool Hot = Hit(CX,CY,232,101);
        const bool Focus = Cursor==I;
        Solid(CX,CY,232,101,Well);
        Solid(CX+2,CY+2,228,97,Focus?Gold:Hot?0x366273:Blue);
        Solid(CX+2,CY+2,228,3,Focus?Bright:After+1==Distance?Aqua:Pale);
        Solid(CX+14,CY+55,204,1,Focus?Well:Pale,.28f);
        if (Focus) Solid(CX+11,CY+13,4,36,Well);
        const uint32 Ink = Focus?Well:Bright;
        const uint32 Tag = Focus?Well:After+1==Distance?Aqua:Pale;
        Label(FString::FromInt(M.From+1),CX+28,CY+31,27,Ink,true);
        Icon(G::Right,CX+55,CY+31,Ink,.85f);
        Label(FString::FromInt(M.To+1),CX+83,CY+31,27,Ink,true);
        Icon(G::Weight,CX+137,CY+31,Ink,.88f);
        Label(FString::Printf(TEXT("%+d"),Height-Game.Notch),CX+183,CY+31,23,Ink,true);
        Label(Slovak?FString::Printf(TEXT("Výška %d    Ostáva %d"),Height,After):
            FString::Printf(TEXT("Height %d    Left %d"),Height,After),CX+17,CY+73,19,Tag,false,true,173);
        if (After+1==Distance) Icon(G::Check,CX+207,CY+73,Tag,.8f);
        if (Click(Hot)) { Compare(I); return; }
    }
    Readout(X+792,Y+181,352,360);
    for (int I=0; I<5; ++I) Solid(X+816,Y+233+48*I,302,1,0x45736A);
    StripesTape(X+978,Y+204,137,9,0x4A7C74,Well);
    Label(T(TEXT("POSLEDNÉ ŤAHY"),TEXT("RECENT LIFTS")),X+818,Y+209,17,Coral);
    Harbor::Word State = Game.State;
    int Height = Game.Notch;
    if (!Game.Turns())
        Label(T(TEXT("Zatiaľ bez presunov."),TEXT("No lifts yet.")),X+817,Y+264,20,Pale,false,false,290);
    for (int I=0; I<FMath::Min(5,Game.Turns()); ++I)
    {
        const auto M = Game.History[Game.Turns()-1-I];
        const float CY = Y+257+48*I;
        const int Before = Height + Harbor::Counterweight::Delta(Game.Board(),State,M.Inverse());
        Label(FString::Printf(TEXT("%02d"),Game.Turns()-I),X+816,CY,17,Pale,false,true,47);
        Label(FString::FromInt(M.From+1),X+891,CY,23,Bright,true);
        Icon(G::Right,X+915,CY,Bright,.8f);
        Label(FString::FromInt(M.To+1),X+939,CY,23,Bright,true);
        Label(FString::Printf(TEXT("%d %+d = %d"),Before,Height-Before,Height),X+1051,CY,19,Aqua,true,true,135);
        State = Game.Board().Apply(State,M.Inverse());
        Height = Before;
    }
    Label(T(TEXT("Doľava  − pruhy     /     Doprava  + pruhy"),TEXT("Left  − stripes     /     Right  + stripes")),
        X+968,Y+504,18,Pale,true,true,310);
    Icon(G::Check,X+60,Y+574,Aqua,.83f);
    Label(T(TEXT("Najkratšia cesta. Ostáva = ďalšie ťahy po tomto presune."),
        TEXT("Shortest route. Left counts the lifts after this move.")),X+84,Y+574,19,Aqua,false,true,669);
    Label(T(TEXT("Šípky vyberajú. Enter zobrazí ťah na móle. Druhý Enter ho vykoná."),
        TEXT("Use arrows to choose. Enter previews the lift on the quay. Enter again to move.")),X+48,Y+610,20,Bright,false,false,1080);
}
