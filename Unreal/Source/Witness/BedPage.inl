// Leave the actual mat, lamp and window in view. The centre of the stream
// stays clear of both thumb controls and the optional number strip.
                const auto Meeting=AppointmentNow();
                const int Count=SleepMinutes(Tale,Meeting,8)>0?8:7;
                const int Span=SleepMinutes(Tale,Meeting,WakeChoice);
                const TCHAR* Times[]={TEXT("Dawn"),TEXT("Third hour"),TEXT("Sixth hour"),TEXT("Ninth hour"),
                    TEXT("Sunset"),TEXT("Midnight watch"),TEXT("Morning watch"),TEXT("Next opening")};
                const float Bottom=H-(Streaming?77.f:32.f);
                const float Top=Bottom-(Streaming?137.f:141.f);
                const float Mid=Streaming?C-68.f:C;
                const FLinearColor White(1.f,.982f,.924f),Gold(1.f,.719f,.327f);
                const float Start=Top-89.f,Step=(H-Start)/68.f;
                for(int Band=0;Band<68;++Band)
                {
                    const float Alpha=.91f*FMath::SmoothStep(0.f,132.f,(Band+.5f)*Step);
                    Rect(0,Start+Band*Step,W,Step,FLinearColor(.005f,.007f,.008f,Alpha));
                }
                if(Span>0)
                {
                    auto Later=Tale;
                    Later.Advance(Span,true);
                    const TCHAR* Wake=WakeChoice==8?Periods[Later.Period()].Title:Times[WakeChoice-1];
                    const FString HeadingText=FString::Printf(TEXT("Wake    /    %s      %d h %02d min"),
                        Wake,Span/60,Span%60);
                    Text(HeadingText,Mid,Top,34,White,true,Streaming?496.f:420.f);
                    const FString DayText=FString::Printf(TEXT("Week %d   /   %s     /     %s"),
                        Later.Week(),Days[Later.Weekday()],Periods[Later.Period()].Verse);
                    Text(DayText,Mid,Top+38,18,Gold,true,416);
                    if(!Streaming)
                    {
                        Text(FString::Printf(TEXT("Health  %d / %d      Strength  %d / %d"),
                            Later.Traits.Health,Later.Traits.MaxHealth,Later.Traits.Strength,Later.Traits.MaxStrength),
                            C-505,Top+39,16,White,false,282);
                        if(Mark && Mark->Goal)
                        {
                            Text(Mark->Goal,C+368,Top+16,17,White,true,289);
                            Text(Meeting.Open(Later)?TEXT("Open on waking"):Meeting.Note(Later),C+368,Top+39,16,Gold,true,289);
                        }
                    }
                }
                else Text(TEXT("Choose a time to wake"),Mid,Top+9,29,White,true,490);
                const float Width=Streaming?63.f:133.f;
                const float Y=Top+75;
                for(int I=1;I<=Count;++I)
                {
                    if(!SleepMinutes(Tale,Meeting,I))continue;
                    const bool Chosen=I==WakeChoice;
                    const float X=Mid+(I-(Count+1)*.5f)*Width;
                    Rect(X-Width*.47f,Y-9,Width*.94f,Chosen?3.f:1.f,Chosen?Gold:Rule);
                    if(Chosen)Gem(X,Y-9,4.f,Gold);
                    const FString Label=Streaming?FString::FromInt(I):FString::Printf(TEXT("%d   %s"),I,Times[I-1]);
                    Text(Label,X,Y,Streaming?23.f:18.f,Chosen?Gold:White,true,Width-8);
                }
                const TCHAR* Help=Span>0?TEXT("Arrows   Choose       E   Sleep       Backspace   Leave"):
                    TEXT("Arrows   Choose       Backspace   Leave");
                Text(Help,Mid,Bottom-22,19,White,true,Streaming?485.f:670.f);
