// Thin HUD, anchored to the current player viewport, in 720p reference units.
void FWitnessModule::Draw(AHUD* HUD,UCanvas* Canvas)
{
    if(!HUD||!Canvas||!Active.IsValid()||HUD->GetWorld()!=Active.Get())return;
    if(Streaming && StreamProbe>0)
        HUD->DrawRect(FLinearColor(0,1,0),0,0,Canvas->SizeX*.035f,Canvas->SizeY*.05f);
    if(Walk.Hide && !LightMenu)return;
    APlayerController* PC=Active->GetFirstPlayerController();
    if(!PC)return;
    const float S=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if(S<=0)return;
    const float W=Canvas->SizeX/S, H=Canvas->SizeY/S, C=W*.5f;
    const FLinearColor Ink(.012f,.015f,.016f,.84f), Paper(1.f,.934f,.79f), Amber(.98f,.667f,.294f), Mist(.733f,.767f,.716f);
    auto Rect=[&](float X,float Y,float Width,float Height,FLinearColor Color){ HUD->DrawRect(Color,X*S,Y*S,Width*S,Height*S); };
    auto Text=[&](const FString& Words,float X,float Y,float Size,FLinearColor Color,bool Center=false,float Limit=1100.f)
    {
        float TW=0,TH=0;
        UFont* Font=Campaign && Size>=21.f && BookFace.IsValid()?BookFace.Get():GEngine->GetMediumFont();
        HUD->GetTextSize(Words,TW,TH,Font,1);
        const float Scale=FMath::Min(Size/FMath::Max(1.f,TH),Limit/FMath::Max(1.f,TW));
        const float Left=(Center?X-TW*Scale*.5f:X)*S;
        HUD->DrawText(Words,FLinearColor(0,0,0,.8f),Left+S,(Y+1)*S,Font,Scale*S);
        HUD->DrawText(Words,Color,Left,Y*S,Font,Scale*S);
    };
    auto Stroke=[&](float X,float Y,float U,float V,FLinearColor Color,float T)
    { HUD->DrawLine(X*S,Y*S,U*S,V*S,Color,T*S); };
    auto Gem=[&](float X,float Y,float R,FLinearColor Color)
    {
        for(int I : {-1,1}) for(int K : {-1,1}) Stroke(X+I*R,Y,X,Y+K*R,Color,2);
    };
    if(Campaign)
    {
        // Feather the margins of subtitles, with a solid center for legibility.
        auto Wash=[&](float X,float Y,float Width,float Height,float Alpha,float Fade)
        {
            FLinearColor Shade(.007f,.009f,.009f,Alpha);
            Rect(X+Fade,Y,Width-2*Fade,Height,Shade);
            for(int I=0;I<14;I++)
            {
                Shade.A=Alpha*FMath::SmoothStep(0.f,14.f,I+.5f);
                Rect(X+I*Fade/14,Y,Fade/14,Height,Shade);
                Rect(X+Width-(I+1)*Fade/14,Y,Fade/14,Height,Shade);
            }
        };
        auto Heading=[&](FString Chapter,FString Task)
        {
            Wash(6,22,436,76,.69f,46);
            Rect(34,36,2,46,Amber);
            Text(Chapter,50,34,16,Amber,false,336);
            Text(Task,49,55,26,Paper,false,335);
        };
#include "LightingHUD.inl"
#include "SunGazeHUD.inl"
#include "ShoulderHUD.inl"
#include "BanksHUD.inl"
        return;
    }
    const bool End=Walk.Stage==Shore::Finish;
    if(Lake.Aboard)
    {
        Rect(C-288,H-64,576,35,Ink);
        Text(TEXT("W   Row      A / D   Steer      S   Brake      V   View      B   Return to shore"),C,H-55,17,Paper,true,553);
        return;
    }
    if(Lake.AtBeach(Walk.Location) && !Walk.Journal && !Walk.Weaving)
    {
        Rect(32,H-61,202,33,Ink);
        Text(TEXT("[ B ]   Row the skiff"),133,H-54,18,Amber,true);
    }
    if(Walk.Journal)
    {
        Rect(0,0,W,H,FLinearColor(.01f,.008f,.003f,.46f));
        Rect(C-351,72,702,540,Ink);
        Rect(C-351,72,702,2,Amber);
        Text(TEXT("ELI'S JOURNAL     /     CAPERNAUM"),C-312,101,17,Amber);
        Text(TEXT("The weight of a net"),C-312,132,34,Paper);
        Text(TEXT("WHAT I DID"),C-312,205,16,Amber);
        if(!Walk.Stage)Text(TEXT("Mother sent me down to the landing to help Uncle."),C-312,240,20,Paper);
        for(int I=0;I<FMath::Min(Walk.Stage,4);++I) Text(Shore::Notes[I],C-312,239+I*28,20,Paper);
        Text(TEXT("WHAT I HEARD"),C-312,376,16,Amber);
        if(Walk.Stage<4) Text(TEXT("I have yet to hear the news from the lane."),C-312,410,20,Mist);
        else for(int I=4;I<(End?7:5);++I) Text(Shore::Notes[I],C-312,410+(I-4)*29,20,Paper,false,622);
        Text(TEXT("J   Close journal                       Shift + R   Restart this errand"),C-312,560,17,Mist);
        return;
    }
    const FString Goal=End?(Walk.Reviewed?TEXT("Two loaves for home"):TEXT("What did you witness?")):Shore::Stops[Walk.Stage].Goal;
    Rect(31,30,319,71,Ink); Rect(31,30,3,71,Amber);
    Text(TEXT("I    /    THE WEIGHT OF A NET"),50,41,15,Amber);
    Text(Goal,50,65,22,Paper,false,284);
    Rect(W-211,30,180,32,Ink);Text(TEXT("J   Journal      H   Hide"),W-121,37,16,Mist,true,165);
    if(!End && !Walk.Weaving)
    {
        const auto& Target=Shore::Stops[Walk.Stage];
        FVector2D Pt;
        const bool Visible=PC->ProjectWorldLocationToScreen(Target.Where,Pt,true);
        float X=Pt.X/S,Y=Pt.Y/S-32;
        const bool Here=Walk.Near();
        if(!Visible||X<36||X>W-36||Y<90||Y>H-110)
        {
            const double Dir=FVector::DotProduct(Target.Where-Walk.Location,PC->GetControlRotation().RotateVector(FVector::RightVector));
            X=Dir<0?46.f:W-46;Y=H*.5f;
            Text(Dir<0?TEXT("<"):TEXT(">"),X,Y-16,30,Amber,true);
        }
        else
        {
            Gem(X,Y,10,FLinearColor(.02f,.012f,.005f)); Gem(X,Y,8,Amber);
            Rect(X-2,Y-2,4,4,Paper);
            if(!Here)
            {
                Rect(X-25,Y-35,50,21,Ink);
                Text(FString::Printf(TEXT("%d m"),int32(FMath::CeilToInt(FVector::Dist2D(Target.Where,Walk.Location)/100.))),X,Y-33,16,Paper,true);
            }
        }
        if(Here)
        {
            Rect(C-149,H-93,298,40,Ink);
            Text(FString::Printf(TEXT("[ E ]   %s"),Target.Action),C,H-84,21,Amber,true,275);
        }
    }
    if(Walk.Weaving)
    {
        Rect(C-231,H-315,462,202,Ink);
        Text(TEXT("Match the free end to the net"),C,H-298,23,Paper,true);
        const int32 Pattern[]={2,1,3};
        for(int I=0;I<3;I++)
        {
            const float X=C+(I-1)*115,Y=C+(Pattern[I]-2)*115;
            const FLinearColor Strand=I==Walk.Knots?Amber:(I<Walk.Knots?Paper:Mist);
            Stroke(X,H-249,Y,H-196,Strand,I==Walk.Knots?3:1);
            Gem(X,H-249,6,Strand);Gem(Y,H-196,7,Strand);
            Text(FString::FromInt(Pattern[I]),Y,H-182,19,Paper,true);
        }
        Text(FString::Printf(TEXT("Press 1, 2 or 3     /     %d of 3 tied"),Walk.Knots),C,H-145,16,Mist,true);
    }
    if(End && !Walk.Reviewed)
    {
        Rect(C-357,H-151,714,98,Ink);
        Text(TEXT("What will you tell Mother?"),C,H-140,21,Amber,true);
        Text(TEXT("1    I saw Jesus heal her."),C-300,H-108,18,Paper);
        Text(TEXT("2    A neighbor told me about the healing."),C-300,H-83,18,Paper);
    }
    if(Walk.Remaining>0)
    {
        const float Y=H-(Walk.Weaving?405:End?241:184);
        Rect(C-450,Y,900,78,Ink); Rect(C-450,Y,3,78,Amber);
        Text(Walk.Speaker,C,Y+9,16,Amber,true);
        Text(Walk.Quote,C,Y+36,22,Paper,true,858);
    }
}
