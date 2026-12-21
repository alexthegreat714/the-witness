if(Tale.BedSite)
        {
            if(Doze>0)
            {
                const float Dim=FMath::SmoothStep(.18f,.94f,Doze)*(1-FMath::SmoothStep(2.54f,3.55f,Doze));
                Rect(0,0,W,H,FLinearColor(.003f,.002f,.001f,Dim));
                if(Doze>1.07f && Doze<2.49f)
                {
                    const float Fade=FMath::SmoothStep(1.07f,1.47f,Doze)*(1-FMath::SmoothStep(2.13f,2.49f,Doze));
                    HUD->DrawLine((C-77)*S,H*.455f*S,(C+77)*S,H*.455f*S,FLinearColor(.82f,.54f,.23f,Fade),S);
                    UFont* Hand=BookFace.IsValid()?BookFace.Get():GEngine->GetMediumFont();
                    const FString Line=FString(Periods[Tale.Period()].Title)+TEXT("    /    ")+TimeVerse();
                    float TW=0,TH=0;HUD->GetTextSize(Line,TW,TH,Hand,1);
                    const float Scale=37.f/FMath::Max(1.f,TH);
                    HUD->DrawText(Line,FLinearColor(.99f,.84f,.65f,Fade),(C-TW*Scale*.5f)*S,H*.49f*S,Hand,Scale*S);
                }
                return;
            }
            if(AtBed)
            {
#include "BedPage.inl"
                return;
            }
            Heading(LodgingName(),Periods[Tale.Period()].Title);
            Wash(W-439,29,420,35,.57f,41);
            Text(TEXT("G   Table     J   Journal     M   Map     P   Settings"),W-229,37,16,Paper,true,348);
            const int At=LookingAt(PC);
            if(At && (At!=Mattress || WithinBedReach(PC)))
            {
                const TCHAR* Prompts[]={TEXT(""),TEXT("Step outside"),TEXT("Rest in bed"),HomeLampOn?TEXT("Snuff lamp"):TEXT("Light lamp"),
                    TEXT("Check supplies and save"),Airing?TEXT("Close shutters"):TEXT("Open shutters")};
                Wash(C-242,H-110,484,49,.85f,70);
                Text(FString(TEXT("E     "))+Prompts[At],C,H-99,24,Paper,true,346);
            }
            else
            {
                Gem(C,H*.5f,3,Mist);
            }
            if(Walk.Remaining>0)
            {
                Wash(C-392,H-163,784,43,.72f,94);
                Text(Walk.Quote,C,H-152,21,Paper,true,587);
            }
            if(SaveError)Text(TEXT("Checkpoint failed"),C,24,19,Amber,true);
            return;
        }
