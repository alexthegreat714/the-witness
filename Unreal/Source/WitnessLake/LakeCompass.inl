// Small in-world overlays share a single font, ink and set of keyboard cues.
// No input mode changes. In particular closing a menu never warps the mouse.
namespace LakeUI
{
    const FLinearColor Bone(.98f,.922f,.798f),Brass(1,.675f,.27f),Mist(.66f,.736f,.686f);
    const FLinearColor Soot(.006f,.013f,.015f,.79f);
    static bool Hit(APlayerController* PC,const FKey& Key){return PC&&PC->WasInputKeyJustPressed(Key);}
    static bool Accept(APlayerController* PC){return Hit(PC,EKeys::Enter)||Hit(PC,EKeys::Gamepad_FaceButton_Bottom);}
    static bool ReturnKey(APlayerController* PC){return Hit(PC,EKeys::BackSpace)||Hit(PC,EKeys::Escape)||Hit(PC,EKeys::Gamepad_FaceButton_Right);}
    static void Move(APlayerController* PC,int32& N,int32 Count)
    {
        const bool Up=Hit(PC,EKeys::Up)||Hit(PC,EKeys::W)||Hit(PC,EKeys::Gamepad_DPad_Up)||Hit(PC,EKeys::MouseScrollUp);
        const bool Down=Hit(PC,EKeys::Down)||Hit(PC,EKeys::S)||Hit(PC,EKeys::Gamepad_DPad_Down)||Hit(PC,EKeys::MouseScrollDown);
        N=(N+Count+int32(Down)-int32(Up))%Count;
    }
}
void ALakeHUD::ScreenPanel(float Width,float Opacity)
{
    // Blend out over the actual scene rather than freezing a background plate.
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    TArray<FCanvasUVTri> Quads;Quads.Reserve(32);
    auto Tone=[&](float X){return FLinearColor(.003f,.009f,.012f,Opacity*(1-FMath::SmoothStep(.18f,.99f,X)));};
    for(int I=0;I<16;++I)
    {
        const float X=I/16.f,Y=(I+1)/16.f;
        FCanvasUVTri A{};
        A.V0_Pos={W*Width*X,0}; A.V1_Pos={W*Width*Y,0}; A.V2_Pos={W*Width*Y,H};
        A.V0_Color=Tone(X);A.V1_Color=A.V2_Color=Tone(Y);Quads.Add(A);
        A.V1_Pos=A.V2_Pos; A.V2_Pos={W*Width*X,H};A.V2_Color=A.V0_Color;Quads.Add(A);
    }
    FCanvasTriangleItem Ramp(Quads,GWhiteTexture);Ramp.BlendMode=SE_BLEND_Translucent;Canvas->DrawItem(Ramp);
}
bool ALakeHUD::Settings(APlayerController* PC)
{
    using namespace LakeUI;
    const float W=Canvas->ClipX,H=Canvas->ClipY,L=W*.071f;
    auto* Sound=GetWorld()->GetSubsystem<ULakeSound>();auto* Me=Cast<ALakeWalker>(PC->GetPawn());
    const int32 Loud=Sound?Sound->Loudness():0;
    const bool Ray=LakeCraft::Quality()&&LakeCraft::Climate.Supported;
    Move(PC,SetFocus,Ray?5:4);
    const int32 Selection=SetFocus==3&&!Ray?4:SetFocus;
    const bool Act=Accept(PC)||Hit(PC,EKeys::Left)||Hit(PC,EKeys::Right);
    if(ReturnKey(PC)||(Selection==4&&Act)){SetFocus=0;return true;}
    if(Act)
    {
        const int Dir=Hit(PC,EKeys::Left)?2:1;
        if(Selection==0)Shows((Shows()+Dir)%3);
        if(Selection==1&&Sound)Sound->Turn((Loud+Dir)%3);
        if(Selection==2&&Me)
        {
            Me->bNatural=!Me->bNatural;GConfig->SetBool(TEXT("Lake"),TEXT("Natural"),Me->bNatural,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        if(Selection==3&&Ray)LakeCraft::ToggleLighting();
        UE_LOG(LogTemp,Display,TEXT("LAKE settings action=%d guide=%d"),Selection,Shows());
    }
    ScreenPanel(.83f,.95f);
    Write(TEXT("T H E   W I T N E S S"),L,.115f*H,12,Brass,false);
    Write(TEXT("Settings"),L,.17f*H,38,Bone,false);
    const TCHAR* Labels[]={TEXT("Guidance"),TEXT("Sound"),TEXT("Lighting"),TEXT("Lumen"),TEXT("Back")};
    const TCHAR* Values[]={Shows()==2?TEXT("Guided"):Shows()?TEXT("Contextual"):TEXT("Minimal"),Loud==2?TEXT("Full"):Loud?TEXT("Half"):TEXT("Off"),
        Me&&Me->bNatural?TEXT("Realistic"):TEXT("Standard"),LakeCraft::Climate.Hardware?TEXT("Hardware"):TEXT("Software"),TEXT("")};
    for(int32 I=0;I<5;++I)
    {
        const float Y=(.335f+.078f*I)*H;
        if(I==Selection)DrawRect(Brass,L-.014f*W,Y+.004f*H,2,.032f*H);
        const FLinearColor Ink=I==Selection?Brass:I==3&&!Ray?Mist*.56f:Bone;
        Write(Labels[I],L,Y,16,Ink,false);Write(Values[I],W*.315f,Y,16,Ink,false);
    }
    const TCHAR* Info[]={TEXT("Minimal fades quickly. Contextual adds the compass briefly. Guided keeps your bearing and objective in view."),
        TEXT("Changes the level of voices, music and the world around you."),TEXT("Adjusts light, exposure and surface response."),TEXT("Switches the light tracing method on supported equipment."),TEXT("Changes are saved automatically.")};
    Write(Info[Selection],L,H*.765f,13,Mist,false,W*.39f);
    Write(TEXT("W / S    Move       Left / Right    Change       Esc    Back"),L,H*.91f,12,Bone,false);
    return false;
}
void ALakeHUD::Front(ALakeTitle& T,APlayerController* PC)
{
    using namespace LakeUI;
    const float W=Canvas->ClipX,H=Canvas->ClipY,U=H/720,L=W*.068f;
    if(T.bOptions){if(!bSawOptions){bSawOptions=true;return;}if(Settings(PC))T.CloseOptions();return;}
    if(bSawOptions){SetFocus=0;bSawOptions=false;}
    if(T.Story->Choices.IsEmpty())return;
    if(T.bCredits){Write(TEXT("Esc    Back"),.18f*W,.61f*H,14,Brass,false);return;}
    ScreenPanel(.625f,.89f);
    const float Top=.155f*H;
    // Etched waterline and a small skiff, drawn at native resolution.
    for(int32 I=0;I<4;++I)
    {
        const float X=L+U*(I==2?5:0),Y=Top+U*(I*4-2);
        DrawLine(X,Y,X+U*(I==0?40:I==1?29:I==2?14:8),Y,Brass,1.1f*U);
    }
    const auto Stroke=[&](float A,float B,float C,float D){DrawLine(L+A*U,Top+B*U,L+C*U,Top+D*U,Brass,1.55f*U);};
    Stroke(1,-9,39,-9);Stroke(1,-9,7,-3);Stroke(39,-9,32,-3);Stroke(22,-11,22,-34);
    Stroke(18,-28,5,-13);Stroke(5,-13,18,-13);Stroke(18,-13,18,-28);Stroke(25,-27,35,-14);
    Write(TEXT("G A L I L E E      /      A D   2 7"),L+59*U,Top-15*U,12,Brass,false);
    Write(T.bConfirm?TEXT("New Story"):T.bExtras?TEXT("Extras"):TEXT("The Witness"),L,H*.204f,46,Bone,false);
    const TCHAR* Sub=T.bConfirm?TEXT("The next story checkpoint will replace your Lake save."):
        T.bExtras?TEXT("The earlier campaign uses its own save."):TEXT("T H E   L A K E");
    Write(Sub,L+2*U,H*.34f,T.bConfirm?15:12,Mist,false,W*.39f);
    for(int32 I=0;I<T.Story->Choices.Num();++I)
    {
        FString Label=T.Story->Choices[I];
        const bool Quick=Label.Contains(TEXT("First Basket"));
        if(Quick)Label=Label.StartsWith(TEXT("Continue"))?TEXT("Resume First Basket"):TEXT("First Basket");
        const float Y=(.454f+I*.063f)*H;
        const bool On=I==T.Cursor;
        if(On)
        {
            DrawLine(L-21*U,Y+14*U,L-5*U,Y+14*U,Brass,1.5f*U);
            DrawLine(L-5*U,Y+14*U,L-10*U,Y+10*U,Brass,1.5f*U);
        }
        Write(Label,L+U*(On?7:0),Y,On?18:16,On?Brass:Bone,false);
    }
    if(T.Story->Choices.IsValidIndex(T.Cursor)&&T.Story->Choices[T.Cursor].Contains(TEXT("First Basket")))
        Write(TEXT("A morning at the market. Separate save."),L,H*.845f,13,Brass,false);
    Write(TEXT("W / S    Move       Enter    Select       Keyboard & mouse")+FString(T.bExtras||T.bConfirm?TEXT("        Esc    Back"):TEXT("")),L,H*.913f,12,Mist,false);
    if(T.Dark>.001f)DrawRect(FLinearColor(0,0,0,T.Dark),0,0,W,H);
}
void ALakeHUD::Resume()
{
    bPause=false;bMap=false;bFromPause=false;PausePage=Focus=SetFocus=Page=0;Pan=-1;
    UGameplayStatics::SetGamePaused(this,false);
    UE_LOG(LogTemp,Display,TEXT("LAKE resumed world=%.3f"),GetWorld()->GetTimeSeconds());
}
void ALakeHUD::PauseScreen(const ALakeMission& M,APlayerController* PC)
{
    using namespace LakeUI;
    const float W=Canvas->ClipX,H=Canvas->ClipY,L=W*.071f;
    const auto& S=*M.Story;
    if(PausePage==3){if(Settings(PC))PausePage=0;return;}
    if(ReturnKey(PC)||Hit(PC,EKeys::Gamepad_Special_Right)){if(PausePage){PausePage=0;return;}Resume();return;}
    DrawRect(FLinearColor(.006f,.011f,.012f,.32f),0,0,W,H);
    ScreenPanel(.75f,.92f);
    Write(TEXT("T H E   W I T N E S S      /      T H E   L A K E"),L,.126f*H,12,Brass,false);
    const auto& Hour=LocalHour(M);
    Write(FString::Printf(TEXT("%s    /    %s"),Hour.Title,Hour.Verse),L,.192f*H,26,Bone,false);
    if(PausePage==2)
    {
        TArray<FString> Completed=S.Past.Array();Completed.Sort();
        Leaf=FMath::Clamp(Leaf+int(Hit(PC,EKeys::D))-int(Hit(PC,EKeys::A)),0,FMath::Max(0,(Completed.Num()-1)/6));
        Write(FString::Printf(TEXT("%d completed    /    %d discovered    /    %d journal entries"),Completed.Num(),S.Discovered.Num(),S.Journal.Num()),L,H*.31f,15,Brass,false);
        if(!Completed.Num())Write(TEXT("Your first chapter is underway."),L,.41f*H,16,Bone,false);
        for(int I=Leaf*6;I<FMath::Min(Completed.Num(),6*Leaf+6);++I)Write(Completed[I],L,H*(.394f+.055f*(I%6)),15,Bone,false);
        FString Next=M.Goal;int32 Dot;if(Next.FindChar('.',Dot))Next.LeftInline(Dot+1);
        Write(Next,L,.745f*H,13,Mist,false,W*.51f);
        Write(TEXT("A / D    Chapters        Esc    Back"),L,.915f*H,12,Brass,false);return;
    }
    if(PausePage==4||PausePage==5)
    {
        Write(PausePage==4?TEXT("Return to the title?"):TEXT("Leave the game?"),L,.39f*H,22,Bone,false);
        Write(M.IsA<ATownDay>()?TEXT("Your town checkpoint will be saved."):TEXT("You will return to your last checkpoint."),L,.485f*H,15,Mist,false);
        Write(TEXT("Enter    Confirm         Esc    Cancel"),L,.63f*H,16,Brass,false);
        if(Accept(PC))
        {
            const bool Back=PausePage==4;
            if(auto* Day=Cast<ATownDay>(const_cast<ALakeMission*>(&M)))
            {
                Day->Checkpoint();
                if(auto* P=Cast<ALakeWalker>(PC->GetPawn());P&&P->NoticeLeft>0&&P->Notice==TEXT("Could not save progress")){Resume();return;}
            }
            Resume();
            if(Back)UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this)));
            else UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
        return;
    }
    Move(PC,Focus,6);
    const TCHAR* Items[]={TEXT("Resume"),TEXT("Map"),TEXT("Story & progress"),TEXT("Settings"),TEXT("Return to title"),TEXT("Quit")};
    for(int I=0;I<6;++I)
    {
        const float Y=H*(.334f+.076f*I);
        if(I==Focus)DrawRect(Brass,L-.014f*W,Y+.005f*H,2,H*.031f);
        Write(Items[I],L,Y,18,I==Focus?Brass:Bone,false);
    }
    Write(TEXT("J    Journal       M    Map       Enter    Select       Esc    Resume"),L,.903f*H,12,Mist,false);
    if(Accept(PC))
    {
        if(Focus==0)Resume();
        else if(Focus==1){bPause=false;bMap=bFromPause=true;Pan=-1;}
        else {PausePage=Focus;Leaf=0;}
    }
}
