// Ink in world centimetres. Both the player's chart and the travel map
// project these same strokes. Landmarks never reveal a mission.
{
    const FLinearColor RiverInk(.065f,.29f,.32f,.32f);
    const FLinearColor WaterTint(.10f,.32f,.35f,.24f);
    const FLinearColor ChalkInk(.31f,.16f,.058f,.62f);
    const FLinearColor StoneTint(.29f,.14f,.048f,.18f);
    const FLinearColor GroveTint(.106f,.195f,.06f,.36f);
    auto EaseBank=[](double T0)
    {
        T0=FMath::Clamp(T0,0.,1.);
        return T0*T0*(3.-2.*T0);
    };
    // Short broken hatch marks and a light second stroke along the waterline.
    auto DrawBank=[&](double NorthY,double SouthY,double EndX,auto ShoreAt,double SideX,double UnitCm)
    {
        const double StepY=(SouthY-NorthY)/62.;
        for(int Strip=0;Strip<62;++Strip)
        {
            const double StripY=NorthY+Strip*StepY,Y1=StripY+StepY;
            const double X0=ShoreAt(StripY),X1=ShoreAt(Y1),Mean=(X0+X1)*.5;
            MapWash(FMath::Min(EndX,Mean),StripY,FMath::Abs(EndX-Mean),StepY,WaterTint);
            MapLine(X0,StripY,X1,Y1,BlueInk,1.35f);
            if(Strip%11<7)
                MapLine(X0+SideX*UnitCm*3.,StripY,X1+SideX*UnitCm*3.,Y1,RiverInk,1.f);
            if(Strip%3==0)
            {
                const double Hook=(6.+3.*FMath::Sin(1.97*Strip))*SideX*UnitCm;
                MapLine(Mean+Hook,Y1,Mean+Hook+SideX*UnitCm*(6+Strip%7),Y1+.1*StepY,RiverInk,1.f);
            }
        }
    };
    auto PlotDwelling=[&](double CX,double CY,double DX,double DY)
    {
        const double U=CX-DX*.5,V=CY-DY*.5;
        MapWash(U,V,DX,DY,StoneTint);
        MapLine(U,V,U+DX,V,ChalkInk,1.f);
        MapLine(U,V,U,V+DY,ChalkInk,1.f);
        MapLine(U+DX,V,U+DX,V+DY,ChalkInk,1.6f);
        MapLine(U,V+DY,U+DX,V+DY,ChalkInk,1.6f);
        if(TerrainSheet==0)
        {
            MapLine(U+DX*.68,V,U+DX,V+DY*.33,Pencil,1.f);
            MapLine(U+DX*.45,V,U+DX,V+DY*.57,Pencil,1.f);
        }
    };
    if(TerrainSheet==0 || TerrainSheet==10)
    {
        // galilee_model.ground, village and landing. The opening in the
        // southern row is a walled court with a stair instead of a house.
        const bool Bay=TerrainSheet==10;
        DrawBank(Bay?-5350.:-3340.,Bay?5350.:3340.,Bay?11750.:2860.,
            [](double CY){return 1900.+68.*FMath::Sin(CY*.005)+43.*FMath::Sin(CY*.012);},1.,23.);
        if(!Bay)
        {
            for(int RowY:{-1800,-765,765,1800})for(int LotX:{-5010,-4210,-2840,-1920,-506,343})
                if(LotX!=-1920 || RowY!=765)
                    PlotDwelling(LotX,RowY,610.+(LotX%5)*8.,575.+(RowY%7)*4.);
            MapLine(-2350,1060,-1470,1060,ChalkInk);
            MapLine(-1596,490,-1596,990,ChalkInk);
            for(int SideGate:{-1,1})
            {
                MapLine(-6452,309*SideGate,-5620,309*SideGate,Faded,2.f);
                MapLine(-5620,309*SideGate,-5620,187*SideGate,Faded,2.6f);
                MapLine(-5620,185*SideGate,800,185*SideGate,Pencil,1.f);
            }
            for(int TurnX=-6210;TurnX<1160;TurnX+=285)
                MapLine(TurnX,15.*FMath::Sin(TurnX*.003),TurnX+170,12.*FMath::Sin((TurnX+170)*.003),ChalkInk,1.3f);
            MapLine(1190,315,1190,685,Sepia);
            MapIcon(-6110,-425,7);MapIcon(-5734,425,7);MapIcon(-3628,560,7);
            MapIcon(-1679,720,7);MapIcon(1840,-516,4);MapIcon(2120,576,4);MapIcon(2360,1525,4);
        }
        else
        {
            MapIcon(2360,1525,4);MapIcon(6150,500,4);MapIcon(9900,-3240,4);
            for(int Band=0;Band<15;++Band)for(int Wave=0;Wave<6;++Wave)
            {
                const double WX=2560.+1590.*Wave+347.*FMath::Cos(Band*1.52+Wave);
                const double WY=-4920.+705.*Band+136.*FMath::Sin(.91*Wave+Band);
                MapLine(WX,WY,WX+244,WY+34,RiverInk,1.f);
                MapLine(WX+244,WY+34,WX+490,WY-6,RiverInk,1.f);
                if((Band+Wave)%3==0)MapLine(WX+205,WY+125,WX+420,WY+116,RiverInk,1.f);
            }
        }
    }
    else if(TerrainSheet==8)
    {
        // banks_jordan.edge and the four shelter plots at the ford.
        DrawBank(-2550.,2550.,-17850.,[&](double CY){
            return -16450.+24.*FMath::Sin(CY*.013)+19.*FMath::Sin(CY*.022)+
                EaseBank((FMath::Abs(CY)-550.)/1320.)*(435.*FMath::Sin(CY*.00148)+142.*FMath::Sin(CY*.0034));
        },-1.,12.);
        for(int RoadStep=0;RoadStep<23;++RoadStep)
        {
            const double U=-13200.-RoadStep*136.;
            const double V=-230.+230.*EaseBank((-U-13800.)/1950.);
            MapLine(U,V,U-90,V+6,ChalkInk,1.5f);
        }
        MapIcon(-15035,905,1);MapIcon(-15575,-1070,1);MapIcon(-14825,-1405,1);MapIcon(-15900,1880,1);
        MapIcon(-14928,1320,2);MapIcon(-14164,845,7);MapIcon(-15183,-1800,7);
        MapIcon(-16220,-1650,7);MapIcon(-14723,-1880,2);MapIcon(-13700,-1370,7);
        MapIcon(-13330,385,7);MapIcon(-13640,1760,2);
        for(int ReedI=0;ReedI<26;++ReedI)
        {
            const double RX=-16040.+56.*FMath::Sin(ReedI*2.);
            const double RY=(ReedI%2?-1.:1.)*(500.+68.*ReedI);
            MapLine(RX,RY,RX-35,RY-94,GroveTint,1.4f);
            MapLine(RX,RY,RX+18,RY-75,GroveTint,1.15f);
        }
    }
    else if(TerrainSheet==9)
    {
        // arbel.course. Draw each shoulder separately with transverse
        // hachures along the exposed side of the ledge.
        constexpr double Knots[][2]={{50,100},{950,200},{2100,600},{3150,-600},
            {4200,600},{4780,90},{4960,0},{5320,0},{6060,0}};
        auto TrackY=[&](int LegN,double Fraction){
            return 298500.+Knots[LegN][1]+(Knots[LegN+1][1]-Knots[LegN][1])*
                (.55*Fraction+.45*EaseBank(Fraction));};
        auto Shoulder=[&](double Dist){
            return 215.+63.*FMath::Sin(.0047*Dist)+34.*FMath::Cos(.0027*Dist)
                +340.*EaseBank((Dist-4260.)/620.)+(Dist>=2100. && Dist<=4200.?96.:0.);
        };
        for(int LegN=0;LegN<8;++LegN)for(int Segment=0;Segment<6;++Segment)
        {
            const double DT=(Knots[LegN+1][0]-Knots[LegN][0])/6.;
            const double D0=Knots[LegN][0]+DT*Segment,D1=D0+DT;
            const double StripY=TrackY(LegN,Segment/6.),Y1=TrackY(LegN,(Segment+1)/6.);
            MapLine(-D0,StripY,-D0-.77*DT,StripY+.77*(Y1-StripY),ChalkInk,1.5f);
            for(double SideY:{-1.,1.})
            {
                const double CY=StripY+SideY*Shoulder(D0);
                MapLine(-D0,CY,-D1,Y1+SideY*Shoulder(D1),Pencil,1.f);
                const double Cut=SideY*(194.+126.*FMath::Cos(.009*D0)+41.*LegN);
                MapLine(-D0,CY,-D0+78.,CY+Cut,Pencil,1.f);
            }
        }
        MapIcon(-1450,298278,7);MapIcon(-2550,298746,7);MapIcon(-3490,298274,7);
        MapIcon(-4450,298781,7);MapIcon(-5320,298500,6);
    }
    else if(TerrainSheet==12)
    {
        // Match the two covered walks, the open west gate and the raised
        // east landing of the court. A station's furniture is part of the
        // room. Its name and pin appear only on actual interaction.
        const auto CourtZero=TempleBase();
        const double TX=CourtZero.X,TY=CourtZero.Y;
        MapWash(TX+630,TY-510,690,1020,StoneTint);
        for(int Side:{-1,1})
        {
            const double WallY=TY+1060*Side,InnerY=TY+540*Side;
            MapLine(TX-1320,WallY,TX+1320,WallY,Sepia,2.6f);
            MapLine(TX-1320,WallY,TX-1320,TY+140*Side,Sepia,2.6f);
            MapWash(TX-1320,FMath::Min(WallY,InnerY),2640,520,StoneTint);
            MapLine(TX-1320,InnerY,TX+1320,InnerY,ChalkInk,1.5f);
            for(int X0:{-1180,-810,-440,440,810,1180})
                PlotDwelling(TX+X0,InnerY,90,90);
            PlotDwelling(TX+730,TY+340*Side,110,110);
        }
        MapLine(TX+1320,TY-1060,TX+1320,TY+1060,Sepia,2.6f);
        for(int Rise:{540,585,630})MapLine(TX+Rise,TY-510,TX+Rise,TY+510,ChalkInk,1.2f);
        for(int Station=1;Station<=3;Station++)
        {
            const auto PlaceOfStudy=TempleSpot(Station);
            PlotDwelling(PlaceOfStudy.X,PlaceOfStudy.Y,Station==2?84:178,Station==2?230:79);
        }
    }
    else if(TerrainSheet==11)
    {
        // roads_land.shore, line and routepoint. The three towns sit at
        // surveyed corners of the same bendable four-road circuit.
        constexpr double OffsetY=290000.;
        auto BendRoad=[&](double D0,double LenCm,double Amount){
            return Amount*FMath::Sin(2.*UE_DOUBLE_PI*D0/LenCm)*
                EaseBank((D0-3700.)/1700.)*EaseBank((LenCm-3700.-D0)/1700.);
        };
        DrawBank(OffsetY-5500.,OffsetY+24500.,4960.,[&](double WY){
            const double CY=WY-OffsetY;
            return 2450.+BendRoad(CY,19000.,430.)+
                EaseBank((FMath::Max(-CY,CY-19000.)-3400.)/5400.)*(2200.+1670.*FMath::Sin(.00041*CY));
        },1.,76.);
        for(int RoadN=0;RoadN<4;++RoadN)
        {
            const bool VerticalRoad=RoadN==0 || RoadN==3;
            const double LengthCm=VerticalRoad?19000.:19500.;
            const double Amplitudes[]={425.,-475.,810.,-680.};
            for(int RoadStep=0;RoadStep<22;++RoadStep)
            {
                const double D0=LengthCm*RoadStep/22.,D1=LengthCm*(RoadStep+1)/22.;
                const double B0=BendRoad(D0,LengthCm,Amplitudes[RoadN]);
                const double B1=BendRoad(D1,LengthCm,Amplitudes[RoadN]);
                const double U=RoadN==3?-19500.:0.,V=OffsetY+(RoadN==2?19000.:0.);
                if(VerticalRoad)MapLine(U+B0,V+D0,U+B1,V+D1,ChalkInk,1.7f);
                else MapLine(U-D0,V+B0,U-D1,V+B1,ChalkInk,1.7f);
            }
        }
        // Sampled lots in Magdala, Tiberias and Cana, and the court.
        const int Lots[][4]={
            {-1140,-1020,843,657},{-2470,-986,844,943},{-2450,-2090,760,706},
            {-1987,752,887,540},{-1878,2021,822,745},{946,1175,785,661},
            {-2983,16927,916,966},{-1850,16923,881,919},{-2982,18010,949,763},
            {859,20630,720,814},{1536,20913,570,788},{-1792,20424,2435,1571},
            {-18180,-1660,1550,592},{-17430,-788,504,806},{-18292,1474,1280,615},
            {-20546,-1181,1108,595},{-22373,-1621,856,721},{-20829,3025,910,634}};
        for(const auto& Lot:Lots)PlotDwelling(Lot[0],OffsetY+Lot[1],Lot[2],Lot[3]);
        MapIcon(-9750,OffsetY,5);MapIcon(-5320,298500,6);
        for(int FieldX:{-14380,-5590,-18130,-8000,-17050,-21900})
        {
            const int FieldY=FieldX==-14380?2530:FieldX==-5590?4750:FieldX==-18130?12100:
                FieldX==-8000?13600:FieldX==-17050?17300:-5420;
            for(int Furrow=0;Furrow<4;++Furrow)
                MapLine(FieldX+400*Furrow,OffsetY+FieldY,FieldX+400*Furrow-240,
                    OffsetY+FieldY+1540,GroveTint,1.1f);
            MapIcon(FieldX+480,OffsetY+FieldY+620,7);
        }
    }
}
