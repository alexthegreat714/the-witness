#include "DayJob.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "LakeShiftClock.inl"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Work,Paid};
    constexpr float CrewDusk = 18.9f, NetsEnd = 15.8f;
    FLakeMood ShiftSky(const ADayJob& JobScene, float Hour)
    {
        LakeShiftClock::Set(JobScene, Hour);
        return TownSky(Hour);
    }

    // A late hire compresses the remaining work instead of rewinding the sky.
    float WorkHour(float Hired, float Start, float End, float Fraction)
    {
        return FMath::Lerp(FMath::Clamp(Hired, Start, End), End, Fraction);
    }
    // In town metres. The stones lie on the street outside the east door, and go up at the west wall.
    const FVector2D Stones(10.2,34.4),Wall(-3.5,36.6),Ruler(-1.6,40.9),Doorstep(8.1,38.1),NetMan(-18.62,79.04),NetMe(-17.2,80.1),NetPile0(-17.5,78.5),Shore(24,-19),Mole(-65.4,6.2);
    constexpr int32 Blocks0=5,Nets=4,Stitches=5,Casts=3;
    const FVector Bench(-165,0,30);
    const FVector2D SpringsM(960,640),OutM(1770,1380),CoveM(1840,1560);
    FVector2D M(const FVector2D& P){return ALakeMission::Metres(FVector(P.X*100,P.Y*100,0));}
}
const TCHAR* ADayJob::Title() const {return Job==TEXT("haul")?TEXT("A Day's Hauling"):Job==TEXT("nets")?TEXT("Torn Nets"):Job==TEXT("crew")?TEXT("A Man Short"):TEXT("Don't Open the Sacks");}
void ADayJob::Begins()
{
    Job=Story->Text(TEXT("job"));if(!Knows(Job)){UE_LOG(LogTemp,Error,TEXT("NIGHT no such work as '%s'"),*Job);Job=TEXT("haul");}
    Holds(TEXT("CarryStone"),FTransform(FRotator(4,8,0),FVector(52,0,-34),FVector(.8f)));
    if(Job==TEXT("crew")||Job==TEXT("cargo"))
    {
        MakeBoat(Boat,Job==TEXT("crew")?TEXT("BoatMoored"):TEXT("FlatBoat"),Job==TEXT("crew")?1:.8f);
        const bool bFish=Job==TEXT("crew");for(int32 I=0;I<(bFish?3:6);++I)Stock.Add(Piece(bFish?TEXT("BasketFish"):TEXT("Sacks"),Boat.Hull.Root.Get(),bFish?FTransform(FRotator(0,40*I,0),FVector(20-52*I,34,4)):FTransform(FRotator(0,30+75*I,0),FVector(60+34*(I/2),I%2?22:-22,-14+4*(I/2)),FVector(.62f))));
        // The cargo crossing opens after midnight, even if he was hired
        // early enough that the return would appear to be the same morning.
        Story->LastHour = bFish ? FMath::Max(CrewDusk, Story->LastHour) : 23.9f;
        if(!bFish)MakeBoat(Watch,TEXT("BoatMoored"),1);
    }
}
void ADayJob::Arrange()
{
    // Shallum pays on his doorstep in the afternoon.
    if(Stage==Paid && Job!=TEXT("nets"))
    {
        Me->Burden=1;Me->bSeated=false;Down=0;if(Boat.Hull.Root.IsValid())Disembark();Watch.bOut=false;if(Watch.Hull.Root.IsValid())Watch.Hull.Root->SetVisibility(false,true);
        if(Job==TEXT("haul")){Light=ShiftSky(*this,17.4f);Crowd(true,17.4f);Bring(TEXT("asher"),TEXT("Cook"),TEXT("Gidon"),Doorstep+FVector2D(2.2,-.4),Doorstep+FVector2D(4.6,-1));Put(Doorstep+FVector2D(4.4,-1.1),Spot(Doorstep+FVector2D(2.2,-.4))+FVector(0,0,140));Says(TEXT("The end of the day"));}
        else if(Job==TEXT("crew"))
        {
            Light=ShiftSky(*this,6.1f);Crowd(true,6.1f);SetBoat(Boat,Shore+FVector2D(0,-6.4),Shore+FVector2D(1,-1));Boat.bShipped=true;
            Bring(TEXT("nebat"),TEXT("Salter"),TEXT("Salter"),Shore+FVector2D(-1.2,-.6),Shore+FVector2D(1.4,.4));for(int32 I=0;I<FMath::Max(1,Good);++I)Set(TEXT("BasketFish"),Shore+FVector2D(-.9+.8*I,.9),Shore+FVector2D(I,4));
            Put(Shore+FVector2D(1.4,.2),Spot(Shore+FVector2D(-1.2,-.6))+FVector(0,0,140));Says(TEXT("Sunrise, on the beach"));
        }
        else {Light=ShiftSky(*this,5.f);Crowd(true,5);Bring(TEXT("raddai"),TEXT("Clerk"),TEXT("Rebel"),Mole,Mole+FVector2D(2.2,.8));Put(Mole+FVector2D(2.2,.8),Spot(Mole)+FVector(0,0,140));Says(TEXT("Before dawn, behind the jetties"));}
        return;
    }
    if (Stage==Work)
    {
        Done=Good=Torn=0;Breath=Pull0=Strain=Mark=0;bLoad=bSpent=false;
    }
    if(Job==TEXT("haul"))
    {
        const float Hour = WorkHour(Story->LastHour, 8.f, 16.75f, 0.f);
        Light=ShiftSky(*this,Hour);Crowd(true,Hour);
        for(int32 I=0;I<Blocks0;++I)Set(TEXT("CarryStone"),Stones+FVector2D(-.8+.8*(I%3),.8*(I/3)),Stones+FVector2D(I,3),15.5f)->ComponentTags.Add(*FString::FromInt(I));
        Set(TEXT("Hoist"),{-2.9,39.3},{-7.9,39.3},0,true);Bring(TEXT("asher"),TEXT("Cook"),TEXT("Gidon"),Ruler,Wall);
        if(ALakeThrong* T=Throng()){T->Keep(Spot({-2.55,40.55}),YawTo({-2.55,40.55},{-2.9,39.3}),0,31);T->Keep(Spot({1.9,43.4}),YawTo({1.9,43.4},{0,45}),0,52);T->Keep(Spot({5.4,41.2}),YawTo({5.4,41.2},{4,38}),0,57);}
        Put(Stones+FVector2D(1.9,1.6),Spot(Stones)+FVector(0,0,40));Says(Hour>=12.f ? TEXT("At the synagogue") : TEXT("Morning, at the synagogue"));ShotAt=20;
    }
    else if(Job==TEXT("nets"))
    {
        const float Hour = Stage==Paid ? NetsEnd : WorkHour(Story->LastHour, 9.f, NetsEnd, 0.f);
        Light=ShiftSky(*this,Hour);Crowd(true,Hour);
        FLakePerson& S=Bring(TEXT("shallum"),TEXT("Salter"),TEXT("Elder"),NetMan,NetMe,{TEXT("Sit")});Sits(S,NetMan,NetMe);
        Set(TEXT("NetHeap"),NetPile0,NetMe);Set(TEXT("NetArmful"),FMath::Lerp(NetMan,NetMe,.42f),NetMe);Set(TEXT("Stool"),NetMe,NetMan);Set(TEXT("NetRack"),NetPile0+FVector2D(-1.6,-1.7),NetMe);
        Me->bSeated=true;Down=42;Put(NetMe,Stage==Paid ? Spot(NetMan)+FVector(0,0,105) : Spot(NetPile0)+FVector(0,0,30));
        Says(Stage==Paid ? TEXT("Afternoon, at Shallum's doorstep") : TEXT("Shallum's doorstep"));ShotAt=9;
    }
    else if(Job==TEXT("crew"))
    {
        Light=ShiftSky(*this,Story->LastHour);for(auto& S:Stock)if(S.IsValid())S->SetVisibility(false);
        const FVector2D From=Shore+FVector2D(0,-60);SetBoat(Boat,From,M(SpringsM));Boat.bShipped=false;Bring(TEXT("nebat"),TEXT("Salter"),TEXT("Salter"),Shore,From,{TEXT("Sit")});Bring(TEXT("hand"),TEXT("Clerk"),TEXT("Villager"),Shore,From,{TEXT("Sit")});
        Embark(Boat,Bench);Beacon=Boat.Hull.Pos+(FVector(Town(M(SpringsM)),0)-Boat.Hull.Pos).GetSafeNormal2D()*6500;Says(TEXT("Dusk, in Nebat's boat"));ShotAt=6;
    }
    else
    {
        LakeShiftClock::Set(*this, .5f); // After midnight, under the patrol's lamp.
        Light=LakeMood(24,12,6,.13f,.9f,-1.75f,1,0,.06f,0);for(auto& S:Stock)if(S.IsValid())S->SetVisibility(true);
        SetBoat(Boat,M(OutM),M(CoveM));Boat.bShipped=false;Embark(Boat,Bench);const FVector F=Boat.Hull.Way(),R(-F.Y,F.X,0);Beacon=Boat.Hull.Pos+F*17500;Post=Boat.Hull.Pos+F*9500;
        SetBoat(Watch,Metres(Post-R*6000),Metres(Post+R*6000));Beam=1;Glow(Beacon+FVector(0,0,160),30,60,false);Lit=nullptr;Notice=0;
        for(const TCHAR* N:{TEXT("soldier"),TEXT("second")})Bring(N,N[1]=='o'?TEXT("Salter"):TEXT("Clerk"),TEXT("Soldier"),M(OutM),M(CoveM),{TEXT("Sit")},1,true);
        Says(Lost?TEXT("The lake, the next dark night"):TEXT("Off Hippos, after midnight"),TEXT("Row for the light on the far shore. Keep out of the patrol's lamp"));ShotAt=6;
    }
}
void ADayJob::Hauls(const FHands& H,float Dt)
{
    Light=ShiftSky(*this,WorkHour(Story->LastHour, 8.f, 16.75f, Done/float(Blocks0)));
    const FVector2D Lay=Wall+FVector2D(.5f*(Done%3),0);
    if(!bLoad)
    {
        Me->Burden=1;Breath=FMath::Max(0.f,Breath-Dt*.3f);Goal=FString::Printf(TEXT("Carry stone in to the west wall: %d of %d"),Done,Blocks0);
        if(Gap(Stones)<2.9f){Prompt=TEXT("E   Lift a stone");if(H.bUse){bLoad=true;bSpent=false;Shows(TEXT("CarryStone"),true,.5f);for(UStaticMeshComponent* C:Props)if(C->ComponentHasTag(*FString::FromInt(Done)))C->SetVisibility(false);}}
        return;
    }
    // The faster he goes with it, the sooner his arms give out.
    const float Pace=Me->GetVelocity().Size2D();Breath=FMath::Clamp(Breath+Dt*(Pace>30?.030f+.00022f*Pace:-.20f),0.f,1.f);if(Breath>=1)bSpent=true;else if(Breath<.55f)bSpent=false;
    Me->Burden=bSpent?.06f:.52f;Gauge=Breath;GaugeName=TEXT("Arms");Goal=bSpent?TEXT("Stand still and get your breath"):TEXT("In through the door, to the west wall");
    if(Gap(Wall)<2.6f)
    {
        Prompt=TEXT("E   Set it down");
        if(H.bUse){bLoad=false;Shows(TEXT("CarryStone"),false);Me->Burden=1;Set(TEXT("CarryStone"),Lay,Lay+FVector2D(0,3),15.5f+(Done>2?27:0));++Done;UE_LOG(LogTemp,Display,TEXT("NIGHT stone %d is at the wall after %.0f s"),Done,In);if(Done==Blocks0){Pay=16;Enter(Paid);}}
    }
}
void ADayJob::Mends(const FHands& H,float Dt)
{
    // The needle goes to and fro, and a knot holds only where the edge of the tear is.
    const int32 Knot=Done%Stitches,Net=Done/Stitches;if(Net>=Nets){Enter(Paid);return;}
    Light=ShiftSky(*this,WorkHour(Story->LastHour, 9.f, NetsEnd, Done/float(Stitches*Nets)));
    const float Fast=.62f+.13f*Net;Mark=FMath::Fmod(Mark+Dt*Fast,2.f);Bar=Mark<1?Mark:2-Mark;const float At0=.2f+.55f*FMath::Frac((Done+1)*.618f),Wide=.17f-.018f*Net;BarLow=At0;BarHigh=At0+Wide;
    Goal=FString::Printf(TEXT("Mend the nets: %d of %d"),Net,Nets);Prompt=FString::Printf(TEXT("E   Tie the knot   (%d of %d)"),Knot+1,Stitches);
    if(!H.bUse||In<1.5f)return;
    if(Bar>=BarLow-.02f&&Bar<=BarHigh+.02f){++Done;if(Done%Stitches==0){const bool bNeat=Torn==0;Good+=bNeat;Pay+=bNeat?3:2;Torn=0;Tell0(bNeat?TEXT("Neat work: three issar"):TEXT("It will hold: two issar"));}BarLow=BarHigh=0;}
    else{++Torn;Tell0(TEXT("It slips. Again"));}
}
void ADayJob::Fishes(const FHands& H,float Dt)
{
    FLakePerson& N=*Who(TEXT("nebat"));FLakePerson& O=*Who(TEXT("hand"));const bool bThere=Phase>0;
    Rows(Boat,bThere?0:H.Pull,bThere?0:H.Turn,Dt,1.25f);Aboard(N,Boat,{175,30,26.5},Phase==0?170:95);Aboard(O,Boat,{95,-42,26.5},Phase==0?175:85);
    if(Phase==0)
    {
        const float Far=FVector::Dist2D(Boat.Hull.Pos,Beacon)/100;Goal=FString::Printf(TEXT("Row to the springs: %.0f m"),FMath::Max(0.f,Far-9));if(In<9)Prompt=TEXT("W   Pull     A D   Steer");
        if(Far<10){Phase=1;Boat.bShipped=true;Goal.Reset();UE_LOG(LogTemp,Display,TEXT("NIGHT over the springs after %.0f s"),In);}
        return;
    }
    // Pull while the net gives, and let it ride when it does not.
    Light=ShiftSky(*this,FMath::Max(Story->LastHour,19.2f)+1.3f*Done);
    Goal=FString::Printf(TEXT("Haul the net: %d of %d"),Done,Casts);Prompt=TEXT("Hold E   Haul      let go   when the net strains");
    const float Tug=.55f+.45f*FMath::Sin(Clock*1.7f)*FMath::Sin(Clock*.63f+Done);if(H.bHold){Pull0+=Dt*.105f;Strain+=Dt*(.16f+.34f*Tug);}else{Pull0=FMath::Max(0.f,Pull0-Dt*.02f);Strain-=Dt*.55f;}Strain=FMath::Clamp(Strain,0.f,1.f);
    Bar=FMath::Min(Pull0,1.f);BarLow=BarHigh=0;Gauge=Strain;GaugeName=TEXT("Strain");
    if(Strain>=1){Strain=.45f;Pull0=FMath::Max(0.f,Pull0-.35f);++Torn;Tell0(TEXT("A mesh goes. Ease off"));}
    if(Torn>=3){Pull0=Strain=0;Torn=0;++Done;if(Done==Casts)Enter(Paid);else Tell0(TEXT("She comes up torn, and nearly empty. Cast again"));return;}
    if(Pull0>=1){Pull0=Strain=0;Good+=Torn==0;Torn=0;if(Stock.IsValidIndex(Done)&&Stock[Done].IsValid())Stock[Done]->SetVisibility(true);++Done;if(Done==Casts)Enter(Paid);else Tell0(TEXT("In she comes. Cast again"));}
}
void ADayJob::Ferries(const FHands& H,float Dt)
{
    if(!Watch.bOut)return;
    Rows(Boat,H.Pull,H.Turn,Dt,1.6f);const FVector F=(Beacon-Post).GetSafeNormal2D(),R(-F.Y,F.X,0);const FVector To=Post+R*Beam*6000;
    if(Steers(Watch,Metres(To),150,Dt)||FVector::Dist2D(Watch.Hull.Pos,To)<700)Beam=-Beam;
    Aboard(*Who(TEXT("soldier")),Watch,{250,0,30},0);Aboard(*Who(TEXT("second")),Watch,{-150,0,26},0);
    if(!Lit.IsValid()){Glow(Watch.Hull.Pos,42,26,false);Lit=Lamps.Last();Flare=Flames.Last();Lit->SetAttenuationRadius(2600);}
    const FVector Lamp0=Watch.Hull.At().TransformPosition(FVector(385,0,210));Lit->SetWorldLocation(Lamp0);const float Near0=FVector::Dist2D(Watch.Hull.Pos,Boat.Hull.Pos)/100;if(Flare.IsValid()){Flare->SetWorldLocation(Lamp0);Flare->SetWorldScale3D(FVector(FMath::Clamp(Near0/14,1.f,6.f)));}
    const bool bLoud=H.Pull>.5f;Notice=FMath::Clamp(Notice+Dt*(Near0<(bLoud?34:20)?(bLoud?.42f:.20f):-.16f),0.f,1.f);Gauge=Notice;GaugeName=TEXT("Seen");
    const float Far=FVector::Dist2D(Boat.Hull.Pos,Beacon)/100;if(In<9)Prompt=TEXT("W   Pull     A D   Steer");if(In>9)Goal=FString::Printf(TEXT("Row for the light on the far shore: %.0f m. Keep out of the patrol's lamp"),FMath::Max(0.f,Far-12));
    if(Notice>=1)
    {
        Notice=0;++Lost;UE_LOG(LogTemp,Display,TEXT("NIGHT the patrol has the sacks, %.0f m off, after %.0f s"),Near0,In);
        // Once is bad luck. After that Raddai has nothing more to send.
        if(Lost==1){Enter(Work);Hint=TEXT("They came alongside, and took the sacks");HintLeft=5;}else{++Story->Wanted.FindOrAdd(TEXT("antipas"));Ends(6.2f,TEXT("They took the sacks, and your name"));}
        return;
    }
    if(Far<14){UE_LOG(LogTemp,Display,TEXT("NIGHT the sacks are over after %.0f s"),In);Pay=32;Enter(Paid);}
}
void ADayJob::Play(const FHands& H,float Dt)
{
    if(Stage==Work){if(Job==TEXT("haul"))Hauls(H,Dt);else if(Job==TEXT("nets"))Mends(H,Dt);else if(Job==TEXT("crew"))Fishes(H,Dt);else Ferries(H,Dt);return;}
    if(Job==TEXT("nets")&&Phase==0){Me->bSeated=true;Down=42;}
    if(FLakePerson* P=Who(Job==TEXT("haul")?TEXT("asher"):Job==TEXT("crew")?TEXT("nebat"):Job==TEXT("cargo")?TEXT("raddai"):TEXT("shallum")))if(P->Doing!=TEXT("Sit"))P->Face(Here,Dt);
    if(Phase==0&&In>1.2f){Phase=1;bQuiet=false;Story->Begin(Job==TEXT("haul")?TEXT("job_synagogue_paid"):Job==TEXT("nets")?TEXT("job_nets_paid"):Job==TEXT("crew")?TEXT("job_crew_paid"):TEXT("job_cargo_paid"),{});ShotAt=In+1.5f;}
    if(Phase==1&&Rested(1.2f))
    {
        Phase=2;Me->bSeated=false;const TCHAR* Got=TEXT("");static FString Line;
        if(Job==TEXT("crew"))
        {
            const int32 Share=1+(Good>1);
            Story->Count(TEXT("fish"),Story->Number(TEXT("fish"))+Share);
            if(Story->FirstBasket==ULakeStory::EBasket::Promised)
            {
                Story->FirstBasket=ULakeStory::EBasket::Ready;
                Story->Journal.AddUnique(TEXT("First basket. Nahum has ten issar. Mother needs fish."));
                Line=Share>1?TEXT("Two baskets. One set aside for Nahum or Mother."):TEXT("One basket. Nahum or Mother?");
                UE_LOG(LogTemp,Display,TEXT("BASKET landed share=%d"),Share);
            }
            else Line=Share>1?TEXT("Two baskets of fish. The fishmonger buys them in the market"):TEXT("A basket of fish. The fishmonger buys it in the market");
        }
        else{Story->Count(TEXT("purse"),Story->Number(TEXT("purse"))+Pay);Line=Pay%16?FString::Printf(TEXT("%d issar"),Pay):Pay==16?FString(TEXT("A denarius")):FString::Printf(TEXT("%d denarii"),Pay/16);}
        Got=*Line;Story->Count(TEXT("days_worked"),Story->Number(TEXT("days_worked"))+1);Ends(Job==TEXT("haul")?17.6f:Job==TEXT("nets")?NetsEnd:Job==TEXT("crew")?6.4f:5.6f,Got);
    }
}
FString ADayJob::Outcome() const {return FString::Printf(TEXT("%s, paid %d, good %d, lost %d, purse %d, fish %d"),*Job,Pay,Good,Lost,Story->Number(TEXT("purse")),Story->Number(TEXT("fish")));}
void ADayJob::Plays(FHands& H,float Dt)
{
    static const bool bPoor=Flag(TEXT("LakeStray"));
    const auto Head=[&](const FLakeBoat& B,const FVector& To){const float Off0=FMath::FindDeltaAngleDegrees(B.Hull.Head,(To-B.Hull.Pos).Rotation().Yaw);H.Turn=FMath::Abs(Off0)>5?FMath::Sign(Off0):0;H.Pull=FMath::Abs(Off0)<100?1:.4f;Gaze=B.Hull.Pos+B.Hull.Way()*1500+FVector(0,0,90);};
    if(Stage==Paid){Eyes(Job==TEXT("haul")?TEXT("asher"):Job==TEXT("crew")?TEXT("nebat"):Job==TEXT("cargo")?TEXT("raddai"):TEXT("shallum"));return;}
    if(Job==TEXT("haul")){const FVector2D To=bLoad?Wall+FVector2D(1.4,1.1):Stones+FVector2D(.4,1.9);if(Gap(To)>.7f&&!bSpent)Drive(To);H.bUse=Beats()&&Gap(To)<1.4f;}
    else if(Job==TEXT("nets")){Gaze=Spot(NetPile0)+FVector(0,0,40);const float Mid=(BarLow+BarHigh)/2;H.bUse=In>1.6f&&(FMath::Abs(Bar-Mid)<.04f||(bPoor&&Beats()));}
    else if(Job==TEXT("crew")){if(Phase==0)Head(Boat,Beacon);else{Gaze=Who(TEXT("nebat"))->Feet()+FVector(0,0,90);bHeld=bHeld?Strain<.82f:Strain<.30f;H.bHold=bPoor||bHeld;}}
    else
    {
        // He waits outside the lamp until it has gone by, and crosses behind it.
        const FVector F=(Beacon-Post).GetSafeNormal2D(),R(-F.Y,F.X,0);const float Along=(Boat.Hull.Pos-Post)|F,Theirs=(Watch.Hull.Pos-Post)|R,Mine0=(Boat.Hull.Pos-Post)|R;const bool bComing=(Mine0-Theirs)*Beam>-800;
        Head(Boat,Beacon);if(!bPoor&&Along<-3600&&Along>-5200&&!(!bComing&&FMath::Abs(Mine0-Theirs)>1500)&&FMath::Abs(Mine0-Theirs)<5200)H.Pull=0;
    }
}
