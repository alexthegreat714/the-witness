// Sample the final lens after shoulder collision and any boat camera updates.
// The light direction includes the world's authored bearing and the sky blend.
    float SunHold=0.f,SunInk=0.f;
    void ReadSun(UWorld* World,APlayerController* PC,float Dt)
    {
        if(!PC->PlayerCameraManager || !Daylight.IsValid() || !Tale.Daylight() ||
           Walk.Hide || Walk.Journal || Panel!=EPanel::Outside || AtBed || Tale.BedSite ||
           LifeMenu!=ELife::None || Walk.Weaving || Job>=0 || FishPanel || Counter.Working ||
           SpokeTo>=0 || Baptism>0 || Doze>0 || ArrivalCover>0 || Fisher.Offshore() ||
           FMath::Abs(SkyMinute-float(Tale.Minute))>1.5f)
        {
            SunInk=SunHold=0.f;
            return;
        }
        const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
        const FVector Ray=-Daylight->GetForwardVector();
        // Aim for 6 degrees, then allow 9 while reading to tolerate thumb drift.
        const double Limit=SunInk>0.f?.98768834:.99452190;
        bool Reading=Ray.Z>0. && View.Rotation.Vector().Dot(Ray)>=Limit;
        if(Reading)
        {
            FCollisionQueryParams Query(SCENE_QUERY_STAT(WitnessSun),true,PC->GetPawn());
            if(Hero.Body.IsValid())Query.AddIgnoredActor(Hero.Body.Get());
            auto Clear=[&](FVector From)
            {
                return !World->LineTraceTestByChannel(From,From+Ray*80000.,ECC_Visibility,Query);
            };
            // The boom must not let someone standing under a roof read through it.
            Reading=Clear(View.Location) && (Lake.Aboard || Hero.Mode==2 || Clear(PlayerEar()));
        }
        const float Step=FMath::Clamp(Dt,0.f,.1f);
        SunHold=Reading?FMath::Min(.32f,SunHold+Step):0.f;
        // Looking across the sun in a pan should leave the screen clear.
        const bool Show=Reading && (SunInk>0.f || SunHold>=.32f);
        SunInk=FMath::FInterpConstantTo(SunInk,Show?1.f:0.f,Step,Show?4.f:5.f);
    }
