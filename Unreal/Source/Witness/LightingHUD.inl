// A small panel keeps the window, floor and bed visible for live comparison.
        if(LightMenu)
        {
            const float X=W-419,Y=36;
            const FLinearColor Gold(.93f,.61f,.25f),Line(.54f,.43f,.26f,.49f);
            Rect(X+3,Y+5,381,218,FLinearColor(.001f,.001f,.001f,.32f));
            Rect(X,Y,381,218,FLinearColor(.008f,.016f,.017f,.95f));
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
            Text(TEXT("E    Toggle"),X+23,Y+184,17,Amber);
            Text(TEXT("Backspace    Close"),X+215,Y+184,17,Paper,false,140);
            return;
        }
