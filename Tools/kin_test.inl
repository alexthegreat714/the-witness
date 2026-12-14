// Include from fisher_test.cpp after Banks.inl and CHECK.
static void TestKin()
{
    // Persist unfinished steps, including the days already paid.
    auto Save=[](FKin A)
    {
        int Data[48]={},Written=0,Read=0;
        A.Values([&](int V){Data[Written++]=V;});
        FKin B;
        B.Values([&](int& V){V=Data[Read++];});
        return B;
    };
    for(int N=1;N<=4;++N)
    {
        FStory S;
        FKin K;
        CHECK(K.Valid()&&S.Valid());
        CHECK(K.Resolve(S,1,N)==1);
        if(N<4)
        {
            CHECK(K.Resolve(S,1,2)==1&&K.Layer==0); // gap in mat
            CHECK(K.Resolve(S,1,1)==1&&K.Layer==1);
            K=Save(K);
            CHECK(K.Valid()&&K.Resolve(S,1,2)==1&&K.Layer==2);
            CHECK(K.Resolve(S,1,1)==1&&K.Layer==3);
        }
        int Pay[]={0,6,2,4,0};
        CHECK(K.Valid()&&K.Roof==N&&S.Coins==1+Pay[N]);
        CHECK(K.Resolve(S,1,1)==0&&S.Coins==1+Pay[N]);
        CHECK(K.Page(S,56).Count==(K.SoundRoof()?2:1));
        CHECK(K.SoundRoof()==(N==2||N==3));
        CHECK(K.Echo(2)[0]);
        CHECK(K.Resolve(S,2,N)==2);
        CHECK(K.Network()==(N>=3));
        CHECK(K.IsUnclean(S)==(N==4));
        CHECK(K.Echo(0)[0]);
        if(K.Network())
        {
            CHECK(K.Resolve(S,2,2)==0&&!K.Clue);
            CHECK(K.Resolve(S,2,1)==2&&K.Clue&&(S.News&1));
        }
        if(N==4)
        {
            CHECK(K.Page(S,54).Count==1&&K.Page(S,53).Count==1);
            CHECK(K.Resolve(S,7,2)==0&&K.Gossip);
            const int Before=S.Trust[2];
            CHECK(K.Resolve(S,7,2)==0&&S.Trust[2]==Before);
            CHECK(K.Resolve(S,7,1)==7&&!K.IsUnclean(S));
            CHECK(K.Page(S,54).Count==2);
        }
        S.Coins=12;
        CHECK(K.Resolve(S,3,1)==3);
        K=Save(K);
        CHECK(K.Valid()&&K.Search==1);
        CHECK(K.Resolve(S,3,N)==3&&K.Lamb==N);
        CHECK(K.OwnLamb()==(N!=4));
        CHECK(S.Coins==(N==2?4:N==4?9:12));
        CHECK(K.Echo(10)[0]&&K.Echo(13)[0]);
        CHECK(K.Resolve(S,3,1)==0);
        S.Debt=14;
        K.Clerk=N%2;
        CHECK(K.Resolve(S,4,1)==4&&K.Visits==1+K.Clerk);
        if(!K.Clerk)CHECK(K.Resolve(S,4,1)==4);
        CHECK(K.Resolve(S,4,1)==4&&K.Visits==3);
        CHECK(K.Resolve(S,4,N)==4&&!K.Friend());
        if(N==3)
        {
            CHECK(K.Resolve(S,4,2)==0&&K.Corrections==1);
            CHECK(K.Resolve(S,4,1)==4&&!K.Friend());
            K=Save(K);
            CHECK(K.Valid()&&K.Corrections==2);
            CHECK(K.Resolve(S,4,1)==4&&K.Friend());
        }
        K=Save(K);
        int Debts[]={0,11,0,7,14};
        CHECK(K.Ledger==N&&K.Friend()==(N==3));
        CHECK(S.Debt==Debts[N]&&K.Boat==(N==2));
        CHECK(K.Resolve(S,4,1)==0&&S.Debt==Debts[N]);
        CHECK(K.Valid()&&S.Valid());
    }
    {
        FKin K;
        FStory S;
        S.Coins=0; S.Bread=0;
        CHECK(K.Resolve(S,2,2)==-1&&!K.Leper);
        S.Bread=1;
        CHECK(K.Resolve(S,2,2)==2&&!S.Bread&&!S.Coins);
        CHECK(K.Resolve(S,3,1)==3);
        CHECK(K.Resolve(S,3,2)==-1&&!K.Lamb);
        CHECK(K.Resolve(S,3,4)==-1&&!K.Lamb);
        S.Wanted=2;
        CHECK(K.Resolve(S,3,3)==3&&!K.Lamb&&K.Search==2);
        CHECK(K.Resolve(S,3,3)==3&&K.Lamb==3);
        CHECK(!K.CanPay(S)&&K.Resolve(S,6,1)==0&&!K.Boat);
        S.Coins=S.Debt+2;
        CHECK(K.CanPay(S)&&K.Resolve(S,6,2)==0&&!K.Boat);
        CHECK(K.Resolve(S,6,1)==6&&K.Boat&&S.Coins==2&&!S.Debt);
        CHECK(K.Resolve(S,6,1)==0&&!K.CanPay(S)&&S.Coins==2);
        CHECK(K.Valid()&&S.Valid());
    }
    {
        FKin K;
        FStory S;
        CHECK(K.Resolve(S,2,4)==2&&K.IsUnclean(S));
        CHECK(K.Resolve(S,1,1)==0&&K.Beam==0);
        CHECK(K.Resolve(S,2,1)==2&&K.Clue);
        CHECK(K.Resolve(S,3,1)==3);
        S.Coins=8;
        CHECK(K.Resolve(S,3,2)==-1&&S.Coins==8);
        S.Wanted=5;
        CHECK(K.Resolve(S,3,3)==3&&K.Lamb==3);
        S.Advance(1440);
        CHECK(!K.IsUnclean(S)&&K.Valid());
    }
    {
        FKin K;
        FStory S;
        S.Wanted=2;
        CHECK(K.Resolve(S,1,3)==1&&K.Beam==2);
        CHECK(K.Resolve(S,1,1)==1&&K.Resolve(S,1,2)==1&&K.Resolve(S,1,1)==1);
        CHECK(K.SoundRoof()&&S.Coins==3&&K.Valid());
    }
    for(int J=51;J<=56;++J)
    {
        FKin K;
        FStory S;
        if(J==56)
        {
            CHECK(K.Resolve(S,56,1)==0&&!S.Jobs);
            K.Roof=K.Beam=2; K.Layer=3;
        }
        CHECK(K.Resolve(S,5,4)==50&&K.Resolve(S,50,4)==5);
        CHECK(K.Resolve(S,J<54?5:50,J<54?J-50:J-53)==J);
        CHECK(K.Resolve(S,J,K.Page(S,J).Count)==0&&S.Jobs==0);
        CHECK(K.Resolve(S,J,1)==J&&S.Jobs==1&&K.DoneToday(S,J));
        int Wages[]={3,2,3,5,3,4};
        CHECK(S.Coins==1+Wages[J-51]);
        K=Save(K);
        CHECK(K.Resolve(S,J,1)==0&&S.Jobs==1);
        S.Advance(1440);
        CHECK(K.Resolve(S,J,J==55?2:1)==J&&S.Jobs==2);
        CHECK(S.Wanted==(J==55?1:0));
        S.Advance(1440);
        CHECK(S.Sabbath()&&K.Resolve(S,J,1)==0&&S.Jobs==2);
        CHECK(K.Valid()&&S.Valid());
    }
    FKin K;
    FStory S;
    CHECK(K.Resolve(S,0,1)==-1&&K.Resolve(S,57,1)==-1);
    CHECK(K.Resolve(S,1,5)==-1&&K.Resolve(S,5,0)==-1);
    K.Ledger=3;
    CHECK(!K.Valid());
    K=FKin{};K.Layer=3;
    CHECK(!K.Valid());
    K=FKin{};K.Lamb=2;
    CHECK(!K.Valid());
    K=FKin{};K.JobsDone=64;
    CHECK(!K.Valid());
}
