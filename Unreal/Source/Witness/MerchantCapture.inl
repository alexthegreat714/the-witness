// Included inside FWitnessModule. The stall attendants are seven-part rigs
// with independent palm targets and vertex-driven feet. Keep the capture
// player separate from their timed narrative and facial cues.
    struct FMerchantCapture
    {
        StreetClips::FMatcher Player;
        StreetClips::FPose Pose{};
        double PreviousYaw=0.,PivotUntil=-1.,LastSpoke=-1.,NextWorkingBeat=0.;
        double TurnVelocity=0.,Handling=0.,UpperBody=0.;
        bool Working=false;

        FVector Point(StreetClips::EJoint Key) const
        {
            const auto& P=Pose.J[Key];
            return FVector(P.X,P.Y,P.Z);
        }

        void Advance(int Person,double Time,double Step,double Heading,double Speed,double Pace,
                     bool Talking,bool Listening,bool AtTable,bool Arrived)
        {
            if(Arrived)
            {
                *this=FMerchantCapture{};
                PreviousYaw=Heading;
                constexpr int IdleTake[]={0,2,1,3,2};
                constexpr double Offset[]={1.8,7.2,3.2,5.6,2.3};
                Player.Reset(IdleTake[Person],Offset[Person]);
                NextWorkingBeat=Time+3.7;
            }
            const double TravelYaw=FMath::UnwindRadians(Heading-PreviousYaw);
            PreviousYaw=Heading;
            if(Talking)LastSpoke=Time;
            if(FMath::Abs(TravelYaw)>Step*.82)
            {
                TurnVelocity=TravelYaw/FMath::Max(.001,Step);
                PivotUntil=Time+.17;
            }
            const bool Walking=Speed>18. && Pace>.12;
            const bool Pivot=Time<PivotUntil && !Walking;
            const bool Speaking=LastSpoke>=0. && Time-LastSpoke<.58;
            StreetClips::EKind Kind=StreetClips::Idle;
            int Preferred=-1;
            if(Walking)Kind=StreetClips::Walk;
            else if(Pivot)Kind=StreetClips::Turn;
            else if(Speaking || Listening)
            {
                Kind=StreetClips::Talk;
                Preferred=Speaking?5:4;
            }
            // Miriam's two-handed sorting beat returns to rest between
            // passes. The clerk has his own authored line-following hands.
            if(Kind!=StreetClips::Idle || !AtTable)
            {
                Working=false;
                NextWorkingBeat=Time+4.9;
            }
            else if(!Working && Time>=NextWorkingBeat)Working=true;
            else if(Working && Player.ClipIndex==6 && Player.Seconds>=5.72)
            {
                Working=false;
                NextWorkingBeat=Time+14.+6.*FMath::Sin(Time*.61);
            }
            if(Working){Kind=StreetClips::Task;Preferred=6;}
            Pose=Player.Tick(Step,Kind,float(Speed),float(TurnVelocity),Preferred);
            const double Gain=Arrived?1.:1.-FMath::Exp(-10.*Step);
            Handling+=((Working?1.:0.)-Handling)*Gain;
            UpperBody+=((Speaking?1.:0.)-UpperBody)*Gain;
        }

        // Reconstruct the two links with each merchant's own dimensions.
        // The captured upper arm sets the elbow's preferred bend plane.
        void Arm(int Side,FVector Shoulder,double UpperLength,double LowerLength,
                 const FQuat& Body,FVector& Target,FVector& Bend) const
        {
            const FVector A=Point(Side?StreetClips::RShoulder:StreetClips::LShoulder);
            const FVector B=Point(Side?StreetClips::RElbow:StreetClips::LElbow);
            const FVector C=Point(Side?StreetClips::RHand:StreetClips::LHand);
            Bend=Body.UnrotateVector((B-A).GetSafeNormal());
            Target=Shoulder+Bend*UpperLength+Body.UnrotateVector((C-B).GetSafeNormal())*LowerLength;
            const double Sign=Side?1.:-1.;
            // Keep a loose hand beside the hip. A higher hand can cross to
            // the centre of the torso only when reaching out in front.
            const double Front=FMath::Clamp((Target.X-Shoulder.X-9.)/14.,0.,1.);
            const double Lift=FMath::Clamp((Target.Z-Shoulder.Z+49.)/30.,0.,1.);
            const double Clearance=FMath::Lerp(Sign*Shoulder.Y+5.,2.,Front*Lift);
            Target.Y=Sign*FMath::Max(Sign*Target.Y,Clearance);
            Target.Z=FMath::Min(Target.Z,Shoulder.Z+12.);
            Target.X=FMath::Max(Target.X,Shoulder.X-18.+Lift*20.);
        }

        void Solve(FVector Shoulder,FVector RestElbow,FVector Tip,FVector Pole,
                   double UpperLength,double LowerLength,FVector& SolvedElbow,FVector& SolvedPalm) const
        {
            FTransform A(Shoulder),B(RestElbow),End(Tip);
            FControlRigMathLibrary::SolveBasicTwoBoneIK(A,B,End,Pole,FVector::ForwardVector,
                FVector::UpVector,0.f,float(UpperLength),float(LowerLength),false,1.f,1.f);
            SolvedElbow=B.GetLocation();
            SolvedPalm=End.GetLocation();
        }
    } MerchantCapture[5];
