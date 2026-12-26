#include "LakeScene.h"
#include "LakeSound.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

void ALakeScene::MakeBoat(FLakeBoat& B,const TCHAR* Name,float Size,bool bOars)
{
    if(B.Hull.Root.IsValid())return;
    if(!Swell)MakeWater();
    USceneComponent* R=NewObject<USceneComponent>(this);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(RootComponent);R->RegisterComponent();B.Hull.Root=R;B.Hull.Size=Size;Piece(Name,R,FTransform::Identity);
    if(bOars)for(int32 I=0;I<2;++I)B.Oars[I]=Piece(TEXT("Oar"),R,FTransform::Identity);
    Fleet.Add(&B);R->SetVisibility(false,true);
}
void ALakeScene::SetBoat(FLakeBoat& B,FVector2D At,FVector2D Faces)
{
    B.Hull.Pos=FVector(Town(At),0);B.Hull.Head=YawTo(At,Faces);B.Hull.Speed=B.Hull.Spin=0;B.Stroke=B.Power=0;B.bOut=true;B.Hull.Root->SetVisibility(true,true);Float(B.Hull,1);
}
void ALakeScene::Embark(FLakeBoat& B,const FVector& Bench)
{
    Ship=&B;Seat=Bench;Me->bSeated=true;Me->SetActorEnableCollision(false);Me->GetCharacterMovement()->SetMovementMode(MOVE_None);Head0=B.Hull.Head;Me->SetActorLocation(B.Hull.At().TransformPosition(Seat));
    if(AController* C=Me->GetController())C->SetControlRotation(FRotator(-4,B.Hull.Head,0));
}
void ALakeScene::Disembark()
{
    if(!Ship)return;
    Ship=nullptr;Me->bSeated=false;Me->SetActorEnableCollision(true);Me->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
void ALakeScene::Rows(FLakeBoat& B,float Pull,float Turn,float Dt,float Heavy)
{
    FLakeHull& S=B.Hull;S.Speed+=(Pull*126/Heavy-S.Speed*(Pull?.42f:.22f))*Dt;S.Spin=FMath::FInterpTo(S.Spin,Turn*26/FMath::Sqrt(Heavy),Dt,2.3f);S.Head+=S.Spin*Dt;
    FVector To=S.Pos+S.Way()*S.Speed*Dt;
    if(&B==Ship)
    {
        const FVector Bow=To+S.Way()*(S.Speed>=0?430:-430)*S.Size;FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);
        if(GetWorld()->LineTraceSingleByChannel(Hit,Bow+FVector(0,0,220),Bow-FVector(0,0,900),ECC_Pawn,Skip)&&Hit.ImpactPoint.Z>-32){S.Speed*=-.25f;To=S.Pos;}
        // Boats do not pass through each other.
        for(const FLakeBoat* O:Fleet)if(O!=&B&&O->bOut)
        {
            FVector Q=FRotator(0,O->Hull.Head,0).UnrotateVector(To-O->Hull.Pos);const float Wide=(O->Hull.Size<1?150:207);
            if(FMath::Abs(Q.X)<640*O->Hull.Size&&FMath::Abs(Q.Y)<Wide){Q.Y=Q.Y>=0?Wide:-Wide;const FVector Out=O->Hull.Pos+FRotator(0,O->Hull.Head,0).RotateVector(Q);To=FMath::Lerp(To,FVector(Out.X,Out.Y,To.Z),FMath::Min(1.f,5*Dt));S.Speed*=FMath::Exp(-1.5f*Dt);}
        }
    }
    S.Pos=To;B.Power=FMath::Clamp(FMath::Abs(Pull)+FMath::Abs(Turn)*.5f,0.f,1.f);{const int32 Was0=FMath::FloorToInt(B.Stroke/(2*PI));B.Stroke+=Dt*(Pull<0?-3.1f:3.1f)*B.Power;if(FMath::FloorToInt(B.Stroke/(2*PI))!=Was0)LakeHear(this,TEXT("Oar"),S.Pos,.9f);}
}
bool ALakeScene::Steers(FLakeBoat& B,FVector2D To,float Pace,float Dt)
{
    const FVector Want3(Town(To),0);const FVector D=Want3-B.Hull.Pos;const float Far=D.Size2D(),Off=FMath::FindDeltaAngleDegrees(B.Hull.Head,D.Rotation().Yaw);const bool bThere=Far<500;
    B.Hull.Spin=FMath::FInterpTo(B.Hull.Spin,bThere?0:FMath::Clamp(Off*.7f,-22.f,22.f),Dt,1.8f);B.Hull.Head+=B.Hull.Spin*Dt;
    B.Hull.Speed=FMath::FInterpTo(B.Hull.Speed,bThere?0:Pace*(FMath::Abs(Off)>70?.35f:1),Dt,.8f);B.Hull.Pos+=B.Hull.Way()*B.Hull.Speed*Dt;
    B.Power=FMath::Clamp(B.Hull.Speed/90,0.f,1.f);{const int32 Was0=FMath::FloorToInt(B.Stroke/(2*PI));B.Stroke+=Dt*2.7f*B.Power;if(FMath::FloorToInt(B.Stroke/(2*PI))!=Was0)LakeHear(this,TEXT("Oar"),B.Hull.Pos,.7f);}return bThere;
}
void ALakeScene::Aboard(FLakePerson& P,const FLakeBoat& B,const FVector& At,float Yaw,bool bSits)
{
    const FQuat Lean=FRotator(B.Hull.Pitch,B.Hull.Head,B.Hull.Roll).Quaternion()*FRotator(0,B.Hull.Head,0).Quaternion().Inverse();
    P.Hide(false);if(bSits)P.Act(TEXT("Sit"));P.Stand(B.Hull.At().TransformPosition(At-FVector(0,0,bSits?43:0)),B.Hull.Head+Yaw,Lean);
}
void ALakeScene::Sails(float Dt)
{
    if(!Swell)return;
    // The one he is in comes first, for the water keeps out of three boats at most.
    TArray<const FLakeHull*> On;if(Ship)On.Add(&Ship->Hull);
    for(FLakeBoat* B:Fleet)if(B->bOut)
    {
        Float(B->Hull,Dt);if(B!=Ship&&On.Num()<3)On.Add(&B->Hull);
        for(int32 I=0;I<2;++I)if(B->Oars[I].IsValid()){if(B->bShipped)B->Oars[I]->SetRelativeLocationAndRotation(FVector(10,(I?1:-1)*38,42),FRotator(0,2,0));else Oar(B->Oars[I].Get(),B->Hull,I?1:-1,B->Power,B->Stroke);}
    }
    if(On.Num())Water(On,true);else{static FLakeHull None;None.Pos=FVector(-1e6,-1e6,0);Water({&None},false);}
    if(!Ship)return;
    const FLakeHull& S=Ship->Hull;const float Turned=FMath::FindDeltaAngleDegrees(Head0,S.Head);Head0=S.Head;Me->SetActorLocation(S.At().TransformPosition(Seat));
    if(AController* C=Me->GetController()){FRotator R=C->GetControlRotation();R.Yaw+=Turned;const float A=FMath::DegreesToRadians(R.Yaw-S.Head);R.Roll=.45f*(S.Roll*FMath::Cos(A)-S.Pitch*FMath::Sin(A));C->SetControlRotation(R);}
}
bool ALakeScene::AtRail(const FHands& H,FLakeFoe& G,float Dt)
{
    // One man in the other boat, across the rail from him. They swing in turn, and neither can step back.
    FLakePerson& P=*Who(*G.Name);const FVector Mine=Me->GetActorLocation(),Theirs=P.Feet();
    if(Floored>0&&(Floored-=Dt)<=0)Down=0;
    Strength=FMath::Min(1.f,Strength+.03f*Dt);GaugeName=TEXT("Strength");Gauge=FMath::Max(Strength,.01f);
    float Far=0;bool bFacing=false;const bool bStrikes=Strikes(Floored>0?FHands():H,Theirs,Far,bFacing,Dt)&&Floored<=0;Prompt=TEXT("Left mouse   Strike     Hold right mouse   Guard");
    G.Beat-=Dt;
    if(G.Phase==1){P.Act(TEXT("Idle"));if(G.Beat<=0&&Floored<=0){G.Phase=2;G.Beat=.52f;P.Act(TEXT("Punch"),false);}}
    else if(G.Phase==2)
    {
        if(G.Beat<=0)
        {
            G.Phase=3;G.Beat=1.2f;
            if(H.bGuard&&bFacing){G.Beat=1.8f;Hint=TEXT("Now, while he is open");HintLeft=1.4f;}
            else{++Blows0;Strength-=.27f;Dark=.7f;UE_LOG(LogTemp,Display,TEXT("NIGHT the player is struck, %.2f left"),Strength);}
        }
    }
    else if(G.Beat<=0){G.Phase=1;G.Beat=FMath::FRandRange(.5f,1.1f);P.Act(TEXT("Idle"));}
    if(bStrikes&&bFacing&&Far<330)
    {
        if(G.Phase==3){--G.His;++Landed;G.Phase=1;G.Beat=.8f;P.Act(TEXT("Idle"));P.Act(TEXT("Hit"),false);}
        else{Hint=Parries;HintLeft=1.2f;}
    }
    if(Strength<=0){++Downs;Strength=.75f;Floored=2.6f;Down=60;Dark=.95f;Hint=TEXT("You are down in the bottom of the boat. Get up");HintLeft=2.6f;G.Phase=1;G.Beat=3.2f;}
    Bar=float(FMath::Max(0,G.His))/G.Whole;BarLow=BarHigh=0;if(G.His<=0){G.bOut=true;Gauge=0;Bar=-1;UE_LOG(LogTemp,Display,TEXT("NIGHT %s is beaten after %.0f s"),*G.Name,In);}
    return G.bOut;
}
