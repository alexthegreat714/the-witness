if(ArrivalCover>0.f&&(Valley.Area||Fisher.InCity())&&Panel==EPanel::Outside&&!Walk.Journal)
        {
            // Cover the initial distant material streaming after the long trip.
            float Opacity=FMath::Min(1.f,ArrivalCover*3.f);
            Rect(0,0,W,H,FLinearColor(.006f,.015f,.017f,Opacity));
            Text(TEXT("W E S T E R N    G A L I L E E"),C,H*.5f-55,17,FLinearColor(Amber.R,Amber.G,Amber.B,Opacity),true);
            Text(West::Names[Fisher.InCity()?2:Valley.Area],C,H*.5f-17,44,FLinearColor(Paper.R,Paper.G,Paper.B,Opacity),true);
            return;
        }
        if(Panel==EPanel::Trade)
        {
            const auto& JobInfo=Work[Trade];
            const bool Early=Trade==7&&(Receipt?!Valley.Learned:!Tale.Testimony);
            const bool Harvest=Trade==8&&!Valley.Learned;
            const TCHAR* Preparation[]={TEXT("Help the servants draw water."),TEXT("Set the tables by the awning."),TEXT("Ask the steward for a fee.")};
            const TCHAR* Picking[]={TEXT("Carry the invitation back to the shore."),TEXT("Stay and help the family gather grapes."),TEXT("Sell the family's guest list to the trader.")};
            const TCHAR* Prepared[]={TEXT("You lift the last bucket. A servant offers you a seat when the guests arrive."),TEXT("The steward draws a line across the dust to mark the place for the musicians."),TEXT("He pays you two coppers and sets aside a shorter table for the household.")};
            const TCHAR* Picked[]={TEXT("A child runs up the lane to show you the house. You leave with a date and a copper."),TEXT("Tirzah wraps a warm loaf in a vine leaf for the road."),TEXT("Three coppers change hands. By nightfall a stranger knows which houses will stand empty.")};
            auto ChoiceText=[&](int I){return Early?Preparation[I]:Harvest?Picking[I]:JobInfo.Reply[I].Label;};
            if(Receipt)
            {
                const int K=Valley.Done[Trade]-1;
                const auto& Answer=JobInfo.Reply[K];
                StreetCaption(JobInfo.Speaker,JobInfo.Title,
                    FString(ChoiceText(K))+TEXT("   ")+(Early?Prepared[K]:Harvest?Picked[K]:Answer.Result),0,
                    FString::Printf(TEXT("%s  %+d   /   Honor  %+d   /   Purse  %d   /   %d of 13 stops   /   M   Map after visit"),
                    Factions[Answer.Group],Answer.Delta,Answer.Honor,Tale.Coins,Valley.Count()),true);
            }
            else
            {
                const float RowsY=StreetCaption(JobInfo.Speaker,JobInfo.Title,
                    Early?TEXT("Six jars stand empty beside the courtyard. A household is preparing for a wedding. You have time to help before the guests arrive."):Harvest?TEXT("Tirzah asks you to carry a wedding invitation down to the lake. A trader on the path wants to know which families will be away from home."):JobInfo.Body,
                    3,PriorWord(Trade));
                for(int I=0;I<3;I++)StreetOption(RowsY,I,ChoiceText(I));
            }
            return;
        }
