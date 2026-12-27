#include "HarborHUD.h"
#include "InstrumentPalette.h"

void AHarborHUD::Menu()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const float X = (Wide-1032)*.5f;
    const float Y = (High-640)*.5f;
    Shade(X,Y,1032,640);
    Manual(X+26,Y+24,475,592);
    Solid(X+41,Y+94,442,3,Print);
    Icon(G::Crane,X+68,Y+63,Print,1.3f);
    Label(T(TEXT("Prestávka"),TEXT("On break")),X+114,Y+60,36,Print);
    Label(FString::Printf(TEXT("HS  /  %02d"),Game.Level+1),X+461,Y+64,18,Sea,true,true,64);
    for (int I=0; I<8; ++I)
    {
        const float CY = Y+81+I*66;
        Solid(X+22,CY-6,13,12,Deep);
        Solid(X+15,CY-3,19,6,Edge);
        Solid(X+17,CY-2,16,2,Mist);
    }
    for (int I=0; I<3; ++I) Solid(X+46,Y+196+40*I,427,1,Rule);
    for (int I=0; I<5; ++I) Solid(X+45,Y+453+31*I,433,1,Rule);
    Label(T(TEXT("AKO HRAŤ"),TEXT("YARD RULES")),X+48,Y+128,18,Sea);
    Label(T(TEXT("1.  Vyber horný kontajner."),TEXT("1.  Pick a top container.")),X+48,Y+178,21,Print,false,true,426);
    Label(T(TEXT("2.  Vyber mólo s voľným miestom."),TEXT("2.  Pick a bay with room.")),X+48,Y+218,21,Print,false,true,426);
    Label(T(TEXT("3.  Zoraď náklad podľa pruhov."),TEXT("3.  Match each bay’s stripe count.")),X+48,Y+258,21,Print,false,true,426);
    Label(Book.Balance?T(TEXT("Doprava pripočítaj pruhy, doľava ich odčítaj."),TEXT("Right adds the stripes. Left subtracts them.")):
        Book.Night?T(TEXT("Dodrž limit. Uzávery čítaj zľava doprava."),TEXT("Meet the limit. Read closures left to right.")):
        T(TEXT("Rezerva vpravo slúži na odkladanie."),TEXT("Use the spare bay on the right to park cargo.")),X+48,Y+315,20,Print,false,false,422);
    Label(Book.Balance?T(TEXT("Zostaň v rozsahu 0 – 6 a skonči na cieli."),TEXT("Stay within 0–6. Finish at the target notch.")):
        Book.Night?T(TEXT("Mólo s krížikom je na jeden ťah uzavreté."),TEXT("The marked bay is closed for one lift.")):
        T(TEXT("Nakoniec musí zostať prázdna."),TEXT("Leave it empty when you finish.")),X+48,Y+346,20,Print,false,false,422);
    Solid(X+48,Y+389,428,2,Print);
    Label(T(TEXT("OVLÁDANIE"),TEXT("CONTROLS")),X+48,Y+425,18,Sea);
    const auto Help = [&](int Row, const FString& Key, const FString& Action)
    {
        const float CY = Y+468+31*Row;
        Label(Key,X+48,CY,19,Sea,false,true,135);
        Label(Action,X+205,CY,19,Print,false,false,264);
    };
    Help(0,TEXT("1 – 5"),T(TEXT("Výber móla"),TEXT("Pick a bay")));
    Help(1,TEXT("Q / E      C"),T(TEXT("Otáčanie a stred kamery"),TEXT("Orbit and centre camera")));
    Help(2,TEXT("V      H      D"),T(TEXT("Plán, tip, ukážka"),TEXT("Plan, hint, demo")));
    Help(3,TEXT("Z      R"),T(TEXT("Späť, odznova"),TEXT("Undo, restart")));
    Help(4,TEXT("N     B     F"),T(TEXT("Noc, protiváha, rozbor"),TEXT("Night, weight, compare")));

    const auto Yes = T(TEXT("Zap."),TEXT("On"));
    const auto No = T(TEXT("Vyp."),TEXT("Off"));
    const FString Captions[MenuCount]{
        T(TEXT("Pokračovať"),TEXT("Resume")),
        T(TEXT("Denník zmien"),TEXT("Shift log")),
        (Book.Balance || Book.Night)?T(TEXT("Denná zmena"),TEXT("Day shift")):T(TEXT("Zamiešať náklad"),TEXT("Shuffle cargo")),
        (Book.Balance || Book.Night)?T(TEXT("Odznova"),TEXT("Restart")):T(TEXT("Pôvodné rozloženie"),TEXT("Original layout")),
        T(TEXT("Obmedziť pohyb"),TEXT("Reduce motion")),
        T(TEXT("Zvuk"),TEXT("Sound")),
        T(TEXT("Jazyk"),TEXT("Language")),
        T(TEXT("Väčšie písmo"),TEXT("Large text")),
        T(TEXT("Ukončiť hru"),TEXT("Quit game"))
    };
    const FString Keys[MenuCount]{TEXT("Esc"),TEXT("Tab"),TEXT(""),TEXT(""),TEXT("M"),TEXT("S"),TEXT("L"),TEXT("T"),TEXT("")};
    for (int I=0; I<MenuCount; ++I)
    {
        const float CX = X+523;
        const float CY = Y+28+I*59;
        const bool Hot = Hit(CX,CY,462,56);
        const bool Focus = Cursor==I;
        const uint32 Ink = Focus?Deep:White;
        Solid(CX,CY,462,56,Deep);
        Solid(CX+2,CY+2,458,51,Focus?Sand:Hot?Glow:Blue);
        Solid(CX+3,CY+2,456,2,Focus?White:Edge);
        if (Focus) Solid(CX+7,CY+12,5,32,Deep);
        Label(Captions[I],CX+23,CY+28,21,Ink,false,true,I>=4 && I<=7?233:353);
        if (I>=4 && I<=7)
        {
            const FString Setting = I==6 ? T(TEXT("Slovenčina"),TEXT("English")) : (I==5?Sound:I==7?LargePrint:Port.Reduced)?Yes:No;
            if (I!=6)
            {
                const bool On = I==5?Sound:I==7?LargePrint:Port.Reduced;
                Solid(CX+260,CY+13,62,30,Deep);
                Solid(CX+263,CY+16,56,24,On?Sea:0x273337);
                Solid(CX+(On?291:263),CY+16,28,24,On?Mint:Mist);
                for (int K : {0,1,2}) Solid(CX+(On?298:270)+K*6,CY+19,2,18,Edge,.5f);
            }
            Label(Setting,CX+(I==6?323:353),CY+28,19,Focus?Deep:Mint,true,true,I==6?118:51);
        }
        if (!Keys[I].IsEmpty())
        {
            Panel(CX+391,CY+12,50,32,Focus?0xF5A724:Deep);
            Label(Keys[I],CX+416,CY+28,16,Focus?Deep:Mist,true);
        }
        else Icon(G::Right,CX+416,CY+28,Ink,.85f);
        if (Click(Hot)) { Cursor = I; MenuAction(I); return; }
    }
    const FString HelpText = Cursor==2 && (Book.Balance || Book.Night) ?
        T(TEXT("Rozpracovaná zmena zostane uložená."),TEXT("Your current shift will be saved.")) :
        Cursor==2 || Cursor==3 ?
        T(TEXT("Nahradí aktuálne rozloženie a vynuluje ťahy."),TEXT("Replaces this layout and resets your lifts.")) :
        T(TEXT("Šípky vyberajú, Enter potvrdí výber."),TEXT("Use the arrows to choose and Enter to confirm."));
    Readout(X+523,Y+566,462,45);
    Label(HelpText,X+754,Y+588,18,Mist,true,false,444);
}

void AHarborHUD::Picker()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const float X = (Wide-1128)*.5f;
    const float Y = (High-678)*.5f;
    Shade(X,Y,1128,678);
    Label(Book.Balance?T(TEXT("Protiváha"),TEXT("Counterweight")):
        Book.Night?T(TEXT("Nočná služba"),TEXT("Night watch")):T(TEXT("Denník zmien"),TEXT("Shift log")),X+46,Y+58,40,White);
    Readout(X+448,Y+28,556,63);
    Icon(G::Check,X+488,Y+59,Mint);
    Label(Slovak?FString::Printf(TEXT("Hotovo  %d / %d"),Book.Finished(),Stages):
        FString::Printf(TEXT("Cleared  %d / %d"),Book.Finished(),Stages),X+512,Y+59,21,White);
    Icon(G::Medal,X+741,Y+59,Sand,1.3f);
    Label(Slovak?FString::Printf(TEXT("Na minimum  %d / %d"),Book.Finished(true),Stages):
        FString::Printf(TEXT("At par  %d / %d"),Book.Finished(true),Stages),X+766,Y+59,21,White);
    if (Button(G::Close,TEXT(""),TEXT(""),X+1030,Y+32,52,52))
    {
        Open(FromBreak?EHarborSheet::Break:EHarborSheet::Play);
        return;
    }
    Manual(X+32,Y+107,1064,471);
    for (int I=0; I<4; ++I)
    {
        const float CY=Y+165+I*114;
        Solid(X+22,CY-6,22,12,Deep);
        Solid(X+19,CY-3,24,6,Edge);
        Solid(X+21,CY-2,21,2,Mist);
        if (I<3) Solid(X+45,CY+56,1036,2,Rule);
    }
    for (int I=0; I<3; ++I) Solid(X+186+300*I,Y+116,2,444,Rule);
    for (int I=0; I<Stages; ++I)
    {
        const auto Stage = Harbor::Schedule[I];
        const int Minimum = Book.Minimum(I);
        const float CY = Y+117+114*(I/3);
        if (I%3==0)
        {
            const int N = Stage.Colors+1;
            const FString Bays = Slovak ? (N==5 ? FString(TEXT("5 mól")) :
                FString::Printf(TEXT("%d móla"),N)) : FString::Printf(TEXT("%d bays"),N);
            Label(Bays,X+61,CY+36,22,Print);
            Label(Slovak?FString::Printf(TEXT("%d vrstvy"),Stage.Depth) :
                FString::Printf(TEXT("%d tiers"),Stage.Depth),X+61,CY+70,19,Sea,false,false);
        }
        const float CX = X+193+300*(I%3);
        const bool Hot = Hit(CX,CY,288,101);
        const bool Current = I == Game.Level;
        const bool Focus = I == Cursor;
        const bool Parked = Book.InProgress(Game,I);
        const int Record = Book.Best[I];
        const uint32 Soft = Focus?Mist:Print;
        if (Focus || Hot) Solid(CX,CY,288,101,Focus?Blue:0xE2DABF);
        if (Focus) Solid(CX,CY,5,101,Sand);
        Solid(CX+8,CY+50,272,1,Focus?Edge:Rule);
        Solid(CX+13,CY+9,49,35,Focus?Sand:Print);
        Label(FString::Printf(TEXT("%02d"),I+1),CX+37,CY+27,23,Focus?Print:Paper,true);
        if (Current || Parked || Book.Balance)
        {
            const FString State = Current ? T(TEXT("TERAZ"),TEXT("CURRENT")) : Parked ? T(TEXT("POKRAČOVAŤ"),TEXT("RESUME")) :
                BalanceName(I);
            Label(State,CX+151,CY+28,17,Focus?Mint:Sea,true,true,162);
        }
        if (Record)
            Icon(Record==Minimum?G::Medal:G::Check,CX+259,CY+26,Focus?Sand:Sea,1.1f);
        const auto Best = Record?FString::FromInt(Record):FString(TEXT("–"));
        Label(Slovak?FString::Printf(TEXT("Minimum  %d     Rekord  %s"),Minimum,*Best):
            FString::Printf(TEXT("Par  %d      Best  %s"),Minimum,*Best),CX+14,CY+74,19,Soft,false,true,251);
        if (Click(Hot)) { Visit(I); return; }
    }
    Readout(X+31,Y+591,1065,54);
    Label(T(TEXT("Šípky vyberajú   /   Enter otvorí zmenu   /   Esc späť"),
        TEXT("Arrows to select   /   Enter to open   /   Esc to return")),X+48,Y+618,18,White,false,true,492);
    Label(T(TEXT("Postup a nastavenia sa ukladajú v počítači."),
        TEXT("Progress and settings are saved on this computer.")),X+565,Y+618,18,Mist,false,false,518);
}

void AHarborHUD::Result()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const float X = (Wide-704)*.5f;
    const float Y = High-452+float(FMath::Square(1.-ArrivalTime))*39;
    const bool DemoOn = Book.Demonstrating;
    const bool Perfect = Game.Turns()==Game.Par;
    const auto Headline = DemoOn ? T(TEXT("Koniec ukážky"),TEXT("Demo complete")) :
        Perfect ? T(TEXT("Bez jediného ťahu navyše"),TEXT("Right on par")) :
        T(TEXT("Loď môže odplávať"),TEXT("Cleared for departure"));
    const auto Note = DemoOn ? T(TEXT("TVOJ POSTUP ZOSTAL ZACHOVANÝ"),TEXT("YOUR POSITION IS SAFE")) :
        Book.Balance ? T(TEXT("PROTIVÁHA     /     ZÁVAŽIE NA CIELI"),TEXT("COUNTERWEIGHT     /     ON TARGET")) :
        Book.Night ? T(TEXT("NOČNÁ SLUŽBA     /     V LIMITE"),TEXT("NIGHT WATCH     /     ON SCHEDULE")) :
        NewBest ? T(TEXT("NOVÝ REKORD"),TEXT("NEW BEST")) :
        Book.Variation ? T(TEXT("ZAMIEŠANÝ NÁKLAD"),TEXT("SHUFFLED CARGO")) : T(TEXT("ZMENA HOTOVÁ"),TEXT("SHIFT CLEARED"));
    Chassis(X-9,Y-10,722,315,Night,true);
    Manual(X+15,Y+6,674,185);
    for (int I=0; I<44; ++I) Solid(X+31+I*14.7f,Y+69,8,2,Print,.62f);
    Icon(Perfect?G::Medal:G::Check,X+53,Y+39,Sea,1.23f);
    Label(Note,X+81,Y+39,18,Sea,false,true,390);
    Label(FString::Printf(TEXT("HS   /   %02d   /   12"),Game.Level+1),X+582,Y+39,17,Print,true,true,153);
    Label(Headline,X+352,Y+105,35,Print,true,true,620);
    for (int I=0; I<6; ++I)
        for (const float U : {X+19,X+676}) Solid(U,Y+21+I*28,8,10,Night);
    Label(Slovak?FString::Printf(TEXT("Ťahy  %d      /      Minimum  %d"),Game.Turns(),Game.Par):
        FString::Printf(TEXT("Lifts  %d      /      Par  %d"),Game.Turns(),Game.Par),X+352,Y+153,22,Sea,true);
    if (Button(G::Chart,T(TEXT("Denník"),TEXT("Logbook")),TEXT("Tab"),X+34,Y+206,228,60)) Open(EHarborSheet::Logbook);
    const FString Next = DemoOn?T(TEXT("Späť k hre"),TEXT("Return to my position")):
        Game.Level==Stages-1?T(TEXT("Prvá zmena"),TEXT("First shift")):T(TEXT("Ďalšia zmena"),TEXT("Next shift"));
    if (Button(G::Right,Next,TEXT("Enter"),X+276,Y+206,394,60,true)) Advance();
}
