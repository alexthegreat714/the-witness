// A small panel keeps the window, floor and bed visible for live comparison.
        if(LightMenu)
        {
            const float X=W-419,Y=36;
            const FLinearColor Gold(.93f,.61f,.25f),Line(.54f,.43f,.26f,.49f);
            Rect(X+3,Y+5,381,358,FLinearColor(.001f,.001f,.001f,.32f));
            Rect(X,Y,381,358,FLinearColor(.008f,.016f,.017f,.95f));
            Rect(X,Y,381,2,Gold);
            Text(TEXT("Settings"),X+23,Y+16,33,Paper);
            Text(TEXT("DISPLAY"),X+284,Y+27,14,Amber,false,75);
            Stroke(X+23,Y+62,X+358,Y+62,Line,1);
            Text(TEXT("Realistic lighting"),X+23,Y+78,24,Paper,false,228);
            const float Switch=X+309;
            Text(Realistic?TEXT("On"):TEXT("Off"),X+285,Y+81,18,Realistic?Amber:Mist,true,37);
            Rect(Switch,Y+81,46,20,Realistic?Gold:FLinearColor(.21f,.25f,.24f));
            Rect(Switch+(Realistic?27:3),Y+84,16,14,Realistic?Ink:Paper);
            if(LightSaveFailed)
                Text(TEXT("Active for this session. Could not save."),X+23,Y+121,16,Amber,false,332);
            else
            {
                Text(Realistic?TEXT("Sun shines through gaps in the shutters."):TEXT("Standard lighting keeps the shadows soft"),
                    X+23,Y+116,17,Mist,false,333);
                Text(Realistic?TEXT("Oil lamps cast shadows. May reduce FPS."):TEXT("and the room evenly lit."),
                    X+23,Y+138,17,Mist,false,333);
            }
            Stroke(X+23,Y+169,X+358,Y+169,Line,1);
            Text(TEXT("Graphics"),X+23,Y+181,23,Paper);
            Text(TEXT("A / D    Change"),X+228,Y+185,16,Mist,false,132);
            const TCHAR* Presets[]={TEXT("1   Balanced"),TEXT("2   High"),TEXT("3   Ultra")};
            for(int32 Index=0;Index<3;++Index)
            {
                const bool Selected=GraphicsTier==Index;
                const float Left=X+23+Index*113;
                Rect(Left,Y+218,107,34,Selected?Gold:FLinearColor(.036f,.064f,.064f));
                Text(Presets[Index],Left+54,Y+225,16,Selected?Ink:Paper,true,100);
            }
            Text(GraphicsSaveFailed?TEXT("Could not save. Active for this session."):
                HardwareLumen?TEXT("Hardware Lumen   /   Full skin detail"):
                GraphicsTier==2 && DisplayWarmup>0?TEXT("Preparing hardware Lumen..."):
                GraphicsTier==2?TEXT("Software Lumen   /   Hardware RT unavailable"):
                GraphicsTier==1?TEXT("Software Lumen   /   Dense planting"):
                TEXT("Bounce light indoors only   /   Lighter shadows"),
                X+23,Y+269,16,GraphicsSaveFailed?Amber:Mist,false,335);
            Stroke(X+23,Y+302,X+358,Y+302,Line,1);
            Text(TEXT("E    Lighting"),X+23,Y+318,17,Amber);
            Text(TEXT("Backspace    Close"),X+215,Y+318,17,Paper,false,140);
            return;
        }
