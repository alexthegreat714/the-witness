// Same commit boundary as CounterInput / SetActorMarket. All manipulation
// before a valid answer must leave the last paid sale intact.
static void TestMarket() {
    using C=FCounter;
    const auto initial=dawn();
    int histories=0;
    for(int cat:{1,2})for(int price:{1,2,3})for(int widow:{1,2,3})
    for(int salter:{1,2,3})for(int cook:{1,2,3})for(int clerk:{1,2}) {
        auto g=initial;
        auto& f=g.origin;
        auto& s=g.story;
        C c;
        auto before=g.save();
        auto begin=[&](){
            before=g.save();
            c.Begin(f.Scene);
            CHECK(c.Working && !c.Phase && !c.Error && !c.Clock && !c.Sorted && !c.Slide && !c.Side);
        };
        auto press=[&](C::EControl key){
            CHECK(c.Act(f,key)==0);
        };
        auto commit=[&](C::EControl key,int expected){
            const int scene=f.Scene;
            const int answer=c.Act(f,key);
            CHECK(answer==expected && g.save()==before);
            g.answer(scene,answer);
            CHECK(f.Scene==scene+1);
            c=C{}; // EndCounter closes the transaction before the next input.
            press(key);c.Tick(.5f);
            CHECK(!c.Clock && !c.Working);
        };
        auto shift=[&](int amount){
            for(int i=0;i<std::abs(amount);++i)press(amount<0?C::Left:C::Right);
        };
        begin();
        // Abandon a fish mid-slide and reopen at the last checkpoint.
        press(C::Left);c.Tick(.1f);
        CHECK(c.Slide>0 && !c.Sorted && g.save()==before);
        g.checkpoint();
        begin();
        for(int i=0;i<2;++i) {
            const auto good=i?C::Right:C::Left;
            const auto bad=i?C::Left:C::Right;
            press(C::Take);press(bad);
            CHECK(c.Error==1 && !c.Slide && c.Sorted==i);
            press(good);
            CHECK(!c.Error && c.Slide>0 && c.Side==(i?1:-1));
            c.Tick(.4f);press(bad);press(good);press(C::Take);
            CHECK(c.Sorted==i && c.Slide>0);
            c.Tick(.1f);c.Tick(1.f);
            CHECK(!c.Slide && c.Sorted==i+1);
        }
        press(C::Take);
        commit(cat==1?C::Left:C::Right,cat);
        CHECK(s.Trust[2]==(cat==1?1:-1));

        begin();
        shift(-4);CHECK(!c.Units);
        press(C::Take); CHECK(c.Error==2 && !c.Phase);
        shift(8);CHECK(c.Units==5);
        press(C::Take); CHECK(c.Error==2 && !c.Phase);
        shift(-2);press(C::Take);
        CHECK(c.Phase==1 && c.Units==2 && !c.Error);
        shift(-6);CHECK(c.Units==1);
        shift(6);CHECK(c.Units==3);
        shift(price-3);
        commit(C::Take,price==1?3:price==2?1:2);
        CHECK(c.Price(f)==price);

        begin();
        CHECK(c.Units==1);
        shift(5);CHECK(c.Amount(f)==2);
        shift(-5);CHECK(!c.Amount(f));
        shift(widow==3?0:widow);
        commit(C::Take,widow);
        CHECK(s.Coins==1+int(widow==1) && s.Honor==(widow==1?1:widow==2?-1:2));
        begin();
        CHECK(c.Units==2 && c.Amount(f)==price);
        shift(-5);CHECK(c.Units==1 && c.Amount(f)==1);
        shift(5);CHECK(c.Units==3 && c.Amount(f)==4);
        shift(salter==1?-1:salter==2?-2:0);
        commit(C::Take,salter);
        const int sales=int(widow==1)+(salter==1?price:salter==2?1:0);
        CHECK(s.Coins==1+sales);
        begin();
        press(C::Left);press(C::Right);
        commit(cook==1?C::Take:cook==2?C::Swap:C::Offer,cook);
        const int earnings=sales+(cook==1?(cat==2?3:1):0);
        CHECK(s.Coins==1+earnings && s.Bread==int(cook==2));

        begin();
        press(C::Left);press(C::Swap);
        CHECK(!c.Phase && !c.Units);
        press(C::Take);
        const auto first=clerk==1?C::Left:C::Right;
        press(first);press(first);press(C::Take);press(C::Swap);
        CHECK(c.Phase==1 && c.Units==clerk);
        press(clerk==1?C::Right:C::Left);
        CHECK(c.Phase==2 && c.Units==3);
        press(C::Offer);
        commit(clerk==1?C::Take:C::Swap,clerk);
        CHECK(s.Coins==earnings && s.Debt==14 && f.Kin.Clerk==int(clerk==1));

        begin();
        // Taking a loaf from the cook reduces the baker's bill by one.
        press(C::Take);
        CHECK(c.Error==3 && c.Units==int(cook==2));
        if(cook!=2) {
            const auto item=clerk==1?C::Left:C::Right;
            press(item);press(item);press(C::Take);
            CHECK(c.Error==3 && c.Units==clerk);
        }
        press(cook==2 || clerk==1?C::Right:C::Left);
        CHECK(c.Units==3 && !c.Error);
        commit(C::Take,1);
        const int remaining=earnings-(cook==2?1:2);
        CHECK(s.Bread==1 && s.Coins==std::max(0,remaining) && s.Debt==14+std::max(0,-remaining));
        CHECK(f.Scene==7 && s.Valid() && f.Valid());
        ++histories;
    }
    CHECK(histories==324);

    // Arbel uses the same input controls with a wrapping three-mark selector.
    auto start=arbel(false,false);
    start.answer(15);
    for(int seal:{1,2,3}) {
        auto g=start;
        auto& f=g.origin;
        C c;c.Begin(16);
        CHECK(c.Act(f,C::Left)==0 && c.Units==2);
        CHECK(c.Act(f,C::Right)==0 && c.Units==0);
        for(int i=1;i<seal;++i)CHECK(c.Act(f,C::Right)==0);
        const int choice=c.Act(f,C::Take);
        CHECK(choice==seal && g.save()==start.save());
        g.answer(16,choice);g.answer(17);g.answer(18,2);g.answer(19,2);g.answer(20);
        CHECK(f.Lost==int(seal!=2));
    }
    std::printf("Market passed %d transaction histories, interrupted sorting and all three Arbel seals\n",histories);
}
