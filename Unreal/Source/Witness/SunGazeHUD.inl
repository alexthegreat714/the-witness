// The two ink lines sit below the bright disk. Keep the sun itself clear.
        if(SunInk>0.f)
        {
            UFont* PenFace=JournalFont();
            const float Fade=FMath::SmoothStep(0.f,1.f,SunInk);
            const bool SpeakingNow=Walk.Remaining>0 || (HeardPair>=0 && HeardLine>=0 && StreetEar.Clear);
            const float Top=H*.5f+(SpeakingNow?-193.f:105.f)+4.f*(1.f-Fade);
            Wash(C-154.f,Top,308.f,84.f,Fade*.69f,70.f);
            auto SkyLine=[&](const TCHAR* Words,float Y,float Height,FLinearColor Color)
            {
                float TW=0.f,TH=0.f;
                HUD->GetTextSize(Words,TW,TH,PenFace,1.f);
                const float Scale=FMath::Min(Height/FMath::Max(TH,1.f),182.f/FMath::Max(TW,1.f));
                Color.A=Fade;
                HUD->DrawText(Words,Color,(C-TW*Scale*.5f)*S,(Top+Y-TH*Scale*.5f)*S,PenFace,Scale*S);
            };
            SkyLine(Banks::Periods[Tale.Period()].Title,27.f,42.f,Paper);
            SkyLine(TimeVerse(),61.f,29.f,Amber);
            // Leave dialogue and time-critical instructions intact. A quiet
            // look at the sky needs neither the compass nor a stall prompt.
            if(!SpeakingNow && !SaveError && !Supporting() && !TimedAction() && !Delivery && !Lake.Aboard)return;
        }
