// A short hint under the chapter heading. Keep the speakers' strip clear.
        if(!Riding && CanWalkFree() && !Delivery && !Supporting() && Hero.Body.IsValid() &&
           (AtCover() || Hero.Blocked>0 || (Hero.NearWall && !Tale.BedSite) || LowProfile() || Hero.Hint>0))
        {
            FString Guide;
            if(Hero.Blocked>0)Guide=TEXT("Move closer to a wall");
            else if(AtCover())Guide=LowProfile()?TEXT("Low in cover    /    X   Leave"):TEXT("In cover    /    X   Leave    U   Crouch");
            else if(Hero.NearWall && !Tale.BedSite)Guide=LowProfile()?TEXT("X   Listen by wall    U   Stand"):TEXT("X   Listen by wall    U   Crouch");
            else if(LowProfile())Guide=TEXT("Crouching    /    U   Stand");
            else Guide=Hero.Mode==2?TEXT("First person    /    V   Follow"):
                Hero.Mode==1?TEXT("Shoulder    /    R   Swap    V   First person"):
                TEXT("V   View    R   Swap    U   Crouch    X   Cover");
            Wash(11,107,368,34,.63f,32);
            Text(Guide,47,114,17,AtCover()?Amber:Paper,false,305);
        }
