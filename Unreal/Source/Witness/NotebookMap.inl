// One map underneath both bindings. Changing the view never writes to the
// campaign. Only walking and interacting add ink to the saved survey.
const bool Itinerary=Atlas && ShowRoads && CanTravelHere();
const int Land=Itinerary?11:Region;
const auto Index=IndexFor(Land,ChartFilter);
const int Count=Index.Num();
const int Chosen=FMath::Clamp(Selection,0,FMath::Max(0,Count-1));
const FInkSpot* Focus=Count && !Itinerary?&Index[Chosen]:nullptr;
const bool Local=HereChart()==Land;
const auto Frame=ChartBox(Land);
const auto& SurveyMap=Tale.Atlas;
const bool CloseUp=Magnified && !Itinerary;
const double Zoom=CloseUp?2.7:1.;
const FVector Centre=Focus?Focus->Foot:Local?ChartFeet():FVector(Frame.X+Frame.Width*.5,Frame.Y+Frame.Height*.5,0);
const double PX=Frame.Width/Zoom,PY=Frame.Height/Zoom;
const double CornerX=FMath::Clamp(Centre.X-.5*PX,Frame.X,Frame.X+Frame.Width-PX+1.e-6);
const double CornerY=FMath::Clamp(Centre.Y-.5*PY,Frame.Y,Frame.Y+Frame.Height-PY+1.e-6);
constexpr float AX=36,AY=145,BX=444,BY=433;
auto Plot=[&](double X,double Y)
{
    return FVector2D(AX+(X-CornerX)*(BX-AX)/PX,AY+(Y-CornerY)*(BY-AY)/PY);
};
auto Within=[&](const FVector2D& P,double Pad=0.)
{
    return P.X>=AX+Pad && P.X<=BX-Pad && P.Y>=AY+Pad && P.Y<=BY-Pad;
};
auto SeenAt=[&](double X,double Y)
{
    const auto Cell=ChartCell(Land,{X,Y,0});
    return SurveyMap.Seen(Land,Cell.X,Cell.Y);
};
auto MapLine=[&](double X,double Y,double U,double V,FLinearColor Tint,float Weight=1.4f)
{
    const auto A=Plot(X,Y),B=Plot(U,V);
    double Start=0.,End=1.;
    auto ClipAxis=[&](double Origin,double D,double Low,double High)
    {
        if(FMath::Abs(D)<.0001)return Origin>=Low && Origin<=High;
        const double L1=(Low-Origin)/D,L2=(High-Origin)/D;
        Start=FMath::Max(Start,FMath::Min(L1,L2));End=FMath::Min(End,FMath::Max(L1,L2));return End>Start;
    };
    if(!ClipAxis(A.X,B.X-A.X,AX,BX) || !ClipAxis(A.Y,B.Y-A.Y,AY,BY))return;
    const auto First=A+(B-A)*Start,Last=A+(B-A)*End;
    Quill(First.X,First.Y,Last.X,Last.Y,Tint,Weight);
};
auto MapWash=[&](double X,double Y,double DX,double DY,FLinearColor Tint)
{
    const auto A=Plot(X,Y),B=Plot(X+DX,Y+DY);
    const double X1=FMath::Max(double(AX),A.X),Y1=FMath::Max(double(AY),A.Y);
    const double X2=FMath::Min(double(BX),B.X),Y2=FMath::Min(double(BY),B.Y);
    if(X2>X1 && Y2>Y1)Sheet(X1,Y1,X2-X1,Y2-Y1,Tint);
};
auto MapIcon=[&](double WX,double WY,int Shape)
{
    const auto At=Plot(WX,WY);
    if(!Within(At,13) || !SeenAt(WX,WY))return;
    const float X=At.X,Y=At.Y;
    auto PenLine=[&](int X1,int Y1,int X2,int Y2){Quill(X+X1,Y+Y1,X+X2,Y+Y2,Shape==4?BlueInk:Faded,1.4f);};
    if(Shape==4)
    {
        PenLine(-9,2,9,2);PenLine(-9,2,-5,6);PenLine(-5,6,5,6);PenLine(5,6,9,2);
        PenLine(0,-10,0,1);PenLine(0,-10,-6,-1);PenLine(-6,-1,0,-1);
    }
    else if(Shape==7 || Shape==2)
    {
        PenLine(1,7,0,-3);PenLine(0,3,-4,0);PenLine(0,2,5,-3);
        Loop(X-3,Y-3,4,ChartInk(TradeThread),1.15f);Loop(X+3,Y-5,4,ChartInk(TradeThread),1.15f);
    }
    else if(Shape==5)
    {
        Loop(X,Y,6,BlueInk);PenLine(-8,-4,-8,6);PenLine(8,-4,8,6);PenLine(-9,-4,9,-4);
    }
    else
    {
        PenLine(-10,5,0,-7);PenLine(0,-7,9,5);PenLine(9,5,-10,5);
        if(Shape==1)PenLine(0,-7,1,5);
        else {PenLine(-2,4,2,-3);PenLine(2,4,4,0);PenLine(-6,4,0,-4);}
    }
};
Write(Itinerary?TEXT("Lake roads"):CloseUp?TEXT("Detail"):TEXT("Survey"),36,125,24,BlueInk,200);
int Known=0;
for(int I=0;I<12;I++)for(int J=0;J<8;J++)Known+=int(SurveyMap.Seen(Land,I,J));
Write(FString::Printf(TEXT("%d%%   explored"),Known*100/96),444,125,23,Faded,152,2);
Sheet(AX,AY,BX-AX,BY-AY,FLinearColor(.931f,.806f,.565f));
{
    // R switches only the journey planner to the western roads.
    const int TerrainSheet=Land;
#include "AtlasTerrain.inl"
}
// Cover unknown cells completely, even across a road or a building. The
// crosshatching and the slightly uneven border belong to the blank paper.
const FLinearColor Fog(.596f,.467f,.293f),Hatch(.268f,.18f,.078f,.23f);
const double CW=Frame.Width/12.,CH=Frame.Height/8.;
for(int J=0;J<8;J++)for(int I=0;I<12;I++)
{
    if(SurveyMap.Seen(Land,I,J))continue;
    const double GX=Frame.X+I*CW,GY=Frame.Y+J*CH;
    if(!Within(Plot(GX+.5*CW,GY+.5*CH),-19.*Zoom))continue;
    MapWash(GX,GY,CW+.01,CH+.01,Fog);
    for(int H0=0;H0<3;++H0)
    {
        const double U=(.14+.245*H0)*CW;
        MapLine(GX+U,GY+.8*CH,GX+U+.245*CW,GY+.47*CH,Hatch,.85f);
    }
    if(SurveyMap.Seen(Land,I-1,J))MapLine(GX,GY,GX,GY+CH,Pencil);
    if(SurveyMap.Seen(Land,I+1,J))MapLine(GX+CW,GY,GX+CW,GY+CH,Pencil);
    if(SurveyMap.Seen(Land,I,J-1))MapLine(GX,GY,GX+CW,GY,Pencil);
    if(SurveyMap.Seen(Land,I,J+1))MapLine(GX,GY+CH,GX+CW,GY+CH,Pencil);
}
for(float Y:{AY,BY})Quill(AX,Y,BX,Y,Faded,1.7f);
for(float X:{AX,BX})Quill(X,AY,X,BY,Faded,1.7f);
auto CaptionAt=[&](double WX,double WY,const TCHAR* Label)
{
    const auto P=Plot(WX,WY);
    if(!Within(P,14) || !SeenAt(WX,WY))return;
    const float XX=FMath::Clamp(float(P.X),AX+44,BX-44);
    Sheet(XX-41,P.Y-11,82,22,FLinearColor(.897f,.765f,.529f,.94f));
    Write(Label,XX,P.Y,21,Faded,79,1);
};
if(Land==11)
{
    for(int I=1;I<=7;I++)if(SurveyMap.Visited(I))
    {
        const auto& Pt=West::Centers[I];const double WY=Pt.Y+West::South;
        if(Itinerary)
        {
            const auto P=Plot(Pt.X,WY);
            Loop(P.X,P.Y,11,Faded);Write(FString::FromInt(I),P.X,P.Y,22,Sepia,18,1);
        }
        else if(I<=3 || CloseUp)CaptionAt(Pt.X,WY+(I==2?-2100:2000),West::Names[I]);
    }
}
else if(Land==0)
{
    CaptionAt(-5370,-950,TEXT("Gate"));CaptionAt(-2910,865,TEXT("Market"));CaptionAt(1280,-965,TEXT("Landing"));
}
else if(Land==8){CaptionAt(-15200,-825,TEXT("Camp"));CaptionAt(-16400,760,TEXT("Ford"));}
else if(Land==9){CaptionAt(-5000,297910,TEXT("Cave"));CaptionAt(-555,299315,TEXT("Arbel"));}
else if(Land==10)CaptionAt(6100,-420,TEXT("Springs"));
// The silhouette and the letter both identify a branch even in greyscale.
auto Seal=[&](float X,float Y,int K,bool Highlight)
{
    const auto Dye=ChartInk(K);
    if(Highlight)Loop(X,Y,16.5f,Sepia,1.9f);
    const bool Square=K==FamilyThread || K==CourtThread;
    for(int I=-12;I<=12;I+=2)
    {
        float Span=K==MainThread?14.f-.76f*FMath::Abs(I):
                   Square?12.f:FMath::Sqrt(FMath::Max(1.f,157.f-I*I));
        Sheet(X-Span,Y+I-1,2*Span,2.1f,Dye);
    }
    if(K==HomeThread)
    {
        Quill(X-8,Y,X,Y-7,Vellum,2);Quill(X,Y-7,X+8,Y,Vellum,2);
        Quill(X-5,Y-1,X-5,Y+6,Vellum,2);Quill(X+5,Y-1,X+5,Y+6,Vellum,2);
        Quill(X-5,Y+6,X+5,Y+6,Vellum,2);
    }
    else if(K==FoodThread)
    {
        // A steaming bowl, legible even in the small list seals.
        Quill(X-8,Y,X+8,Y,Vellum,2);
        Quill(X-7,Y,X-4,Y+6,Vellum,2);Quill(X+7,Y,X+4,Y+6,Vellum,2);
        Quill(X-4,Y+6,X+4,Y+6,Vellum,2);
        for(int Steam:{-3,3})Quill(X+Steam-1,Y-3,X+Steam+1,Y-7,Vellum,1.9f);
    }
    else if(K==StudyThread)
    {
        // A scroll unrolled between two staves.
        for(float Edge:{-6.f,6.f})Quill(X+Edge,Y-8,X+Edge,Y+8,Vellum,2);
        for(float Line:{-5.f,5.f})Quill(X-6,Y+Line,X+6,Y+Line,Vellum,1.8f);
        Quill(X-3,Y,X+3,Y,Vellum,1.6f);
    }
    else
    {
        const TCHAR* Letter[]={TEXT("M"),TEXT("F"),TEXT("S"),TEXT("T"),TEXT("C"),TEXT("R"),TEXT("P")};
        Write(Letter[K],X,Y+1,22,K==MainThread?FLinearColor(.021f,.003f,.008f):FLinearColor(.99f,.936f,.792f),17,1);
    }
};
TArray<FVector2D,TInlineAllocator<64>> Taken;
const auto FeetOnPaper=Plot(ChartFeet().X,ChartFeet().Y);
if(Local && Within(FeetOnPaper) && !Itinerary)
{
    const float X=FMath::Clamp(float(FeetOnPaper.X),AX+10,BX-10);
    const float Y=FMath::Clamp(float(FeetOnPaper.Y),AY+10,BY-10);
    Taken.Add(FVector2D(X,Y));
    Loop(X,Y,9,Sepia,2.f);Loop(X,Y,6,Vellum,5.f);
    const double Radians=Lake.Aboard?Lake.Bearing:FMath::DegreesToRadians(PC->GetControlRotation().Yaw);
    const float DX=FMath::Cos(Radians),DY=FMath::Sin(Radians);
    for(float Sgn:{-1.f,1.f})
        Quill(X+DX*7,Y+DY*7,X-4*DX+4*DY*Sgn,Y-4*DY-4*DX*Sgn,BlueInk,2.4f);
}
TArray<int,TInlineAllocator<64>> Drawn;
if(!Itinerary)
{
    // Keep the exact anchor as a dot, with short leaders where a cluster of
    // conversations or several tasks share a counter. Focus has first pick.
    for(int N=0;N<Count;++N)
    {
        const auto& Entry=Index[(Chosen+N)%Count];
        const auto P=Plot(Entry.Foot.X,Entry.Foot.Y);
        if(!Within(P))continue;
        FVector2D Best=P;
        bool Placed=false;
        for(int TrialPin=0;TrialPin<=24;TrialPin++)
        {
            const double Theta=TrialPin*2.399963;
            const double Radius=TrialPin==0?0.:TrialPin<=6?32.:TrialPin<=14?54.:76.;
            const FVector2D Candidate=P+FVector2D(FMath::Cos(Theta),FMath::Sin(Theta))*Radius;
            if(!Within(Candidate,17))continue;
            bool Near=false;
            for(const auto& Old:Taken)if((Old-Candidate).SizeSquared()<32.*32.){Near=true;break;}
            if(!Near){Best=Candidate;Placed=true;break;}
        }
        if(!Placed)continue;
        Taken.Add(Best);Drawn.Add((Chosen+N)%Count);
        if((Best-P).SizeSquared()>4.)
        {
            Quill(P.X,P.Y,Best.X,Best.Y,ChartInk(Entry.Kind),1.55f);
            Loop(P.X,P.Y,2.4f,ChartInk(Entry.Kind),2.3f);
        }
    }
    const int Offset=Local && Within(FeetOnPaper)?1:0;
    // Collapse a crowded site to the selected pin when space runs out.
    for(int N=Taken.Num()-1;N>=Offset;--N)
    {
        const auto& Spot=Index[Drawn[N-Offset]];
        Seal(Taken[N].X,Taken[N].Y,Spot.Kind,Spot.Id==Focus->Id);
    }
}
if(Itinerary)
{
    Write(TEXT("Roads from here"),515,134,31,Sepia);
    for(int I=1;I<=7;I++)
    {
        const float Y=143+39.f*I;
        Write(FString::FromInt(I),528,Y,26,RedOchre,24,1);
        Write(SurveyMap.Visited(I)?West::Names[I]:TEXT("Untraveled road"),555,Y,27,SurveyMap.Visited(I)?Sepia:Faded,241);
        if(Valley.Area==I)Write(TEXT("Here"),922,Y,25,BlueInk,111,2);
    }
    const auto AtHour=PeriodAt((Tale.Minute+Tale.Practice.TripMinutes())%MinutesPerDay);
    Write(FString(TEXT("Lake roads    "))+Periods[AtHour].Title,518,461,24,BlueInk,209);
    Write(Tale.Bank && !Valley.Area?TEXT("9   Temple    1 day"):TEXT("9   Temple    3 days"),920,461,24,RedOchre,175,2);
}
else
{
    const int First=(Chosen/5)*5;
    const auto FilterTitle=ChartFilter<0?TEXT("All marks"):ThreadName(ChartFilter);
    Write(FilterTitle,516,139,33,Sepia,226);
    Write(FString::Printf(TEXT("%d / %d"),Count?Chosen+1:0,Count),922,138,25,Faded,95,2);
    if(Count)
    {
        for(int I=First;I<Count && I<First+5;I++)
        {
            const float Y=187.f+44.f*(I-First);
            const auto& Item=Index[I];
            if(Chosen==I)
            {
                Sheet(510,Y-20,417,39,FLinearColor(.42f,.19f,.05f,.12f));
                Quill(554,Y+18,887,Y+17,Pencil);
            }
            Seal(532,Y,Item.Kind,false);
            Write(Item.Name,557,Y,27,Item.Done?Faded:Sepia,325);
            if(Item.Done)
            {
                Quill(897,Y,902,Y+6,BlueInk,2);Quill(902,Y+6,914,Y-8,BlueInk,2);
            }
            if(Item.Id==TrackedInk)Loop(532,Y,16,Sepia,2);
        }
        Quill(516,390,925,391,Pencil);
        Write(ThreadName(Focus->Kind),518,414,27,RedOchre,118);
        const bool Open=Focus->KnownTime && Focus->Hours.Open(Tale);
        const TCHAR* Status=Focus->Done?TEXT("Done"):Focus->Kind==HomeThread?TEXT("Bed and table"):
            Focus->Id==142?TEXT("Way back"):Focus->Kind==FoodThread && Open?(Tale.Traits.MealWait()?TEXT("Already fed"):TEXT("G   Eat")):
            Focus->Kind==StudyThread && Open?(Focus->Id==146 && Tale.Traits.StudyWait()?TEXT("Rest before practice"):TEXT("E   Study")):
            Focus->Kind==StreetThread?Focus->Hours.Window.Note:Open?TEXT("Open"):Focus->Hours.Note(Tale);
        Write(Status,924,414,25,Open?BlueInk:Faded,276,2);
        Write(Local?(TrackedInk==Focus->Id?TEXT("E   Clear"):TEXT("E   Track")):TEXT("Away"),517,464,24,BlueInk,138);
        Write(TEXT("Up / Down   Select"),925,464,23,Faded,200,2);
    }
    else
    {
        DrawSkiff(715,235);
        Write(TEXT("No marks here yet."),718,305,31,Sepia,376,1);
        Write(TEXT("Walk to uncover the land."),718,354,25,Faded,355,1);
        Write(TEXT("Speak or act to mark a place."),718,391,25,Faded,365,1);
    }
}
if(!Itinerary)
{
    Write(TEXT("Left / Right   Region"),36,464,23,BlueInk,170);
    Write(TEXT("F   Filter"),250,464,23,Faded,90,1);
    Write(CloseUp?TEXT("V   Wide"):TEXT("V   Zoom"),444,464,23,BlueInk,93,2);
}
else Write(TEXT("Names appear as you travel."),36,464,24,Faded,400);
