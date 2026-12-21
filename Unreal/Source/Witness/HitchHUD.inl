if(Riding && Panel==EPanel::Outside)
        {
            const bool Door=AtDoor();
            const float Y=H-(Streaming?176.f:105.f);
            if(TrackHome || Door)
            {
                const FVector To=Lodging().Mark-Walk.Location;
                const double Angle=FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(PC->GetControlRotation().Yaw,To.Rotation().Yaw));
                const float U=FMath::Sin(Angle),V=-FMath::Cos(Angle);
                Wash(C-230,42,460,50,.82f,60);
                if(!Door)for(float Side:{-1.f,1.f})
                    Stroke(C-144+U*11,66+V*11,C-144-U*9+V*8*Side,66-V*9-U*8*Side,Amber,2.6f);
                Text(Door?FString::Printf(TEXT("%s    /    Y   Dismount"),LodgingName()):
                    FString::Printf(TEXT("%s     %d m    /    T   Cancel"),LodgingName(),int32(FMath::CeilToInt(To.Size2D()/100.))),
                    C+(Door?0:16),55,21,Paper,true,306);
            }
            if(Walk.Remaining>0)
            {
                Wash(C-415,Y-60,830,47,.75f,64);
                Text(Walk.Quote,C,Y-48,21,Paper,true,691);
            }
            const TCHAR* Help=RideHint>0?TEXT("W   Ride     A / D   Steer     S   Brake     Shift   Trot     Y   Dismount"):
                TrackHome?TEXT("Y   Dismount"):TEXT("T   Mark home      Y   Dismount");
            if(!Door)
            {
                const float Half=RideHint>0?339.f:205.f;
                Wash(C-Half,Y,Half*2,41,.76f,47);
                Text(Help,C,Y+10,18,Paper,true,Half*2-79);
            }
            if(SaveError)Text(TEXT("Checkpoint failed"),C,16,16,Amber,true);
            return;
        }
        if(BySaddle())
        {
            Wash(W-265,131,251,40,.8f,42);
            Text(TEXT("Y    Ride donkey"),W-140,141,19,Amber,true,181);
        }
