#include "LakeErrand.h"
#include "LakeSound.h"
#include "LakeRegion.h"
#include "LakeStoryMotion.inl"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    const FVector Bench(-95,0,32);
    // What each body has been taught, beyond standing and walking.
    TArray<const TCHAR*> Taught(const FString& Body,bool bFights)
    {
        if(Body==TEXT("Widow"))return {TEXT("Sit"),TEXT("Kneel")};
        if(Body==TEXT("Miriam")||Body==TEXT("Cook"))return {TEXT("Sit"),TEXT("Kneel"),TEXT("Run")};
        if(!bFights)return {TEXT("Sit"),TEXT("Kneel"),TEXT("Run")};
        if(Body==TEXT("Clerk"))return {TEXT("Sit"),TEXT("Kneel"),TEXT("Run"),TEXT("Punch"),TEXT("Hit")};
        return {TEXT("Sit"),TEXT("Kneel"),TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall"),TEXT("Hold")};
    }
}
FLakePart& FLakePart::Storm(){bSky=true;Sky=LakeMood(24,12,6,.24f,1.2f,-1.05f,0,1,.85f,.8f);return *this;}
FLakePart& FLakePart::Night(){bSky=true;Sky=LakeMood(24,12,6,.42f,1,-1.35f,1,0,.05f,0);return *this;}

// ---- the list ----
FLakePart& ALakeErrand::Part(const TCHAR* Name,float Hour,const TCHAR* Card0,FVector2D At,FVector2D Look0)
{
    FLakePart& P=*Parts.Add_GetRef(MakeShared<FLakePart>());P.Name=Name;P.Hour=Hour;P.Card=Card0;P.At=At;P.Look=Look0;return P;
}
TArray<const TCHAR*> ALakeErrand::Names() const {TArray<const TCHAR*> N;for(const auto& P:Parts)N.Add(*P->Name);return N;}
int32 ALakeErrand::Find(const FString& Name) const
{
    for(int32 I=0;I<Parts.Num();++I)if(Parts[I]->Name==Name)return I;
    UE_LOG(LogTemp,Error,TEXT("NIGHT %s has no part called %s"),Title(),*Name);return Stage;
}
void ALakeErrand::Begins()
{
    const FString Key=Story->Text(TEXT("errand"));for(const TArray<FLakeTale>* L:{&LakeTales(),&LakeChances()})for(const FLakeTale& T:*L)if(Key==T.Offer.Key)Tale=&T;
    if(!Tale){UE_LOG(LogTemp,Error,TEXT("NIGHT no errand called '%s'"),*Key);Tale=&LakeTales()[0];}
    Tale->Write(*this);if(Tale->Offer.bChance)Marks.AddUnique(TEXT("hp_way"));bool bBoat=false,bWatch=false,bRival=false;
    for(const auto& P:Parts)for(const FLakeStep& W:P->Steps){if(W.What==FLakeStep::Row){bBoat=true;bWatch|=W.bPatrol;}if(W.What==FLakeStep::Race)bRival=true;if(W.What==FLakeStep::Sling&&!Hands.Contains(TEXT("Sling")))Hands.Add(TEXT("Sling"),FTransform(FVector(44,24,-14)));}
    for(const auto& H:Hands)Holds(*H.Key,H.Value);
    if(bBoat)MakeBoat(Boat,TEXT("Skiff"),.72f);if(bWatch)MakeBoat(Watch,TEXT("BoatMoored"),1);if(bRival){MakeBoat(Boat,TEXT("BoatOld"),.86f);MakeBoat(Rival,TEXT("BoatMoored"),.86f);}
}
FVector2D ALakeErrand::Free(FVector2D P,float Within) const
{
    if(Paths.Open(P))return P;
    for(float R=.4f;R<=Within;R+=.4f)for(int32 K=0;K<16;++K){const FVector2D Q=P+FVector2D(FMath::Cos(K*PI/8),FMath::Sin(K*PI/8))*R;if(Paths.Open(Q))return Q;}
    UE_LOG(LogTemp,Error,TEXT("NIGHT nowhere to stand near %.1f,%.1f in %s"),P.X,P.Y,Stage>=0?*Parts[Stage]->Name:TEXT("?"));return P;
}
void ALakeErrand::Arrange()
{
    FLakePart& P=*Parts[Stage];Step=0;Since=0;bBegun=bBears=bLow=bStill=false;Next0=-1;Goers.Reset();Beats0.Reset();Trails.Reset();Torches.Reset();Cradled.Reset();Foes.Reset();Mates.Reset();Notice=0;Floored=0;Strength=1;
    Light=P.bSky?P.Sky:TownSky(P.Hour);Away.Reset();Regrows();Ease=.4f;for(auto& C:Herd)if(C.Value.Horse.Root.IsValid()){C.Value.bGone=true;C.Value.Horse.Root->SetVisibility(false,true);}if(Pebble.IsValid())Pebble->SetVisibility(false);
    Perch=P.Shelf*100;bAhead=false;Mark0=FVector2D::ZeroVector;
    if(P.High.X>P.Low.X)Chart(P.Low,P.High);else if(!P.bAlone)Crowd(true,P.Hour);
    TSet<FString> Fighters;for(const FLakeStep& W:P.Steps)if(W.What==FLakeStep::Wrestle)Fighters.Add(W.Who);
    for(const FLakeStep& W:P.Steps)if(W.What==FLakeStep::Fight||W.What==FLakeStep::Flee){for(const FString& N:W.Names){FString A,B;Fighters.Add(N.Split(TEXT(","),&A,&B)?A:N);}TArray<FString> F;W.Other.ParseIntoArray(F,TEXT(";"));for(const FString& N:F)Fighters.Add(N);}
    for(const FLakeCast& C:P.Men)
    {
        const FString Pose=C.Pose;const bool bAfloat=P.Steps.ContainsByPredicate([](const FLakeStep& W){return W.What==FLakeStep::Race;}),bSits=Pose==TEXT("Sit"),bKneels=Pose==TEXT("Kneel");const FVector2D At=bAfloat||bSits||bKneels||Pose==TEXT("Lie")||Pose==TEXT("Exact")?C.At:Free(C.At);
        FLakePerson& M0=Bring(C.Name,C.Body,C.Dress,At,C.Faces,Taught(C.Body,Fighters.Contains(C.Name)||Pose==TEXT("Fights")),C.Size,C.bSoldier);
        if(bSits)Sits(M0,At,C.Faces);else if(bKneels){M0.Act(TEXT("Kneel"));M0.Stand(Spot(At)-FVector(0,0,Knees*C.Size),YawTo(At,C.Faces));}else if(Pose==TEXT("Lie"))Lies(C.Name,At,C.Faces);else if(Pose==TEXT("Hidden"))M0.Hide(true);
    }
    WaterJar.Reset();
    for(const FLakeThing& T:P.Things)
    {
        auto* Item=Set(T.Name,T.At,T.Faces.X>1e8?T.At+FVector2D(1,0):T.Faces,T.Up,T.bSolid,T.Size);
        if(P.Name==TEXT("turn")&&FCString::Strcmp(T.Name,TEXT("Jar"))==0)WaterJar=Item;
    }
    for(const FLakePart::FBare& B:P.Bare)Mows(B.At,B.Wide,B.Piece);for(const FLakeWild& W:P.Beasts)Tame(W);
    for(const FLakePart::FFire& F:P.Fires)Glow(Spot(F.At)+FVector(0,0,F.Up),F.Candelas,F.Size,true);
    for(const FLakePart::FRing& R:P.Rings)if(ALakeThrong* T=Throng()){FRandomStream Luck(R.Seed);for(int32 I=0;I<R.Count;++I){const float A=2*PI*(I+Luck.FRandRange(-.3f,.3f))/R.Count,Far=R.Wide*Luck.FRandRange(.8f,1.35f);const FVector2D Q=Free(R.At+FVector2D(FMath::Cos(A),FMath::Sin(A))*Far);T->Keep(Spot(Q),YawTo(Q,R.At),0,R.Seed*13+I);}}
    const bool bRows=P.Steps.ContainsByPredicate([](const FLakeStep& W){return W.What==FLakeStep::Row||W.What==FLakeStep::Race;})&&!P.Low.X;
    // Leave a walker already at a local encounter on the side they approached
    // from. Keep the authored marks for separate sets, boats and time jumps.
    const bool bArrived=!bAuto&&Stage==0&&Tale->Offer.bChance&&P.High.X<=P.Low.X&&
        !P.bAlone&&!Me->bRiding&&Me->GetActorEnableCollision()&&Me->GetCharacterMovement()->IsMovingOnGround()&&
        FVector2D::Distance(Stands(),P.At)<4.f&&FVector2D::Distance(Stands(),Tale->Offer.At)<3.6f&&
        !P.Men.ContainsByPredicate([this](const FLakeCast& C){return FVector2D::Distance(Stands(),C.At)<.78f;});
    if(!bRows&&!bArrived)Put(Free(P.At),Spot(P.Look)+FVector(0,0,125));
    if(!P.Card.IsEmpty())Says(*P.Card);if(P.Sets)P.Sets();ShotAt=-1;Primes();
}
void ALakeErrand::Primes()
{
    const FLakePart& P=*Parts[Stage];if(Step>=P.Steps.Num())return;const FLakeStep& S=P.Steps[Step];if(S.What==FLakeStep::Row||S.What==FLakeStep::Race||S.What==FLakeStep::Dive||S.A.IsZero())return;
    Back2=Free(S.A);Goal2=S.What==FLakeStep::Carry?Free(S.B):Back2;
}

// ---- what he can ask of it ----
bool ALakeErrand::Chose(const TCHAR* Words) const {return Story->Picked.Contains(Words);}
bool ALakeErrand::Is(const TCHAR* Var) const {return Story->Is(Var);}
bool ALakeErrand::Is(const TCHAR* Var,const TCHAR* Value) const {return Story->Text(Var)==Value;}
void ALakeErrand::Refuses(const TCHAR* Words){bRefused=true;Ends(Parts[Stage]->Hour+.4f,Words);}
void ALakeErrand::Earns(int32 Issar,const TCHAR* Say){LakeHear(this,TEXT("Coins"));Story->Count(TEXT("purse"),Story->Number(TEXT("purse"))+Issar);if(Issar>0)Tell1(Say?Say:Issar%16?*FString::Printf(TEXT("%d issar"),Issar):Issar==16?TEXT("A denarius"):*FString::Printf(TEXT("%d denarii"),Issar/16));}
void ALakeErrand::GoodName(int32 By){Story->Count(TEXT("good_name"),FMath::Clamp(Story->Number(TEXT("good_name"))+By,-2,2));}
void ALakeErrand::Rounds(const TCHAR* Name,TArray<FVector2D> Way,float Pace){FRound& R=Beats0.Add(Name);for(const FVector2D& Q:Way)R.Way.Add(Free(Q));R.Pace=Pace;}
void ALakeErrand::Lies(const TCHAR* Name,FVector2D At,FVector2D Head,float Up){if(FLakePerson* P=Who(Name)){P->Hide(false);P->Doing=NAME_None;P->Act(TEXT("Idle"));P->Lie(Spot(At)+FVector(0,0,Up),FVector(Town(Head)-Town(At),0).GetSafeNormal(),FVector::UpVector);P->Doing=TEXT("Lie");}}
void ALakeErrand::Drops(const TCHAR* Name){if(FLakePerson* P=Who(Name)){if(P->Moves.Contains(TEXT("Fall")))P->Act(TEXT("Fall"),false);else Lies(Name,Metres(P->Feet()),Metres(P->Feet())+FVector2D(1,.4));}}
void ALakeErrand::Still(bool bOn){bStill=bOn;Me->bSeated=bOn;}
void ALakeErrand::Sound(const TCHAR* Name,const TCHAR* Line){Story->Bark(Name,Line);}
void ALakeErrand::Wears(const TCHAR* Name,const TCHAR* Piece0,const TCHAR* Bone,const FVector& At,float Size)
{
    const FString Key=FString(Name)+Piece0;FLakePerson* P=Who(Name);if(!P||Worn.Contains(Key))return;Worn.Add(Key);
    const FVector Full=P->Actor->GetActorScale3D();P->Actor->SetActorScale3D(FVector::OneVector);if(UStaticMeshComponent* C=P->Wear(Piece0,Bone,At);C&&Size!=1)C->SetWorldScale3D(FVector(Size));P->Actor->SetActorScale3D(Full);
}
void ALakeErrand::Send0(const TCHAR* Name,const TCHAR* Whom)
{
    FLakePerson* P=Who(Name);if(!P)return;const FLakePerson* W=*Whom?Who(Whom):nullptr;Trails.Remove(Name);Beats0.Remove(Name);
    const FVector2D At=Metres(P->Feet());FMove& G=Goers.Add(Name);G.To=Free(W?Metres(W->Feet())+FVector2D(.7,.5):At+(At-Stands()).GetSafeNormal()*14,8);G.Pace=W?260:165;G.bRun=W!=nullptr;
}
void ALakeErrand::Flame(const TCHAR* Name,float Candelas){if(FLakePerson* P=Who(Name)){if(P->Torch.IsValid()){Brand(Name,Candelas,true);return;}Glow(P->Feet()+FVector(0,0,200),Candelas,18,true);Torches.Add({Name,Lamps.Num()-1});}}
void ALakeErrand::Slips(const TCHAR* Why)
{
    ++Failed;UE_LOG(LogTemp,Display,TEXT("NIGHT slips in %s: %s, %d times"),*Parts[Stage]->Name,Why,Failed);const FString W=Why;Enter(Stage);Hint=W;HintLeft=5;
}
void ALakeErrand::Moves(float Dt)
{
    for(auto& G:Goers)if(FLakePerson* P=Who(*G.Key);P&&!G.Value.bThere&&P->Shown())G.Value.bThere=Walks(*P,G.Value.To,G.Value.Pace,Dt,G.Value.bRun);
    for(auto& B:Beats0)if(FLakePerson* P=Who(*B.Key);P&&P->Shown()){FRound& R=B.Value;if((R.Rest-=Dt)>0){P->Step(false);continue;}if(Walks(*P,R.Way[R.Next],R.Pace,Dt)){R.Next=(R.Next+1)%R.Way.Num();R.Rest=1.6f;}}
    for(const FFlame& F:Torches)if(const FLakePerson* P=Who(*F.Who);P&&Lamps.IsValidIndex(F.At)&&Flames.IsValidIndex(F.At)){const FVector At=P->Feet()+FRotator(0,P->Yaw(),0).RotateVector({24,22,206});Lamps[F.At]->SetWorldLocation(At);Flames[F.At]->SetWorldLocation(At-FVector(0,0,8));Lamps[F.At]->SetVisibility(P->Shown());Flames[F.At]->SetVisibility(P->Shown());}
    if(FLakePerson* P=Cradled.IsEmpty()?nullptr:Who(*Cradled))
    {
        P->Hide(false);P->Act(TEXT("Idle"));
        auto Pose=LakeStoryMotion::Cradle(*Me);
        Pose.AddToTranslation(FVector(0,0,-FMath::Min(Down,30.f)));
        LakeStoryMotion::Bear(*Me,*P,Pose,1.f);
        Me->Burden=.55f;
    }
    Crews();Beasts0(Dt);
    for(int32 I=0;I<Trails.Num();++I)if(FLakePerson* P=Who(*Trails[I]);P&&P->Shown())
    {
        const float Far=FVector::Dist2D(P->Feet(),Here);const bool bUp=P->Doing==TEXT("Walk")||P->Doing==TEXT("Run");
        if(Far>(bUp?230:330)+I*130)Walks(*P,Stands(),Far>800?420:FMath::Clamp(Me->GetVelocity().Size2D(),150.f,330.f),Dt,Far>800);else{P->Step(false);P->Face(Here,Dt);}
    }
}
bool ALakeErrand::Rows0(FLakeStep& S,const FHands& H,float Dt)
{
    if(!bBegun)
    {
        bBegun=true;Leg=0;SetBoat(Boat,S.A,S.B);Boat.bShipped=false;Embark(Boat,Bench);Beacon=FVector(Town(S.B),0);const FVector F=(Beacon-Boat.Hull.Pos).GetSafeNormal2D(),R(-F.Y,F.X,0);Post=Boat.Hull.Pos+F*FVector::Dist2D(Beacon,Boat.Hull.Pos)*.55f;if(!S.N)Glow(Beacon+FVector(0,0,150),26,48,false);
        if(S.bPatrol){SetBoat(Watch,Metres(Post-R*5600),Metres(Post+R*5600));Beam=1;Glow(Watch.Hull.Pos,42,26,false);Lit=Lamps.Last();Flare=Flames.Last();Lit->SetAttenuationRadius(2600);for(const TCHAR* N:{TEXT("watchman"),TEXT("oarsman")})Bring(N,N[0]=='w'?TEXT("Salter"):TEXT("Clerk"),TEXT("Soldier"),S.A,S.B,{TEXT("Sit")},1,true);}
        return false;
    }
    if(!S.Knot.IsEmpty()&&Leg==0&&Since>2.5f){Leg=1;Story->Begin(S.Knot,S.Names);bQuiet=false;}
    Rows(Boat,H.Pull,H.Turn,Dt);const float Far=FVector::Dist2D(Boat.Hull.Pos,Beacon)/100;if(Since<8)Prompt=TEXT("W   Pull     A D   Steer");else if(!S.N)Goal=FString::Printf(TEXT("%s   %.0f m"),*S.Goal,FMath::Max(0.f,Far-11));if(Since<=8||S.N)Goal=S.Goal;
    if(S.N){if(Far>19)return false;Prompt=TEXT("E   Go over the side");return H.bUse;}
    if(S.bPatrol)
    {
        const FVector F=(Beacon-Post).GetSafeNormal2D(),R(-F.Y,F.X,0),To=Post+R*Beam*5600;if(Steers(Watch,Metres(To),150,Dt)||FVector::Dist2D(Watch.Hull.Pos,To)<700)Beam=-Beam;
        Aboard(*Who(TEXT("watchman")),Watch,{250,0,30},0);Aboard(*Who(TEXT("oarsman")),Watch,{-150,0,26},0);const FVector Lamp0=Watch.Hull.At().TransformPosition(FVector(385,0,210));if(Lit.IsValid())Lit->SetWorldLocation(Lamp0);
        const float Near0=FVector::Dist2D(Watch.Hull.Pos,Boat.Hull.Pos)/100;if(Flare.IsValid()){Flare->SetWorldLocation(Lamp0);Flare->SetWorldScale3D(FVector(FMath::Clamp(Near0/14,1.f,6.f)));}
        const bool bLoud=H.Pull>.5f;Notice=FMath::Clamp(Notice+Dt*(Near0<(bLoud?33:19)?(bLoud?.42f:.2f):-.16f),0.f,1.f);Gauge=Notice;GaugeName=TEXT("Seen");if(Notice>=1){Slips(TEXT("They ran you down"));return false;}
    }
    if(Far>13)return false;
    Gauge=0;return S.Knot.IsEmpty()||!Story->Held.IsEmpty()||Rested(.6f);
}
void ALakeErrand::Crews()
{
    if(!Rival.bOut)return;
    static const FVector Ours0[]={{-215,0,24},{40,0,26},{150,0,26}};int32 K=0;
    for(const FLakeCast& C:Parts[Stage]->Men){FLakePerson& P=*Who(C.Name);const bool bTheirs=C.bSoldier||FString(C.Pose)==TEXT("Theirs");if(bTheirs)continue;Aboard(P,Boat,Ours0[FMath::Min(K,2)],K?180:0);++K;}
    K=0;for(const FLakeCast& C:Parts[Stage]->Men)if(FString(C.Pose)==TEXT("Theirs")){Aboard(*Who(C.Name),Rival,FVector(-95+110*K,0,26),0);++K;}
}
bool ALakeErrand::Races(FLakeStep& S,const FHands& H,float Dt)
{
    if(!bBegun)
    {
        bBegun=true;Leg=0;
        if(!Rival.bOut){SetBoat(Boat,S.A,S.B);Boat.bShipped=Rival.bShipped=false;Embark(Boat,Bench);const FVector F=(FVector(Town(S.B),0)-Boat.Hull.Pos).GetSafeNormal2D(),R(-F.Y,F.X,0);SetBoat(Rival,Metres(S.bRun?Boat.Hull.Pos+R*1500-F*3800:Boat.Hull.Pos+R*900+F*250),S.B);}
        Beacon=FVector(Town(S.B),0);Mark0=S.B;Glow(Beacon+FVector(0,0,150),26,48,false);return false;
    }
    if(!S.Knot.IsEmpty()&&Leg==0&&Since>2.5f){Leg=1;if(S.Knot==TEXT("go"))Story->Go();else Story->Begin(S.Knot,S.Names);bQuiet=false;}
    Rows(Boat,H.Pull,H.Turn,Dt,.62f);const float Far=FVector::Dist2D(Boat.Hull.Pos,Beacon)/100,Theirs=FVector::Dist2D(Rival.Hull.Pos,Beacon)/100;
    if(S.bRun)
    {
        const float Off=FVector::Dist2D(Boat.Hull.Pos,Rival.Hull.Pos)/100;Steers(Rival,Metres(Boat.Hull.Pos),S.Pace*FMath::GetMappedRangeValueClamped(FVector2f(14,60),FVector2f(.93f,1.35f),Off),Dt);Goal=FString::Printf(TEXT("%s   %.0f m"),*S.Goal,FMath::Max(0.f,Far-S.Reach));GaugeName=TEXT("They gain");Gauge=FMath::GetMappedRangeValueClamped(FVector2f(8,45),FVector2f(1,.02f),Off);if(Since<7)Prompt=TEXT("W   Pull     A D   Steer");
        if(Off<8){Gauge=0;Slips(TEXT("They have a hook on your boat"));return false;}
        if(Far>S.Reach||!(S.Knot.IsEmpty()||Leg))return false;Gauge=0;return true;
    }
    // They keep a race of it: a little slower in front, a little faster behind.
    const float Lead=Far-Theirs;Steers(Rival,Metres(Beacon+(Rival.Hull.Pos-Boat.Hull.Pos).GetSafeNormal2D()*600),S.Pace*FMath::Clamp(1-Lead*.012f,.78f,1.22f),Dt);bAhead=Far<Theirs;
    Goal=FString::Printf(TEXT("%s   %.0f m, %s"),*S.Goal,FMath::Max(0.f,Far-S.Reach),bAhead?TEXT("in front"):TEXT("behind"));if(Since<7)Prompt=TEXT("W   Pull     A D   Steer");
    return FMath::Min(Far,S.Reach>20?Far:Theirs+(Far<40?0:1e3f))<S.Reach&&(S.Knot.IsEmpty()||Leg);
}
bool ALakeErrand::Climbs(FLakeStep& S,const FHands& H,float Dt)
{
    const bool bDown=S.Secs*100<(bBegun?Beacon.Z:Here.Z);
    if(!bBegun)
    {
        Goal=S.Goal;if(Gap(S.A)>3)return false;Prompt=bDown?TEXT("E   Go down the rope"):TEXT("E   Climb");if(!H.bUse)return false;
        bBegun=true;Knelt=0;Notice=1;Borne=Leg=0;Beam=4.5f;Beacon=Here;Post=FVector(Town(S.B),S.Secs*100);FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);if(GetWorld()->LineTraceSingleByChannel(Hit,Post+FVector(0,0,150),Post-FVector(0,0,200),ECC_Pawn,Skip))Post.Z=Hit.ImpactPoint.Z;Post.Z+=88;Me->bSeated=true;Me->SetActorEnableCollision(false);Me->GetCharacterMovement()->SetMovementMode(MOVE_None);return false;
    }
    // Out over the edge first and then down, whichever way he goes.
    const FVector T=Beacon,F=Post;const float Whole=FMath::Abs(T.Z-F.Z);if(!Leg&&Knelt>Whole*.15f){Leg=1;if(!S.Knot.IsEmpty()){Story->Begin(S.Knot,{});bQuiet=false;}}Goal=S.Goal;Beam-=Dt;const bool bGust=Beam<0;if(Beam<-1.7f)Beam=3.2f+2.4f*FMath::Frac(++Borne*.618f);
    Prompt=bGust?TEXT("Right mouse   Hold on"):TEXT("W   Hand under hand");GaugeName=TEXT("Grip");
    if(bGust&&!H.bGuard){Notice-=Dt*.42f;Knelt+=bDown?55*Dt:-55*Dt;}else{Notice=FMath::Min(1.f,Notice+Dt*(bGust?.02f:.1f));if(!H.bGuard&&!bGust)Knelt+=Dt*78*FMath::Clamp(H.Pull,-1.f,1.f);}
    Knelt=FMath::Clamp(Knelt,0.f,Whole);Gauge=Notice;if(Notice<=0){Me->bSeated=false;Me->SetActorEnableCollision(true);Me->GetCharacterMovement()->SetMovementMode(MOVE_Walking);Gauge=0;Slips(TEXT("The rope runs through your hands"));return false;}
    const float K=Knelt/Whole,Low1=bDown?K:1-K;const FVector Top=bDown?T:F,Foot=bDown?F:T;const float Out=FMath::SmoothStep(0.f,.22f,Low1),Sway=(bGust?14:4)*FMath::Sin(In*2.1f)*FMath::Sin(PI*K);
    const FVector Side=FVector::CrossProduct((Foot-Top).GetSafeNormal2D(),FVector::UpVector);Me->SetActorLocation(FVector(FMath::Lerp(FVector2D(Top),FVector2D(Foot),Out),FMath::Lerp(Top.Z,Foot.Z,Low1))+Side*Sway);
    if(K<1)return false;
    Gauge=0;Notice=0;Me->bSeated=false;Me->SetActorEnableCollision(true);Me->GetCharacterMovement()->SetMovementMode(MOVE_Walking);Me->SetActorLocation(F+FVector(0,0,8));return true;
}
bool ALakeErrand::Runs(FLakeStep& S,const FHands& H,float Dt)
{
    FLakePerson* P=S.Who.IsEmpty()||S.What==FLakeStep::Carry||S.What==FLakeStep::Charge?nullptr:Who(*S.Who);
    if(!S.Who.IsEmpty()&&!P&&S.What!=FLakeStep::Carry&&S.What!=FLakeStep::Charge){UE_LOG(LogTemp,Error,TEXT("NIGHT nobody called %s in %s"),*S.Who,*Parts[Stage]->Name);return true;}
    switch(S.What)
    {
    case FLakeStep::Say:
        if(!bBegun)
        {
            if(P&&P->Shown()&&FVector::Dist2D(P->Feet(),Here)>S.Reach*100&&!bStill&&!Ship){Goal=S.Goal.IsEmpty()?FString::Printf(TEXT("Speak with %s"),*(S.Who.Left(1).ToUpper()+S.Who.Mid(1))):S.Goal;return false;}
            if(S.Knot.IsEmpty())return true;
            if(Since<(Step?.35f:1.1f))return false;
            S.N=Story->Lines; // Baseline for staging exchanges within this knot, including retries.
            bBegun=true;After=0;Goal.Reset();Story->Begin(S.Knot,S.Names);bQuiet=false;ShotAt=In+1.6f;return false;
        }
        return !Story->Held.IsEmpty()||Rested(.9f);
    case FLakeStep::Until:
        if(!bBegun){bBegun=true;After=0;Story->Go();bQuiet=false;return false;}
        return !Story->Held.IsEmpty()||Rested(.9f);
    case FLakeStep::Go:
        if(!bBegun){bBegun=true;Goal2=Free(S.A);}Goal=S.Goal;return Gap(Goal2)<S.Reach;
    case FLakeStep::Send:
        Trails.Remove(S.Who);Beats0.Remove(S.Who);{FMove& G=Goers.Add(S.Who);G.To=Free(S.A);G.Pace=S.Pace;G.bRun=S.bRun;}return true;
    case FLakeStep::Come:{const FMove* G=Goers.Find(S.Who);return !G||G->bThere||Since>60;}
    case FLakeStep::Beside:
        {
            if(!bBegun){bBegun=true;Goal2=Free(S.A);if(!S.Knot.IsEmpty()){if(S.Knot==TEXT("go"))Story->Go();else Story->Begin(S.Knot,{});bQuiet=false;ShotAt=In+3;}}
            Goal=S.Goal;const float Far=FVector::Dist2D(P->Feet(),Here);const bool bThere=FVector2D::Distance(Metres(P->Feet()),Goal2)<1.2f;
            // Whoever it is waits when he falls behind.
            if(Far>850){P->Step(false);P->Face(Here,Dt);}else if(!bThere)Walks(*P,Goal2,S.Pace,Dt);else{P->Step(false);P->Face(Here,Dt);}
            return bThere&&Far<620&&(S.Knot.IsEmpty()||bQuiet);
        }
    case FLakeStep::Chase:
        {
            Goal=S.Goal;if(!bBegun){bBegun=true;Leg=0;Knelt=0;Trails.Remove(S.Who);}
            const float Far=FVector::Dist2D(P->Feet(),Here);Knelt+=Dt;const float Tired=S.bPatrol?FMath::GetMappedRangeValueClamped(FVector2f(900,2600),FVector2f(1,.3f),Far):FMath::Clamp(1.12f-Knelt*.012f,.55f,1.f);
            if(Leg<S.Way.Num()){if(Walks(*P,Free(S.Way[Leg]),S.Pace*Tired,Dt,true))++Leg;}else P->Face(Here,Dt),P->Step(false);
            if(S.bPatrol){if(Far>1500)Knelt=0;const bool bThere=Leg>=S.Way.Num();return bThere&&Far<1300;}
            return Far<185&&Knelt>1.5f;
        }
    case FLakeStep::Hide:
        {
            if(!bBegun){bBegun=true;Goal2=Free(S.A);Notice=0;}
            Goal=S.Goal;if(Since<7)Prompt=TEXT("Right mouse   Keep low");bLow=H.bGuard;Down=FMath::FInterpTo(Down,bLow?82.f:0.f,Dt,7);Me->Burden=bLow?.45f:1;
            TArray<FLakePerson*> By;for(const FString& N:S.Names)if(FLakePerson* W=Who(*N))By.Add(W);const float Range=S.Reach*100*(Failed>2?.55f:Failed>1?.75f:1)*(bLow?.52f:1);
            if(Noticed(By,Range,48,Dt)){Gauge=0;Slips(TEXT("They have seen you"));return false;}
            if(Gap(Goal2)>1.9f)return false;Gauge=0;Notice=0;Me->Burden=1;Down=0;return true;
        }
    case FLakeStep::Flee:
        {
            if(!bBegun){bBegun=true;Goal2=Free(S.A);Knelt=0;Foes.Reset();}
            if(Foes.Num()){Goal=TEXT("Fight them off");if(!Brawl(H,Foes,Dt,nullptr,1))return false;Foes.Reset();Gauge=0;Disarm();Me->bSeated=false;Down=0;Knelt=-1e6;}
            Goal=S.Goal;if(Gap(Goal2)<2.6f)return true;
            for(const FString& N:S.Names)if(FLakePerson* W=Who(*N);W&&W->Shown()&&Knelt>-1e5)
            {
                Goers.Remove(N);Walks(*W,Stands(),S.Pace,Dt,true);if(FVector::Dist2D(W->Feet(),Here)<165&&(Knelt+=Dt)>.5f){for(const FString& F:S.Names)if(FVector::Dist2D(Who(*F)->Feet(),Here)<1500)Foes.Add(FLakeFoe(*F,2));ShotAt=In+2;break;}
            }
            return false;
        }
    case FLakeStep::Which:
        Goal=S.Goal;for(const FLakeWay& W:S.Ways)if(Gap(W.At)<3||Gap(Free(W.At))<1.6f){Prompt=FString::Printf(TEXT("E   %s"),W.Prompt);if(H.bUse){Next0=Find(W.Part);Erred.Add(FString(TEXT("way "))+W.Part);}return Next0>=0;}
        return false;
    case FLakeStep::Hold:
        if(!bBegun){bBegun=true;Meter=0;Goal2=Free(S.A);}Goal=S.Goal;
        if(Gap(Goal2)>2.6f&&Gap(S.A)>2.6f)
        {
            if(WaterJar.IsValid())Me->Pour(nullptr,0,Dt,0);
            Meter=0;return false;
        }
        Asks(H,*S.Other,S.Secs,Dt);
        if(WaterJar.IsValid()&&!Me->Pour(WaterJar.Get(),Meter,Dt,S.Other.Contains(TEXT("sheep"))?-1.f:1.f))
        {Meter=Bar=0;return false;}
        if(Meter<1)return false;
        Meter=0;Bar=-1;return true;
    case FLakeStep::Carry:
        {
            // Use the same component on the ground and in the arms. These
            // fields only live for this step, including across a second load.
            if(!bBegun)
            {
                bBegun=true;Borne=0;bBears=false;Goal2=Free(S.B);Back2=Free(S.A);Stock.Reset();
                for(int32 I=0;I<S.N;++I)
                    Stock.Add(Set(*S.Who,S.A+FVector2D(-.5+.55*(I%3),.5*(I/3)),S.A+FVector2D(1+I,2),0,false,.75f));
            }
            Goal=S.N>1?FString::Printf(TEXT("%s: %d of %d"),*S.Goal,Borne,S.N):S.Goal;
            if(!Stock.IsValidIndex(Borne)||!Stock[Borne].IsValid())return false;
            UStaticMeshComponent* Parcel=Stock[Borne].Get();
            if(!bBears)
            {
                if(FMath::Min(Gap(Back2),Gap(S.A))>=2.5f)return false;
                Prompt=TEXT("E   Pick it up");
                if(!H.bUse)return false;
                bBears=true;Leg=0;Knelt=0;Me->Burden=S.Pace;
                LakeHear(this,TEXT("Take"),Parcel->GetComponentLocation(),.7f);
            }
            const bool Basket=S.Who.StartsWith(TEXT("Basket"));
            const float HalfWidth=Basket?16.5f:S.Who==TEXT("Sheaf")?13.f:19.f;
            const FTransform Hold=FTransform(FRotator(0,Basket?0.:12.,0),FVector(43,0,Basket?-2.:9.),FVector(.75))*LakeStoryMotion::Frame(*Me);
            const FVector2D Landing=S.B+FVector2D(-.5+.55*(Borne%3),.5*(Borne/3));
            if(Leg==0&&Knelt>.76f&&FMath::Min(Gap(Goal2),Gap(S.B))<=2.4f)
            {
                Prompt=TEXT("E   Set it down");
                if(H.bUse){Leg=1;Knelt=0;Prompt.Reset();}
            }
            Knelt+=Dt;
            // Incremental interpolation from the previous transform tracks
            // movement during transfer, then follows the torso exactly.
            const float A=LakeStoryMotion::Ease((Knelt-.09f)/.67f);
            const float Prev=LakeStoryMotion::Ease((Knelt-Dt-.09f)/.67f);
            FTransform At=Parcel->GetComponentTransform();
            const FTransform End=Leg?FTransform(FRotator(0,YawTo(Landing,S.B+FVector2D(2,Borne)),0),Spot(Landing),FVector(.75)):Hold;
            if(A>=.9999f)At=End;
            else
            {
                At.AddToTranslation(FVector(0,0,-48.*Prev*(1.-Prev)));
                At.BlendWith(End,(A-Prev)/(1.f-Prev));
                At.AddToTranslation(FVector(0,0,48.*A*(1.-A)));
            }
            Parcel->SetWorldTransform(At);
            const float Grip=Leg?1.f-LakeStoryMotion::Ease((Knelt-.23f)/.51f):LakeStoryMotion::Ease(Knelt/.42f);
            LakeStoryMotion::Support(*Me,At.GetLocation()+FVector(0,0,Basket?13.:0.),HalfWidth,Grip);
            if(!Leg||Knelt<.76f)return false;
            LakeHear(this,TEXT("Take"),At.GetLocation(),.43f);
            bBears=false;Me->Burden=1;
            UE_LOG(LogTemp,Display,TEXT("NIGHT delivered %s %d of %d"),*S.Who,Borne+1,S.N);
            return ++Borne>=S.N;
        }
    case FLakeStep::Fight:
        {
            if(!bBegun)
            {
                bBegun=true;Foes.Reset();Mates.Reset();ShotAt=In+3;for(const FString& N:S.Names){FString A=N,B;int32 Might=3;if(N.Split(TEXT(","),&A,&B))Might=FCString::Atoi(*B);Goers.Remove(A);Beats0.Remove(A);Trails.Remove(A);Foes.Add(FLakeFoe(*A,Might));if(S.bRun)Foes.Last().Runs=Free(Metres(Who(*A)->Feet())+(Metres(Who(*A)->Feet())-Stands()).GetSafeNormal()*16,10);}
                TArray<FString> F;S.Other.ParseIntoArray(F,TEXT(";"));for(const FString& N:F){Goers.Remove(N);Trails.Remove(N);Mates.Add(FLakeFoe(*N,5));}
            }
            Goal=S.Goal;if(!Brawl(H,Foes,Dt,Mates.Num()?&Mates:nullptr,1))return false;
            Gauge=0;Disarm();Me->bSeated=false;Down=0;return true;
        }
    case FLakeStep::Row:return Rows0(S,H,Dt);
    case FLakeStep::Race:return Races(S,H,Dt);
    case FLakeStep::Climb:return Climbs(S,H,Dt);
    case FLakeStep::Charge:return Charges(S,H,Dt);
    case FLakeStep::Sling:return Slings(S,H,Dt);
    case FLakeStep::Wrestle:return Wrestles(S,H,Dt);
    case FLakeStep::Dive:return Dives(S,H,Dt);
    case FLakeStep::Knack:
        {
            if(!bBegun){bBegun=true;Borne=Leg=0;Knelt=0;Goal2=Free(S.A);}
            Goal=S.N>1?FString::Printf(TEXT("%s: %d of %d"),*S.Goal,Borne,S.N):S.Goal;if(Gap(Goal2)>2.8f&&Gap(S.A)>2.8f){Bar=-1;return false;}
            // Whoever Shaphat has taught has an easier time with a lock.
            const float Edge=.12f+.64f*FMath::Frac((Borne+1)*.618f+Leg*.29f),Wide=S.Pace*(S.Other.Contains(TEXT("pin"))&&Story->Past.Contains(TEXT("Thick as Thieves"))?1.35f:1);
            Knelt=FMath::Fmod(Knelt+Dt*S.Secs*(1+.07f*Borne),2.f);Bar=Knelt<1?Knelt:2-Knelt;BarLow=Edge;BarHigh=Edge+Wide;Prompt=S.Other;if(!H.bUse)return false;
            const bool bHit=Bar>=Edge-.02f&&Bar<=Edge+Wide+.02f;Bar=-1;BarLow=BarHigh=0;LakeHear(this,!bHit?TEXT("Clack"):S.Other.Contains(TEXT("pin"))?TEXT("Latch"):TEXT("Take"),FVector::ZeroVector,.8f);if(bHit)return ++Borne>=S.N;
            if(++Leg<S.Reach)return false;
            UE_LOG(LogTemp,Display,TEXT("NIGHT the hand slips, with %d of %d"),Borne,S.N);Erred.Add(Parts[Stage]->Name);if(S.Names[0].Len()){Next0=Find(S.Names[0]);return true;}
            Borne=Leg=0;Tell1(TEXT("It slips, and you begin again"));return false;
        }
    case FLakeStep::Seek:
        {
            if(!bBegun){bBegun=true;Found=0;Borne=0;}
            if(Borne){if(!Rested(.6f))return false;Borne=0;}
            Goal=S.Goal;int32 Best=-1;float Close=2.5f;for(int32 I=0;I<S.Ways.Num();++I)if(const float D=FMath::Min(Gap(S.Ways[I].At),Gap(Free(S.Ways[I].At))+.6f);!(Found&1u<<I)&&D<Close){Close=D;Best=I;}
            if(Best<0)return false;
            Prompt=FString::Printf(TEXT("E   %s"),S.Ways[Best].Prompt);if(!H.bUse)return false;if(!*S.Ways[Best].Part)return true;
            Found|=1u<<Best;Borne=1;After=0;Story->Begin(S.Ways[Best].Part,{});bQuiet=false;UE_LOG(LogTemp,Display,TEXT("NIGHT he finds %s"),S.Ways[Best].Part);return false;
        }
    case FLakeStep::Wade:
        {
            if(!bBegun){bBegun=true;Goal2=Free(S.A);Notice=1;Beam=3;Borne=0;}
            Goal=S.Goal;Beam-=Dt;const bool bSurge=Beam<0;if(Beam<-1.9f)Beam=2.4f+2*FMath::Frac(++Borne*.618f);Prompt=bSurge?TEXT("Right mouse   Stand firm"):TEXT("W   Feel your way");GaugeName=TEXT("Footing");
            Me->Burden=H.bGuard?0:.42f;Down=FMath::FInterpTo(Down,H.bGuard?16.f:0.f,Dt,6);const float Going=Me->GetVelocity().Size2D();
            Notice=FMath::Min(1.f,Notice+Dt*(bSurge?(H.bGuard?.03f:Going>30?-.62f:-.3f):.09f));Gauge=FMath::Max(Notice,.01f);if(Notice<=0){Gauge=0;Slips(TEXT("The water takes your legs"));return false;}
            if(Gap(Goal2)>1.9f)return false;Gauge=0;Notice=0;Down=0;Me->Burden=1;return true;
        }
    case FLakeStep::Do:S.Then();return true;
    case FLakeStep::If:if(S.Is())Next0=Find(S.Other);return true;
    case FLakeStep::To:Next0=Find(S.Other);return true;
    case FLakeStep::Wait:return Since>S.Secs;
    case FLakeStep::End:{const FString W=S.Goal.IsEmpty()?FString(Title()):S.Goal;static FString Kept;Kept=W;Ends(S.Secs>=0?S.Secs:Parts[Stage]->Hour+.5f,*Kept);return false;}
    }
    return true;
}
void ALakeErrand::Play(const FHands& H,float Dt)
{
    FLakePart& P=*Parts[Stage];Moves(Dt);if(P.Meanwhile)P.Meanwhile(Dt);
    // Between one leg and the next the boats go on.
    if(Rival.bOut&&Step<P.Steps.Num()&&P.Steps[Step].What!=FLakeStep::Race){Rows(Boat,H.Pull,H.Turn,Dt,.62f);Steers(Rival,Mark0,240,Dt);}
    // Whoever he talks with looks at him, and at the others when they speak.
    if(!Story->Words.IsEmpty()||Story->Choices.Num())for(auto& M0:People)if(M0.Value.Shown()&&M0.Value.Doing==TEXT("Idle")&&FVector::Dist2D(M0.Value.Feet(),Here)<650&&!Goers.Contains(M0.Key)&&!Beats0.Contains(M0.Key))
    {
        const FLakePerson* Q=Story->Speaker==M0.Key?nullptr:Who(*Story->Speaker);
        if(bBegun&&P.Steps.IsValidIndex(Step)&&P.Steps[Step].What==FLakeStep::Say)
        {
            const FLakeStep& Cue=P.Steps[Step];
            const int32 Line=Story->Lines-Cue.N;
            // They argue with one another, then both turn to the fisherman for
            // a ruling. After the water is shared they discuss the lame goat.
            if((Cue.Knot==TEXT("hp_turn")&&Line<=2)||(Cue.Knot==TEXT("hp_turn_after")&&Line>=4))
                Q=Who(M0.Key==TEXT("shepherd")?TEXT("goatherd"):TEXT("shepherd"));
            else if(Cue.Knot==TEXT("hp_turn")&&(Line==3||Story->Choices.Num()))Q=nullptr;
        }
        M0.Value.Face(Q&&Q->Shown()?Q->Feet():Here,Dt);
    }
    // Several short steps can pass in one frame.
    for(int32 Go=0;Go<12&&Step<P.Steps.Num();++Go)
    {
        Since+=Go?0:Dt;const int32 Was0=Stage;if(!Runs(P.Steps[Step],H,Dt))return;
        if(bEnds||!bSet||Stage!=Was0)return;
        ++Step;Since=0;bBegun=false;Goal.Reset();Primes();if(Next0>=0){const int32 N=Next0;Next0=-1;Enter(N);return;}
    }
    if(Step>=P.Steps.Num()&&!bEnds){if(Stage+1<Parts.Num())Enter(Stage+1);else Ends(P.Hour+.5f);}
}
FString ALakeErrand::Outcome() const
{
    FString W=bRefused?TEXT("said no"):TEXT("done");for(FString V:Marks){const bool bFlag=V.RemoveFromEnd(TEXT("?")),bCount=V.RemoveFromEnd(TEXT("#"));const FString T=bFlag?LexToString(int32(Story->Is(*V))):bCount?LexToString(Story->Number(*V)):Story->Text(*V);W+=FString::Printf(TEXT(", %s %s"),*V,T.IsEmpty()?TEXT("none"):*T);}
    return W+FString::Printf(TEXT(", slips %d, purse %d"),Failed,Story->Number(TEXT("purse")));
}

// ---- the test's own player ----
void ALakeErrand::Plays(FHands& H,float Dt)
{
    FLakePart& P=*Parts[Stage];if(Step>=P.Steps.Num())return;const FLakeStep& S=P.Steps[Step];const FLakePerson* W=S.Who.IsEmpty()||S.What==FLakeStep::Carry||S.What==FLakeStep::Charge?nullptr:Who(*S.Who);
    const auto To=[&](const FLakePerson* Q,float Off){const FVector D=(Here-Q->Feet()).GetSafeNormal2D();Drive(Free(Metres(Q->Feet()+D*Off)));};
    switch(S.What)
    {
    case FLakeStep::Say:if(!bBegun&&W&&FVector::Dist2D(W->Feet(),Here)>S.Reach*100-40&&!bStill&&!Ship)To(W,190);else Eyes(*S.Who);break;
    case FLakeStep::Until:case FLakeStep::Wait:case FLakeStep::Come:Eyes(*S.Who);break;
    case FLakeStep::Go:Drive(Goal2.IsZero()?S.A:Goal2);break;
    case FLakeStep::Beside:if(W){if(FVector::Dist2D(W->Feet(),Here)>330)To(W,210);else Gaze=W->Feet()+FVector(0,0,140);}break;
    case FLakeStep::Chase:if(W)Drive(Free(Metres(W->Feet())));break;
    case FLakeStep::Hide:
        {
            bool bWary=false;for(const FString& N:S.Names)if(const FLakePerson* Q=Who(*N)){const float D=FVector::Dist2D(Q->Feet(),Here);if(D<S.Reach*125&&D>260&&FMath::Abs(FMath::FindDeltaAngleDegrees(Q->Yaw(),(Here-Q->Feet()).Rotation().Yaw))<62){bWary=true;Gaze=Q->Feet()+FVector(0,0,130);}}
            // He keeps low while one of them looks his way, but does not wait for ever.
            H.bGuard=bWary;if(Failed&&Since<FMath::Fmod(Failed*3.7f,19.f))break;if(!bWary||Since>45)Drive(Goal2);
        }
        break;
    case FLakeStep::Flee:if(Foes.Num())Boxes(H,Foes);else Drive(Goal2);break;
    case FLakeStep::Which:
        {
            static const FString Way0=Plan(TEXT("LakeWay="),TEXT(""));int32 I=S.Ways.IndexOfByPredicate([&](const FLakeWay& W){return Way0==W.Part;});if(I<0)I=0;if(Erred.Contains(FString(TEXT("way "))+S.Ways[I].Part))I=(I+1)%S.Ways.Num();const FVector2D At=Free(S.Ways[I].At);if(Gap(At)>1.1f)Drive(At);H.bUse=Beats()&&Gap(At)<1.5f;
        }
        break;
    case FLakeStep::Hold:if(Gap(Goal2)>1.7f&&Gap(S.A)>1.7f){Drive(Goal2);break;}Gaze=Spot(S.A)+FVector(0,0,45);H.bHold=true;break;
    case FLakeStep::Carry:{const FVector2D At=bBears?Goal2:Back2;if(Gap(At)>1.2f)Drive(At);H.bUse=Beats();}break;
    case FLakeStep::Fight:if(Foes.Num())Boxes(H,Foes);break;
    case FLakeStep::Knack:if(Gap(Goal2)>1.9f&&Gap(S.A)>1.9f){Drive(Goal2.IsZero()?S.A:Goal2);break;}Gaze=Spot(S.A)+FVector(0,0,70);H.bUse=Since>.9f&&(Flag(TEXT("LakeClumsy"))&&!Erred.Contains(Parts[Stage]->Name)&&Leg<9?Beats():FMath::Abs(Bar-(BarLow+BarHigh)/2)<.045f);break;
    case FLakeStep::Seek:
        {
            int32 I=0;while(I<S.Ways.Num()-1&&(Found&1u<<I||(*S.Ways[I].Part&&Flag(TEXT("LakeRush")))))++I;const FVector2D At=Free(S.Ways[I].At);if(!bQuiet&&Borne){Eyes(TEXT(""));break;}if(Gap(At)>1.1f)Drive(At);H.bUse=Beats()&&Gap(At)<1.5f;
        }
        break;
    case FLakeStep::Climb:if(!bBegun){if(Gap(S.A)>1.4f)Drive(S.A);H.bUse=Beats();}else{H.bGuard=Beam<.12f;H.Pull=1;Gaze=Here+FVector(Town(S.A)-Town(S.B),0).GetSafeNormal()*(S.Secs*100<Beacon.Z?200:-200)+FVector(0,0,-60);}break;
    case FLakeStep::Wade:H.bGuard=Beam<.15f;if(!H.bGuard)Drive(Goal2);break;
    case FLakeStep::Charge:if(const FLakeCreature* C=Herd.Find(S.Who)){Gaze=Spot(C->At)+FVector(0,0,60);H.bStrike=Leg==2&&Gap(C->At)<3.7f&&!(Flag(TEXT("LakeClumsy"))&&Failed<1);}break;
    case FLakeStep::Sling:
        {
            FVector At0=FVector::ZeroVector;float Close=2600;for(int32 I=0;I<Stock.Num();++I)if(Stock[I].IsValid()&&Stock[I]->IsVisible()){At0=Stock[I]->GetComponentLocation()+FVector(0,0,18);break;}
            for(const FString& N:S.Names)if(const FLakeCreature* C=Herd.Find(N);C&&!C->bGone&&!C->bDead&&C->Phase<9){const float D=Gap(C->At)*100-(C->Phase==2?900:C->Phase==1?500:0);if(D<Close){Close=D;const float T=Gap(C->At)*100/3400;At0=Spot(C->At)+FVector(0,0,34)+FRotator(0,C->Yaw,0).Vector()*C->Horse.Pace*T;}}
            if(At0.IsZero())break;
            const FVector Eye0=Me->GetEye()->GetComponentLocation();const float T=FVector::Distance(At0,Eye0)/3400;Gaze=At0+FVector(0,0,.5f*420*T*T-FVector::Distance(At0,Eye0)*.007f);const FRotator Off=((Gaze-Eye0).Rotation()-Me->GetControlRotation()).GetNormalized();
            H.bStrike=Knelt<0?Beats():Knelt>.3f&&FMath::Abs(Bar-.53f)<.09f&&FMath::Abs(Off.Yaw)<1.6f&&FMath::Abs(Off.Pitch)<1.6f;
        }
        break;
    case FLakeStep::Wrestle:if(!bBegun){Drive(S.A);break;}Eyes(*S.Who);if(!Flag(TEXT("LakeClumsy"))){H.bGuard=Beam<.12f&&Meter<.97f;H.Pull=H.bGuard?0:1;H.bUse=Meter>=.97f&&Beats();}break;
    case FLakeStep::Dive:
        {
            int32 I=0;while(I<S.Ways.Num()&&Found&1u<<I)++I;const FVector Eye0=Beacon;const bool bUp=I>=S.Ways.Num()||(Notice<.25f&&Eye0.Z<4);const FVector At0=bUp?FVector(FVector2D(Boat.Hull.Pos)+FVector2D(Eye0-Boat.Hull.Pos).GetSafeNormal()*260,60):Spot(S.Ways[I].At)+FVector(0,0,45);
            Gaze=At0;H.Pull=FVector::Distance(At0,Eye0)>(bUp?60:120)?1:0;if(Notice<.9f&&Eye0.Z>4&&!bUp)H.Pull=0;H.bUse=Beats();
        }
        break;
    case FLakeStep::Race:{const float Off0=FMath::FindDeltaAngleDegrees(Boat.Hull.Head,(Beacon-Boat.Hull.Pos).Rotation().Yaw);H.Turn=FMath::Abs(Off0)>5?FMath::Sign(Off0):0;H.Pull=Flag(TEXT("LakeSlow"))?.55f:FMath::Abs(Off0)<100?1:.4f;Gaze=Boat.Hull.Pos+Boat.Hull.Way()*1500+FVector(0,0,90);}break;
    case FLakeStep::Row:
        {
            const float Off0=FMath::FindDeltaAngleDegrees(Boat.Hull.Head,(Beacon-Boat.Hull.Pos).Rotation().Yaw);H.Turn=FMath::Abs(Off0)>5?FMath::Sign(Off0):0;H.Pull=FMath::Abs(Off0)<100?1:.4f;H.bUse=S.N&&Beats();Gaze=Boat.Hull.Pos+Boat.Hull.Way()*1500+FVector(0,0,90);
            if(S.bPatrol){const FVector F=(Beacon-Post).GetSafeNormal2D(),R(-F.Y,F.X,0);const float Along=(Boat.Hull.Pos-Post)|F,Theirs=(Watch.Hull.Pos-Post)|R,Ours0=(Boat.Hull.Pos-Post)|R;const bool bComing=(Ours0-Theirs)*Beam>-800;if(Along<-3300&&Along>-5200&&!(!bComing&&FMath::Abs(Ours0-Theirs)>1500)&&FMath::Abs(Ours0-Theirs)<5000)H.Pull=0;}
        }
        break;
    default:break;
    }
}
