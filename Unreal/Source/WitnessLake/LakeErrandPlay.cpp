#include "LakeErrand.h"
#include "LakeSound.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Crc.h"

// What some of the side quests ask of him besides walking and talking: animals, a sling, a spear, the wrestlers' ring, and the lake bed.
namespace
{
    // How tall its legs are beside a horse's, where they and its neck and tail are set on, and half its width. Tools/beast_kit.py has the same numbers.
    struct FKind{const TCHAR* Name;float Tall,Arm,Thigh,Side;FVector Neck,Tail;float Half;};
    const FKind Kinds[]={{TEXT("Boar"),.50f,30,-44,11,{42,0,74},{-70,0,76},19},{TEXT("Jackal"),.335f,19,-25,5.5f,{25,0,40},{-33,0,39},7},{TEXT("Sheep"),.46f,20,-27,10,{30,0,60},{-40,0,58},19},{TEXT("Goat"),.53f,20,-27,8,{30,0,66},{-38,0,66},13},{TEXT("Donkey"),.80f,35.2f,-46.4f,12,{41.6,0,94.4},{-63.2,0,89.6},24}};
    constexpr float Whole=.6f,Stone=3400,Drop=420;
}

// ---- animals ----
FLakeCreature& ALakeErrand::Tame(const FLakeWild& W)
{
    FLakeCreature& C=Herd.FindOrAdd(W.Name);
    if(!C.Horse.Root.IsValid())
    {
        const FKind* K=&Kinds[0];for(const FKind& Q:Kinds)if(FString(Q.Name)==W.Kind)K=&Q;
        USceneComponent* R=NewObject<USceneComponent>(this);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(RootComponent);R->RegisterComponent();C.Horse.Root=R;C.Tall=K->Tall;C.Half=K->Half;C.Kind=K->Name;
        const auto Limb=[&](const TCHAR* Part,USceneComponent* To,const FVector& At){UStaticMeshComponent* L=Piece(*(C.Kind+Part),To,FTransform(At));L->SetCollisionEnabled(ECollisionEnabled::NoCollision);L->bAffectDistanceFieldLighting=false;return L;};
        Limb(TEXT("Body"),R,FVector::ZeroVector);C.Horse.Neck=Limb(TEXT("Neck"),R,K->Neck);C.Horse.Tail=Limb(TEXT("Tail"),R,K->Tail);const float T=K->Tall;
        for(int32 I=0;I<4;++I)
        {
            const bool bFront=I<2;const float S=I%2?1:-1;C.Horse.Upper[I]=Limb(bFront?TEXT("Arm"):TEXT("Thigh"),R,FVector(bFront?K->Arm:K->Thigh,S*K->Side,(bFront?87:98)*T));
            C.Horse.Lower[I]=Limb(bFront?TEXT("Shin"):TEXT("Hock"),C.Horse.Upper[I].Get(),bFront?FVector(1.4f,0,-42)*T:FVector(-10.5f,0,-45.5f)*T);
        }
        // Eyes that catch the light.
        if(C.Kind==TEXT("Jackal"))for(const float S:{-1.f,1.f})C.Eyes.Add(Card3(TEXT("M_Glow"),4,C.Horse.Neck.Get(),FVector(23,S*3.9f,14.4f)));
    }
    C.At=C.Home=W.At;C.Yaw=YawTo(W.At,W.Faces);C.Size=W.Size;C.Way.Reset();C.Next=0;C.Rest=0;C.bLoop=C.bDead=C.bGone=false;C.bFeeds=FString(W.Pose)==TEXT("Feeds");C.Phase=0;C.Horse.Root->SetRelativeScale3D(FVector(W.Size));C.Horse.Root->SetVisibility(true,true);
    C.Horse.Rhythm=float(FCrc::StrCrc32(*FString(W.Name))%65521)*(.0000959f);
    C.Rest=1.1f+3.5f*(1+FMath::Sin(C.Horse.Rhythm));
    C.Horse.HeadDown=C.bFeeds?.85f:0;
    const bool bNight=Light.Sun<=0||Light.SunPitch>0;for(auto& E:C.Eyes)if(E.IsValid())E->SetVisibility(bNight);
    if(FString(W.Pose)==TEXT("Dead"))Fells(C);else if(FString(W.Pose)==TEXT("Hidden")){C.bGone=true;C.Horse.Root->SetVisibility(false,true);}else Stances(C,0,0);return C;
}
void ALakeErrand::Fells(FLakeCreature& C)
{
    C.bDead=true;C.Way.Reset();const FRotator Turn(0,C.Yaw,86);C.Horse.Root->SetWorldLocationAndRotation(Spot(C.At)+FVector(0,0,C.Half*C.Size)-Turn.RotateVector(FVector(0,0,C.Tall*110*C.Size)),Turn);
    for(int32 I=0;I<4;++I){C.Horse.Upper[I]->SetRelativeRotation(FRotator(I<2?24:-16,0,0));C.Horse.Lower[I]->SetRelativeRotation(FRotator(I<2?-10:12,0,0));}C.Horse.Neck->SetRelativeRotation(FRotator(-14,0,0));for(auto& E:C.Eyes)if(E.IsValid())E->SetVisibility(false);
}
void ALakeErrand::Stances(FLakeCreature& C,float Pace,float Dt)
{
    C.Frame=GFrameCounter;const FVector2D F=Metres(Spot(C.At)+FRotator(0,C.Yaw,0).Vector()*40*C.Size)-C.At;const FVector A=Spot(C.At+F),B=Spot(C.At-F);C.Horse.Pace=Pace;
    C.Horse.Root->SetWorldLocationAndRotation(FVector(FVector2D(Spot(C.At)),(A.Z+B.Z)/2),FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(A.Z-B.Z,80*C.Size)),-35.f,35.f),C.Yaw,0));
    if(!C.bDead&&(C.Cry-=Dt)<0){C.Cry=FMath::FRandRange(3.5f,15.f);const TCHAR* Voice=C.Kind==TEXT("Boar")?TEXT("Boar"):C.Kind==TEXT("Sheep")?TEXT("Sheep"):C.Kind==TEXT("Goat")?TEXT("Goat"):C.Kind==TEXT("Leopard")?TEXT("Leopard"):C.Kind==TEXT("Jackal")||C.Kind==TEXT("Dog")?TEXT("Dog"):nullptr;if(Voice&&Dt>0)LakeHear(this,Voice,FVector(FVector2D(Spot(C.At)),A.Z+50),.8f);}
    C.Horse.Gait(Dt,Clock,C.Tall*C.Size);
    if(C.bFeeds)
    {
        const float Offset=C.Horse.Rhythm;
        const float Look=FMath::Sin(Clock*(.43f+.073f*FMath::Cos(Offset))+Offset)+.47f*FMath::Sin(Clock*.83f+3*Offset);
        const float Graze=(1-FMath::SmoothStep(.48f,1.f,Look))*(Pace>1?.32f:1.f);
        C.Horse.HeadDown=FMath::FInterpTo(C.Horse.HeadDown,Graze,Dt,3.6f);
        C.Horse.Neck->AddRelativeRotation(FRotator((-64+3*FMath::Sin(Clock*4.7f+Offset))*C.Horse.HeadDown,0,0));
    }
    if(C.bLow)C.Horse.Neck->AddRelativeRotation(FRotator(-16,0,0));
}
bool ALakeErrand::Trots(FLakeCreature& C,FVector2D To,float Pace,float Dt)
{
    const FVector2D D=To-C.At;const float Far=D.Size()*100;if(Far<Pace*Dt+4){C.At=To;Stances(C,0,Dt);return true;}
    const float Turn=FMath::FindDeltaAngleDegrees(C.Yaw,YawTo(C.At,To));
    const float Limit=(Pace<85?132.f:340.f)*Dt;
    C.Yaw+=FMath::Clamp(Turn,-Limit,Limit);
    const float Speed=Pace*(1-.96f*FMath::SmoothStep(15.f,96.f,FMath::Abs(Turn)));
    C.At+=D*(Speed*Dt/Far);Stances(C,Speed,Dt);return false;
}
void ALakeErrand::Drives(const TCHAR* Name,TArray<FVector2D> Way,float Pace,bool bLoop){if(FLakeCreature* C=Herd.Find(Name)){C->Way=MoveTemp(Way);C->Pace=Pace;C->bLoop=bLoop;C->Next=0;}}
void ALakeErrand::Beasts0(float Dt)
{
    for(auto& E:Herd)
    {
        FLakeCreature& C=E.Value;if(C.bGone||C.bDead||C.Frame==GFrameCounter)continue;
        if(C.bFeeds&&!C.Way.Num()&&(C.Rest-=Dt)<0){C.Rest=FMath::FRandRange(5.f,14.f);C.Pace=48;C.Next=0;C.Way={C.Home+FVector2D(FMath::FRandRange(-1.6f,1.6f),FMath::FRandRange(-1.6f,1.6f))};}
        if(!C.Way.IsValidIndex(C.Next)){Stances(C,0,Dt);continue;}
        if(Trots(C,C.Way[C.Next],C.Pace,Dt)&&++C.Next>=C.Way.Num()){C.Next=0;if(!C.bLoop){C.Way.Reset();if(C.bLeaves){C.bGone=true;C.Horse.Root->SetVisibility(false,true);}}}
    }
}

void ALakeErrand::Lose(const TCHAR* Piece0)
{
    for(int32 I=Props.Num()-1;I>=0;--I)if(UStaticMeshComponent* C=Cast<UStaticMeshComponent>(Props[I]);C&&C->IsVisible()&&C->GetStaticMesh()==LakeKit(Piece0)){C->SetVisibility(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);return;}
}

// ---- fields ----
void ALakeErrand::Mows(FVector2D At,float Wide,const TCHAR* Piece0)
{
    UStaticMesh* Crop=LakeKit(TEXT("Barley"));const FVector Mid=Spot(At);TArray<FTransform> Bare;
    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        if(*It==this)continue;TInlineComponentArray<UInstancedStaticMeshComponent*> All(*It);
        for(UInstancedStaticMeshComponent* C:All)if(C->GetStaticMesh()==Crop)
        {
            bool bAny=false;for(int32 I=0;I<C->GetInstanceCount();++I)
            {
                FTransform T;C->GetInstanceTransform(I,T,true);if(FVector::Dist2D(T.GetLocation(),Mid)>Wide*100)continue;
                Reaped.Add({C,I,T});Bare.Add(T);T.AddToTranslation(FVector(0,0,-900));C->UpdateInstanceTransform(I,T,true,false,true);bAny=true;
            }
            if(bAny)C->MarkRenderStateDirty();
        }
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT %d patches of barley are down"),Bare.Num());if(!Piece0||!*Piece0||!Bare.Num())return;
    UInstancedStaticMeshComponent* Bed=NewObject<UInstancedStaticMeshComponent>(this);Bed->SetStaticMesh(LakeKit(Piece0));Bed->SetMobility(EComponentMobility::Movable);Bed->SetCollisionEnabled(ECollisionEnabled::NoCollision);Bed->SetupAttachment(RootComponent);Bed->RegisterComponent();
    for(FTransform& T:Bare)T.SetScale3D(FVector(1));Bed->AddInstances(Bare,false,true);Props.Add(Bed);
}
void ALakeErrand::Regrows()
{
    TSet<UInstancedStaticMeshComponent*> Done;for(const FReaped& R:Reaped)if(R.Of.IsValid()){R.Of->UpdateInstanceTransform(R.I,R.At,true,false,true);Done.Add(R.Of.Get());}
    for(UInstancedStaticMeshComponent* C:Done)C->MarkRenderStateDirty();Reaped.Reset();
}
void ALakeErrand::EndPlay(const EEndPlayReason::Type Why){if(Why==EEndPlayReason::Destroyed)Regrows();Super::EndPlay(Why);}

// ---- a boar with its head down ----
bool ALakeErrand::Charges(FLakeStep& S,const FHands& H,float Dt)
{
    FLakeCreature* C=Herd.Find(S.Who);if(!C){UE_LOG(LogTemp,Error,TEXT("NIGHT no beast called %s"),*S.Who);return true;}
    if(!bBegun){bBegun=true;Borne=Leg=0;Beam=1.8f;Arm(TEXT("Spear"));Swing=0;Me->bSeated=false;Down=0;}
    const FVector2D Mine=Stands(),D=(C->At-Mine).GetSafeNormal();const float Far=FVector2D::Distance(C->At,Mine);Goal=S.Goal;GaugeName=TEXT("Strength");Strength=FMath::Min(1.f,Strength+.02f*Dt);Gauge=FMath::Max(Strength,.01f);Bar=1-float(Borne)/S.N;BarLow=BarHigh=0;
    Swing=FMath::Max(0.f,Swing-Dt);if(H.bStrike&&Swing<=0)Swing=Whole;const float T=Swing>0?FMath::Sin(PI*Swing/Whole):0;Paddle->SetRelativeLocationAndRotation(FVector(34+66*T,21-9*T,-31+7*T),FRotator(5-3*T,-6+4*T,0));
    const bool bFacing=FMath::Abs(FMath::FindDeltaAngleDegrees(Me->GetControlRotation().Yaw,(Spot(C->At)-Here).Rotation().Yaw))<36;Prompt=TEXT("Left mouse   Thrust as it comes     A D   Step aside");Beam-=Dt;C->bLow=Leg==1||Leg==2;
    if(Leg==0)
    {
        // It goes round him first, a stone's throw off.
        const float A=FMath::DegreesToRadians(Borne%2?-40.f:40.f);const FVector2D Side(D.X*FMath::Cos(A)-D.Y*FMath::Sin(A),D.X*FMath::Sin(A)+D.Y*FMath::Cos(A));Trots(*C,Mine+Side*8.5f,Far>11?430:250,Dt);if(Beam<0&&Far>5.5f&&Far<11){Leg=1;Beam=.95f;}
    }
    else if(Leg==1)
    {
        C->Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(C->Yaw,YawTo(C->At,Mine)),-420*Dt,420*Dt);Stances(*C,Beam>.3f?0:40,Dt);Hint=TEXT("It lowers its head");HintLeft=.4f;if(Beam<0){Leg=2;Mark0=Mine-D*6.5f;}
    }
    else if(Leg==2)
    {
        const bool bThere=Trots(*C,Mark0,700,Dt);
        if(Swing>.08f&&Swing<.47f&&Far<2.8f&&bFacing)
        {
            ++Borne;++Landed;UE_LOG(LogTemp,Display,TEXT("NIGHT the spear goes in, %d of %d"),Borne,S.N);if(Borne>=S.N){C->bLow=false;Fells(*C);Gauge=0;Bar=-1;Swing=0;Disarm();return true;}
            Leg=3;const FVector2D Off(-D.Y,D.X);Mark0=C->At+Off*(Borne%2?7:-7)-D*3;Hint=TEXT("It squeals, and wheels away");HintLeft=1.8f;
        }
        else if(Far<1.05f)
        {
            ++Blows0;Strength-=.34f;Dark=.85f;Leg=3;UE_LOG(LogTemp,Display,TEXT("NIGHT the boar has him, %.2f left"),Strength);Me->LaunchCharacter(FVector(Town(Mine)-Town(C->At),0).GetSafeNormal()*380+FVector(0,0,160),true,true);
            if(Strength<=0){Bar=-1;Gauge=0;Disarm();Slips(TEXT("It has you down in the mud"));return false;}
        }
        else if(bThere){Leg=0;Beam=FMath::FRandRange(1.f,2.f);}
    }
    else if(Trots(*C,Mark0,540,Dt)){Leg=0;Beam=FMath::FRandRange(1.f,2.f);}
    return false;
}

// ---- a stone in a sling ----
bool ALakeErrand::Slings(FLakeStep& S,const FHands& H,float Dt)
{
    if(!bBegun)
    {
        bBegun=true;Borne=Leg=0;Knelt=-1;Flies=-1;Stock.Reset();for(const FVector2D& Q:S.Way)Stock.Add(Set(TEXT("Jar"),Q,Stands(),S.Secs));
        for(int32 I=0;I<S.Names.Num();++I)if(FLakeCreature* C=Herd.Find(S.Names[I])){C->Phase=0;C->Beat=3+4.5f*I;C->Round=2*PI*I/S.Names.Num()+.6f;}
        if(!Pebble.IsValid())Pebble=Piece(TEXT("SlingStone"),RootComponent,FTransform::Identity);Pebble->SetVisibility(false);Shows(TEXT("Sling"),true);
    }
    const int32 Need=S.Names.Num()+S.Way.Num();Goal=Need>1?FString::Printf(TEXT("%s: %d of %d"),*S.Goal,Borne,Need):S.Goal;if(S.Names.Num()&&S.N>0&&Leg){GaugeName=TEXT("The flock");Gauge=1-float(Leg)/S.N;}
    // Round and round, and let go when the mark is in its place.
    const FVector Eye0=Me->GetEye()->GetComponentLocation();if(Knelt>=0){Knelt+=Dt;Bar=.5f-.5f*FMath::Cos(Knelt*4.4f);BarLow=.40f;BarHigh=.66f;Prompt=TEXT("Left mouse   Let go");}else{Bar=-1;Prompt=Flies<0?TEXT("Left mouse   Swing it round"):TEXT("");}
    if(TObjectPtr<UStaticMeshComponent>* C=Held.Find(TEXT("Sling")))(*C)->SetRelativeLocationAndRotation(Knelt>=0?FVector(44,30,14):FVector(44,24,-14),Knelt>=0?FRotator(0,0,-FMath::Fmod(Knelt*820,360.f)):FRotator(0,0,4*FMath::Sin(Clock*2)));
    if(H.bStrike)
    {
        if(Knelt<0&&Flies<0){Knelt=0;LakeHear(this,TEXT("Whirl"),FVector::ZeroVector,.8f);}
        else if(Knelt>.25f)
        {
            const float Off=FMath::Max(0.f,FMath::Abs(Bar-.53f)-.13f)*(FMath::Sin(Knelt*4.4f)>0?1:-1);FRotator Aim=Me->GetControlRotation();Aim.Yaw+=Off*26;Aim.Pitch+=.4f-FMath::Abs(Off)*9;Fling=Aim.Vector()*Stone;PebbleAt=Eye0+Aim.Vector()*70;Knelt=-1;Bar=-1;Flies=0;Pebble->SetVisibility(true);++Blows0;
        }
    }
    const auto Lands=[&]{Flies=-1;Pebble->SetVisibility(false);};
    for(int32 K=0;K<4&&Flies>=0;++K)
    {
        const float T=Dt/4;Flies+=T;PebbleAt+=Fling*T;Fling.Z-=Drop*T;Pebble->SetWorldLocation(PebbleAt);
        for(int32 I=0;I<Stock.Num();++I)if(Stock[I].IsValid()&&Stock[I]->IsVisible()&&FVector::Distance(Stock[I]->GetComponentLocation()+FVector(0,0,18),PebbleAt)<34){Stock[I]->SetVisibility(false);LakeHear(this,TEXT("Shatter"),PebbleAt);Set(TEXT("Shards"),S.Way[I],S.Way[I]+FVector2D(1,0),S.Secs,false,.5f);++Borne;Tell1(TEXT("That's a stone that meant it"));Lands();break;}
        if(Flies>=0)for(const FString& N:S.Names)if(FLakeCreature* C=Herd.Find(N);C&&!C->bGone&&!C->bDead&&C->Phase<9&&FVector::Distance(Spot(C->At)+FVector(0,0,34),PebbleAt)<(Failed?95:72))
        {
            ++Borne;++Landed;Lands();UE_LOG(LogTemp,Display,TEXT("NIGHT the stone finds %s after %.0f s, %d thrown"),*N,In,Blows0);
            if(N==TEXT("torn")){Fells(*C);for(const FString& M:S.Names)if(FLakeCreature* Q=Herd.Find(M);Q&&Q!=C&&!Q->bGone&&!Q->bDead)Q->Phase=9;Borne=Need;}
            else C->Phase=9;
            break;
        }
        if(Flies>=0&&(Flies>2.6f||PebbleAt.Z<Ground(FVector2D(PebbleAt)).Z))Lands();
    }
    for(const FString& N:S.Names)
    {
        FLakeCreature* C=Herd.Find(N);if(!C||C->bGone||C->bDead)continue;
        const FVector2D Out=(C->At-S.A).GetSafeNormal();const float From=FVector2D::Distance(C->At,S.A);C->Beat-=Dt;C->bLow=C->Phase==1;
        if(C->Phase==9){if(Trots(*C,S.A+Out*46,560,Dt)||From>44){C->bGone=true;C->Horse.Root->SetVisibility(false,true);}continue;}
        if(C->Phase==0){C->Round+=Dt*.13f;const float R=16+2.5f*FMath::Sin(Clock*.4f+C->Round*3);Trots(*C,S.A+FVector2D(FMath::Cos(C->Round),FMath::Sin(C->Round))*R,From>24?430:225,Dt);if(C->Beat<0)C->Phase=1;continue;}
        if(Gap(C->At)<3.2f){C->Phase=0;C->Beat=FMath::FRandRange(6.f,10.f);continue;}
        if(C->Phase==1){if(Trots(*C,S.A+Out*7,95,Dt)||From<7.4f){C->Phase=2;C->Beat=1.1f;}continue;}
        if(C->Beat>0){Stances(*C,0,Dt);continue;}
        if(Trots(*C,S.A+Out*1.4f,520,Dt)||From<1.7f)
        {
            ++Leg;C->Round=FMath::Atan2(Out.Y,Out.X);C->Phase=0;C->Beat=FMath::FRandRange(8.f,13.f);Hint=TEXT("One of them has been in among the lambs");HintLeft=3;UE_LOG(LogTemp,Display,TEXT("NIGHT %s gets in, %d"),*N,Leg);
            if(S.N>0&&Leg>=S.N){Bar=-1;Gauge=0;Slips(TEXT("They have taken too many"));return false;}
        }
    }
    if(Borne<Need)return false;
    Bar=-1;BarLow=BarHigh=0;Gauge=0;Shows(TEXT("Sling"),false);return true;
}

// ---- in the ring ----
bool ALakeErrand::Wrestles(FLakeStep& S,const FHands& H,float Dt)
{
    FLakePerson& P=*Who(*S.Who);
    if(!bBegun)
    {
        if(Gap(S.A)>2.4f){Goal=S.Goal;return false;}
        bBegun=true;Borne=Leg=0;Meter=.5f;Beam=1.3f;Knelt=0;bLow=false;Mark0=(Metres(P.Feet())-Stands()).GetSafeNormal();if(Mark0.IsNearlyZero())Mark0=FVector2D(0,1);Me->bSeated=true;Goers.Remove(S.Who);
    }
    // The two of them, chest to chest, go to and fro over the sand.
    const float Give=(Meter-.5f)*1.2f;const FVector2D Mid=S.A+Mark0*Give;const FVector Ours=Spot(Mid-Mark0*.52f),His0=Spot(Mid+Mark0*.52f);Me->SetActorLocation(FMath::VInterpTo(Me->GetActorLocation(),FVector(FVector2D(Ours),Ours.Z+88),Dt,9));
    const float Yaw0=YawTo(Mid+Mark0,Mid-Mark0);Goal=S.N>1?FString::Printf(TEXT("%s   You %d, %s %d"),*S.Goal,Borne,TEXT("him"),Leg):S.Goal;
    if(Knelt>0)
    {
        // One of them is on his back, and gets up again.
        Knelt-=Dt;Gauge=0;Prompt.Reset();if(bLow)Down=FMath::FInterpTo(Down,Knelt>.8f?66.f:0.f,Dt,6);
        if(Knelt>0)return false;
        Down=0;if(Borne>=S.N){Me->bSeated=false;return true;}
        if(Leg>=int32(S.Reach)){Me->bSeated=false;if(S.Names[0].Len())Next0=Find(S.Names[0]);return true;}
        P.Doing=NAME_None;Meter=.5f;Beam=1.1f;bLow=false;
    }
    Beam-=Dt;const bool bPush=Beam<0;if(Beam<-1.35f)Beam=1.2f+1.1f*FMath::Frac((Borne+Leg*2+int32(In))*.618f);
    const float Toll=bPush?(H.bGuard?-.035f:H.Pull>.2f?-.46f:-.36f)*S.Pace:H.bGuard?-.03f:H.Pull>.2f?.235f:-.05f;Meter=FMath::Clamp(Meter+Toll*Dt,0.f,1.f);
    P.Act(P.Moves.Contains(TEXT("Hold"))?TEXT("Hold"):TEXT("Idle"));P.Stand(His0,Yaw0,FRotator(-(bPush?17.f:Beam<.3f?12.f:7.f),0,2.5f*FMath::Sin(Clock*3)).Quaternion());Down=FMath::FInterpTo(Down,H.bGuard?30.f:14.f+3*FMath::Sin(Clock*3),Dt,6);
    GaugeName=TEXT("Hold");Gauge=FMath::Max(Meter,.01f);Prompt=Meter>=.97f?TEXT("E   Throw him"):bPush?TEXT("Right mouse   Dig in"):TEXT("W   Push him back");
    if(S.bPatrol){if(Prompt.StartsWith(TEXT("E")))Prompt.Reset();if(Meter<.97f)return false;Gauge=0;return true;}
    if(Meter>=.97f&&H.bUse)
    {
        ++Borne;Knelt=Borne>=S.N?1.6f:3;bLow=false;Gauge=0;P.Stand(His0,Yaw0);UE_LOG(LogTemp,Display,TEXT("NIGHT he throws %s, %d to %d"),*S.Who,Borne,Leg);if(P.Moves.Contains(TEXT("Fall")))P.Act(TEXT("Fall"),false);else Lies(*S.Who,Mid+Mark0*.7f,Mid+Mark0*1.8f);
    }
    else if(Meter<=0){++Leg;Knelt=2.6f;bLow=true;Dark=.85f;Gauge=0;P.Doing=NAME_None;P.Act(TEXT("Idle"));P.Stand(His0,Yaw0);UE_LOG(LogTemp,Display,TEXT("NIGHT %s throws him, %d to %d"),*S.Who,Borne,Leg);}
    return false;
}

// ---- over the side, and down ----
bool ALakeErrand::Dives(FLakeStep& S,const FHands& H,float Dt)
{
    const FVector Over=Boat.Hull.Pos;
    if(!bBegun)
    {
        bBegun=true;Ship=nullptr;LakeHear(this,TEXT("Splash"));Me->bSeated=Me->bSwims=true;Me->SetActorEnableCollision(false);Me->GetCharacterMovement()->SetMovementMode(MOVE_None);Notice=1;Found=0;Borne=0;Beacon=Over+FRotator(0,Boat.Hull.Head+90,0).Vector()*210;Beacon.Z=0;Ease=2.4f;
        Glow(Beacon,16,1,false);Lit=Lamps.Last();Lit->SetLightColor(FColor(120,190,210));Lit->SetAttenuationRadius(1100);Burn.Last()=16;Flames.Last()->SetVisibility(false);
    }
    // Eyes a hand above the water, or anywhere below it.
    const FRotator Turn=Me->GetControlRotation();const FVector Step0=Turn.Vector()*H.Pull*165+FRotationMatrix(FRotator(0,Turn.Yaw,0)).GetUnitAxis(EAxis::Y)*H.Turn*95;if(!Borne)Beacon+=(Step0+FVector(0,0,9))*Dt;
    const float Bed=Ground(FVector2D(Beacon)).Z+52;Beacon.Z=FMath::Clamp(Beacon.Z,Bed,20.f);const FVector2D Off=FVector2D(Beacon-Over);if(Off.Size()>2600)Beacon=FVector(FVector2D(Over)+Off.GetSafeNormal()*2600,Beacon.Z);
    Me->SetActorLocation(Beacon-FVector(0,0,72));Down=0;const bool bUnder=Beacon.Z<4;if(Lit.IsValid())Lit->SetWorldLocation(Beacon+Turn.Vector()*60+FVector(0,0,40));
    Want=Light=bUnder?LakeMood(-60,40,0,.9f,2.6f,.4f,0,0,.02f,5.5f):Parts[Stage]->Sky;
    if(Borne){if(!Rested(.4f))return false;Borne=0;}
    Notice=FMath::Clamp(Notice+(bUnder?-.027f:.6f)*Dt,0.f,1.f);GaugeName=TEXT("Air");Gauge=FMath::Max(Notice,.01f);if(Notice<=0){Beacon.Z=20;Dark=.95f;Notice=.5f;Hint=TEXT("You come up choking");HintLeft=3;++Failed;}
    Prompt=TEXT("W   Swim the way you look");const uint32 Every=(1u<<S.Ways.Num())-1;
    if(Found==Every)
    {
        Goal=TEXT("Up, and back to the boat");if(bUnder||FVector::Dist2D(Beacon,Over)>420)return false;
        Prompt=TEXT("E   Climb in");if(!H.bUse)return false;
        Ease=.4f;Gauge=0;Notice=0;Me->bSwims=false;Me->SetActorEnableCollision(true);Me->GetCharacterMovement()->SetMovementMode(MOVE_Walking);Lit->SetVisibility(false);Want=Light=Parts[Stage]->Sky;Embark(Boat,FVector(-95,0,32));return true;
    }
    Goal=S.Goal;int32 Best=-1;float Close=230;for(int32 I=0;I<S.Ways.Num();++I)if(const float D=FVector::Distance(Beacon,Spot(S.Ways[I].At)+FVector(0,0,45));!(Found&1u<<I)&&D<Close){Close=D;Best=I;}
    if(Best<0)return false;
    Prompt=FString::Printf(TEXT("E   %s"),S.Ways[Best].Prompt);if(!H.bUse)return false;
    Found|=1u<<Best;const FString K=S.Ways[Best].Part;UE_LOG(LogTemp,Display,TEXT("NIGHT on the lake bed he finds %d of %d"),FMath::CountBits(uint64(Found)),S.Ways.Num());if(K.StartsWith(TEXT("!"))){Hint=K.Mid(1);HintLeft=5;}else{Borne=1;After=0;Story->Begin(K,{});bQuiet=false;}
    return false;
}
