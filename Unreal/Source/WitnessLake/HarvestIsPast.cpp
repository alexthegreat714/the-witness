#include "HarvestIsPast.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Morning,Shed,Parting};
    // In town metres: the family's table and bed, and the ground behind the salting shed.
    const FVector2D TableAt(-25.9,14.9),HanBed(-27.45,16.04),Behind(-38.6,-.6),From(-33.8,.3);
    struct FHarvestPose final : FLakeIdleProxy
    {
        explicit FHarvestPose(UAnimInstance* Instance):FLakeIdleProxy(Instance){}
        float Breath=0,Effort=0;
        bool bResting=false;
        virtual void PreUpdate(UAnimInstance* Instance,float Dt) override
        {
            FLakeIdleProxy::PreUpdate(Instance,Dt);
            const auto* State=CastChecked<UHarvestPose>(Instance);
            Breath=State->Breath;Effort=State->Effort;bResting=State->bResting;
            if(bResting)Time=0;
        }
        virtual bool Evaluate(FPoseContext& Output) override
        {
            if(!bResting)
            {
                Lean-=.25f*Effort;
                const bool Ok=FLakeIdleProxy::Evaluate(Output);
                Lean+=.25f*Effort;
                return Ok;
            }
            if(!Clip){Output.ResetToRefPose();return true;}
            FAnimationPoseData Data(Output);
            Clip->GetAnimationPose(Data,FAnimExtractContext(0.,false));
            FCompactPose& P=Output.Pose;
            const auto Joint=[&](FName N)
            {
                const FBoneContainer& B=P.GetBoneContainer();
                const int K=B.GetPoseBoneIndexForBoneName(N);
                return K<0?FCompactPoseBoneIndex(INDEX_NONE):B.MakeCompactPoseIndex(FMeshPoseBoneIndex(K));
            };
            const auto Turn=[&](FCompactPoseBoneIndex J,const FQuat& Delta)
            {
                if(!P.IsValidIndex(J))return;
                FQuat Parent=FQuat::Identity;
                for(auto K=P.GetParentBoneIndex(J);P.IsValidIndex(K);K=P.GetParentBoneIndex(K))
                    Parent=P[K].GetRotation()*Parent;
                P[J].SetRotation((Parent.Inverse()*Delta*Parent*P[J].GetRotation()).GetNormalized());
            };
            // In the reclining frame +Y is up from the mat, +Z toward
            // the pillow. Keep his hips planted as he tries to look over.
            const FVector X(1,0,0),Z(0,0,1);
            Turn(Joint(TEXT("spine_02")),FQuat(X,-.015*Breath-.12*Effort));
            Turn(Joint(TEXT("spine_04")),FQuat(X,-.10*Effort));
            Turn(Joint(TEXT("neck_01")),FQuat(Z,.23+.14*Effort)*FQuat(X,-.14-.17*Effort));
            const auto Aim=[&](FName Bone,FName End,const FVector& Axis)
            {
                const auto A=Joint(Bone),B=Joint(End);
                if(!P.IsValidIndex(A)||!P.IsValidIndex(B))return;
                FCSPose<FCompactPose> C;C.InitPose(P);
                const FVector Direction=C.GetComponentSpaceTransform(B).GetLocation()-C.GetComponentSpaceTransform(A).GetLocation();
                if(!Direction.IsNearlyZero())Turn(A,FQuat::FindBetweenNormals(Direction.GetSafeNormal(),Axis.GetSafeNormal()));
            };
            for(int I=0;I<2;++I)
            {
                const double Out=I?-1.:1.;
                Aim(I?TEXT("thigh_r"):TEXT("thigh_l"),I?TEXT("calf_r"):TEXT("calf_l"),FVector(Out*.09,I?.031:.15,-1));
                Aim(I?TEXT("calf_r"):TEXT("calf_l"),I?TEXT("foot_r"):TEXT("foot_l"),FVector(Out*.04,I?-.10:-.25,-1));
                Aim(I?TEXT("foot_r"):TEXT("foot_l"),I?TEXT("ball_r"):TEXT("ball_l"),FVector(Out*.46,.82,-.64));
                Aim(I?TEXT("upperarm_r"):TEXT("upperarm_l"),I?TEXT("lowerarm_r"):TEXT("lowerarm_l"),FVector(Out*.34,-.07-.10*Effort,-1));
                Aim(I?TEXT("lowerarm_r"):TEXT("lowerarm_l"),I?TEXT("hand_r"):TEXT("hand_l"),FVector(-Out*.12,.045+.015*Effort,-1));
                Aim(I?TEXT("hand_r"):TEXT("hand_l"),I?TEXT("middle_01_r"):TEXT("middle_01_l"),FVector(-Out*.17,.025,-1));
            }
            return true;
        }
    };
    UHarvestPose* FamilyPose(FLakePerson& P,FName Blend)
    {
        if(!P.Body.IsValid()||!P.Moves.Contains(TEXT("Idle")))return nullptr;
        P.Body->SetAnimInstanceClass(UHarvestPose::StaticClass());
        auto* State=Cast<UHarvestPose>(P.Body->GetAnimInstance());
        if(State)
        {
            State->Clip=P.Moves.FindChecked(TEXT("Idle")).Get();State->Person=P.PersonId;
            State->Face=P.Expression;State->bFree=false;
            if(const auto* Extra=P.Moves.Find(Blend))State->TradeWalk=Extra->Get();
        }
        return State;
    }
}
FAnimInstanceProxy* UHarvestPose::CreateAnimInstanceProxy(){return new FHarvestPose(this);}
int32 AHarvestIsPast::Pot() const
{
    int32 Sum0=Story->Number(TEXT("pot"))/16;const FString Tablet=Story->Text(TEXT("nq_choice"));
    if(Story->Past.Contains(TEXT("Worth Its Salt")))Sum0+=2;if(Story->Past.Contains(TEXT("Dry Run")))Sum0+=3;if(Tablet==TEXT("sold"))Sum0+=4;else if(Tablet==TEXT("run"))Sum0+=7;
    return Sum0+Story->Number(TEXT("bt_borrowed"));
}
void AHarvestIsPast::Begins()
{
    if(Story->BoatHome())Story->Mark(TEXT("on_boat_taken"),true);
    for(const TCHAR* N:{TEXT("S1 Tamar"),TEXT("S1 Hanan"),TEXT("S1 Miriam"),TEXT("S1 Eleazar")})Away.Add(N);
    // Old Yohana asks two denarii a month, and the summer is three months long.
    bTamar=Story->Is(TEXT("on_tamar_out"))||(Story->Text(TEXT("a2_road"))==TEXT("outlaw")&&Story->Is(TEXT("on_records_burned")));bHanan=Pot()>=6||Story->Text(TEXT("bp_choice"))==TEXT("arbel")||Story->Text(TEXT("bp_choice"))==TEXT("physician");Story->Mark(TEXT("tamar_home"),bTamar);Story->Mark(TEXT("hanan_recovered"),bHanan);
    UE_LOG(LogTemp,Display,TEXT("NIGHT the pot holds %d, Tamar home %d, Hanan %d"),Pot(),bTamar,bHanan);
}
void AHarvestIsPast::Arrange()
{
    switch(Stage)
    {
    case Morning:
        {
            Crowd(false);Light=TownSky(7.4f);const FVector2D HerPlace=TableAt+FVector2D(.40,1.0),HanSits=TableAt+FVector2D(1.40,0),Mine=TableAt-FVector2D(.1,.95);
            const float Along=YawTo(TableAt,TableAt+FVector2D(1,0));UStaticMeshComponent* T=Set(TEXT("Supper"),TableAt,TableAt+FVector2D(1,0));T->SetWorldRotation(FRotator(0,Along,0));
            for(const FVector2D& P:{HerPlace,HanSits,Mine})Set(TEXT("Stool"),P,TableAt);
            const FTransform At=T->GetComponentTransform();for(const FVector& P:{FVector(62,0,36.5f),FVector(-40,-25,36.5f),FVector(3,28,36.5f),FVector(-14,-24,36.5f)}){UStaticMeshComponent* C=Set(TEXT("BowlFull"),TableAt,TableAt+FVector2D(1,0));C->SetWorldLocation(At.TransformPosition(P));}
            Glow(At.TransformPosition(FVector(5,0,60)),1.65f,10,true);
            Lamps.Last()->SetSourceRadius(8.f);
            Lamps.Last()->SetLightColor(FColor(255,189,128));
            FLakePerson& M=Bring(TEXT("miriam"),TEXT("Miriam"),nullptr,HerPlace+FVector2D(-.75,.35),HerPlace,{TEXT("Sit"),TEXT("Hold")});
            if(bTamar){FLakePerson& S=Bring(TEXT("tamar"),TEXT("Miriam"),TEXT("Tamar"),HerPlace,TableAt,{TEXT("Sit")},.72f);Sits(S,HerPlace,TableAt,-6);}else{Set(TEXT("Stool"),TableAt+FVector2D(-.45,1.05),TableAt);Sits(M,TableAt+FVector2D(-.45,1.05),TableAt);}
            FLakePerson& H=Bring(TEXT("hanan"),TEXT("Salter"),nullptr,HanSits,TableAt,{TEXT("Sit")});if(bHanan)Sits(H,HanSits,TableAt);
            else{const FVector Way=FRotator(0,63.7f,0).Vector();H.Act(TEXT("Idle"));H.Lie(Spot(HanBed)+FVector(0,0,16),Way,FVector::UpVector);Set(TEXT("MatRed"),HanBed,HanBed+FVector2D(1,0));}
            if(auto* State=FamilyPose(H,TEXT("Sit")))
            {
                State->bResting=!bHanan;
                State->ClothStride=bHanan?1.f:0.f;
            }
            if(bHanan)
            {
                UStaticMeshComponent* Cane=Set(TEXT("Staff"),TableAt+FVector2D(1.25,.62),TableAt);
                Cane->SetWorldRotation(FRotator(0,0,4));
            }
            Put(Mine,Spot(TableAt)+FVector(0,0,82));Me->bSeated=true;Down=43;Says(TEXT("The next morning"));ShotAt=3;
        }
        break;
    case Shed:
        {
            Crowd(true,8.1f);Light=TownSky(8.1f);Me->bSeated=false;Down=0;const bool bNew=!Who(TEXT("eleazar"));FLakePerson& E=Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,Behind,From,{TEXT("Hold"),TEXT("Run")});if(bNew){E.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});E.Wear(TEXT("Bundle"),TEXT("spine_03"),{0,30,8});}
            Put(From+FVector2D(3.5,1.2),E.Feet()+FVector(0,0,140));Says(TEXT("Behind the salting shed"),TEXT("Eleazar is waiting"));ShotAt=2.5f;
        }
        break;
    }
}
void AHarvestIsPast::Play(const FHands& H,float Dt)
{
    switch(Stage)
    {
    case Morning:
        {
            Down=43;if(Phase==0&&In>1.6f){Phase=1;Story->Begin(TEXT("hp_morning"),{TEXT("Dositheos has my name")});bQuiet=false;}
            FLakePerson& A=*Who(TEXT("hanan"));
            auto* State=A.Body.IsValid()?Cast<UHarvestPose>(A.Body->GetAnimInstance()):nullptr;
            if(bHanan)
            {
                if(Rising<0.f&&Story->Words.Contains(TEXT("stand at my own table")))Rising=0.f;
                if(Rising>=0.f)
                {
                    Rising+=Dt;
                    const float Up=FMath::SmoothStep(.31f,1.87f,Rising);
                    const float Push=FMath::SmoothStep(0.f,.56f,Rising)*(1.f-FMath::SmoothStep(.98f,2.16f,Rising));
                    const FVector2D Start=TableAt+FVector2D(1.40,0);
                    const FVector2D RiseAt=Start+FVector2D(-.31*Up,.045*Push);
                    // As the thigh rotates through 45 degrees the ankle
                    // drops faster than the linear blend of the two heights.
                    A.Stand(Spot(RiseAt)+FVector(0,0,(-43.+32.*Up)*(1.-Up)),YawTo(Start,TableAt));
                    if(State){State->ClothStride=1.f-Up;State->Effort=Push;}
                    if(Rising>=2.16f&&A.Doing==TEXT("Sit"))A.Act(TEXT("Idle"));
                }
            }
            else if(State)
            {
                const bool Requests=Story->Speaker==TEXT("hanan")&&Story->Words.Contains(TEXT("sit up"));
                Attempt=FMath::FInterpTo(Attempt,Requests?1.f:0.f,Dt,Requests?2.6f:1.35f);
                State->Breath=FMath::Sin(In*1.54f+.19f*FMath::Sin(In*1.21f));State->Effort=Attempt;
            }
            if(Phase==1&&Story->Holding(TEXT("Dositheos has my name")))Enter(Shed);
        }
        break;
    case Shed:
        {
            FLakePerson& E=*Who(TEXT("eleazar"));if(Phase<2)E.Face(Here,Dt);
            if(Phase==0&&FVector::Dist2D(E.Feet(),Here)<330){Phase=1;Goal.Reset();Story->Go();bQuiet=false;ShotAt=In+1.5f;}
            if(Phase==1&&bPicked&&Story->Picked.Contains(TEXT("Embrace"))){bHolds=true;Phase=2;Close=0;}
            else if(Phase==1&&bPicked&&Story->Picked.Contains(TEXT("Go, then")))Phase=3;
            if(Phase==2)
            {
                // Two steps, and his arms round him.
                Close+=Dt;Me->Burden=.05f;
                const FVector Ahead=FRotator(0,(E.Feet()-Here).Rotation().Yaw,0).Vector();
                const FVector To=Here+Ahead*43.;
                if(Close<4.6f)
                {
                    const float Separation=FVector::Dist2D(E.Feet(),To);
                    if(Separation>8)E.Go(To,48.f+74.f*FMath::SmoothStep(8.f,70.f,Separation),Dt,6);
                    else if(E.Doing!=TEXT("Hold"))
                    {
                        E.Act(TEXT("Hold"));
                        FamilyPose(E,TEXT("Hold"));
                    }
                    E.Face(Here,Dt);
                    const float Reach=(1.f-FMath::SmoothStep(6.f,42.f,Separation))*(1.f-FMath::SmoothStep(3.82f,4.57f,Close));
                    if(E.Body.IsValid())
                        if(auto* State=Cast<UHarvestPose>(E.Body->GetAnimInstance()))
                            State->ClothStride=FMath::FInterpTo(State->ClothStride,Reach,Dt,5.f);
                    const FVector Other=E.Feet()+FVector(0,0,131);
                    const FVector Side=FVector::CrossProduct(FVector::UpVector,Ahead)*21.;
                    Me->GuideHands(Other-Side,Other+Side,Reach);
                }
                else{E.Act(TEXT("Idle"));Me->Burden=1;Phase=3;}
            }
            if(Phase==3&&Rested(.8f)){Goes(Parting);Me->Burden=.35f;ShotAt=4;}
        }
        break;
    case Parting:
        {
            // West along the shore, and up toward Arbel. He does not look back.
            static const FVector2D Way0[]={{-45.4,-3.6},{-50.2,.6},{-58.6,10.2},{-68.2,19.8},{-71.8,29.4},{-90,43},{-120,50}};FLakePerson& E=*Who(TEXT("eleazar"));if(Phase<7&&Walks(E,Way0[Phase],150,Dt))++Phase;
            if(In>17||Phase>5){Me->Burden=1;Ends(8.6f,TEXT("End of Act 2"),TEXT("The harvest is past"));}
        }
        break;
    }
}
FString AHarvestIsPast::Outcome() const {return FString::Printf(TEXT("%s, tamar home %d, hanan recovered %d, boat %d, %s"),*Story->Text(TEXT("a2_road")),bTamar,bHanan,Story->Is(TEXT("on_boat_taken")),bHolds?TEXT("held on"):TEXT("let him go"));}

void AHarvestIsPast::Plays(FHands& H,float Dt)
{
    switch(Stage)
    {
    case Morning:{const FString& S=Story->Speaker;if(S==TEXT("hanan"))Gaze=Who(TEXT("hanan"))->Feet()+FVector(0,0,bHanan?110:40);else if(S==TEXT("tamar")&&bTamar)Gaze=Who(TEXT("tamar"))->Feet()+FVector(0,0,95);else if(S==TEXT("miriam"))Gaze=Who(TEXT("miriam"))->Feet()+FVector(0,0,bTamar?140:100);else Gaze=Spot(TableAt)+FVector(0,0,80);}break;
    case Shed:if(Phase==0)Drive(Metres(Who(TEXT("eleazar"))->Feet())+FVector2D(2.2,.4));Gaze=Who(TEXT("eleazar"))->Feet()+FVector(0,0,150);break;
    case Parting:Gaze=Who(TEXT("eleazar"))->Feet()+FVector(0,0,130);break;
    }
}
