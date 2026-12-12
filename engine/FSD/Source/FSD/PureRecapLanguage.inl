// Localize display strings without changing the IDs used for history, filters or colors.

// UE normalizes language tags to a base language with optional script and region.
Pin* UsesChinese(FRecapGraph& G)
{
    auto* Language = G.Value(UKismetInternationalizationLibrary::StaticClass(), TEXT("GetCurrentLanguage"));
    return G.Calc(TEXT("BooleanOR"), EqualText(G, Language, TEXT("zh")), Starts(G, Language, TEXT("zh-")));
}

// Leave player names and unrecognized mod labels intact.
void TranslateName(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("TranslateName"), {{TEXT("RawName"), RecapType(K2::PC_String)},
        {TEXT("IsType"), RecapType(K2::PC_Boolean)}}, RecapType(K2::PC_String));
    auto* Key = RecapInput(G, TEXT("RawName"));
    auto* Player = Port(G.Array(TEXT("Array_Contains"), TEXT("PlayerNames"), {{TEXT("ItemToFind"), Key}}), TEXT("ReturnValue"));
    G.If(G.Calc(TEXT("BooleanAND"), Player, Not(G, RecapInput(G, TEXT("IsType")))), [&] { G.Return(Key); });

    // Put the distinctive part of long actor names before any ellipsis. Keep the raw identity in the ledger.
    G.If(Not(G, RecapInput(G, TEXT("IsType"))), [&] {
        // Use the shipping zh-CN creature names. Keep Elite as the game's separate tier prefix.
        const TCHAR* const Enemies[][3] = {
            {TEXT("Glyphid Spitter"), TEXT("Web Spitter"), TEXT("吐丝异虫")},
            {TEXT("Glyphid Shooter Normal"), TEXT("Acid Spitter"), TEXT("吐酸异虫")},
            {TEXT("Glyphid Shooter Normal Elite"), TEXT("Elite Acid Spitter"), TEXT("精英吐酸异虫")},
            {TEXT("Glyphid Amber Shooter"), TEXT("Kursite Acid Spitter"), TEXT("氪化吐酸异虫")},
            {TEXT("Glyphid Shooter Rockpox Plague"), TEXT("Rockpox Spitter"), TEXT("岩痘吐酸异虫")},
            {TEXT("Glyphid Rapid Shooter"), TEXT("Menace"), TEXT("速射酸虫")},
            {TEXT("Glyphid Rapid Shooter Elite"), TEXT("Elite Menace"), TEXT("精英速射酸虫")},
            {TEXT("Glyphid Lobber"), TEXT("Septic Spreader"), TEXT("脓毒异虫")},
            {TEXT("Glyphid Exploder Tank"), TEXT("Bulk Detonator"), TEXT("大自爆虫")},
            {TEXT("Glyphid Exploder Tank King"), TEXT("Crassus"), TEXT("自爆王虫")},
            {TEXT("Glyphid Exploder Tank Ghost"), TEXT("Unknown Horror"), TEXT("未知恐怖")},
            {TEXT("Glyphid Tank Boss"), TEXT("Dreadnought"), TEXT("无畏异虫")},
            {TEXT("Glyphid Grunt Rock"), TEXT("Ebonite Grunt"), TEXT("矿化战士异虫")},
            {TEXT("Glyphid Tank Rock"), TEXT("Ebonite Praetorian"), TEXT("矿化禁卫异虫")},
            {TEXT("Glyphid Exploding Radioactive"), TEXT("Rad. Exploder"), TEXT("放射性自爆异虫")},
            {TEXT("Glyphid Tank Ice"), TEXT("Ice Praetorian"), TEXT("寒霜禁卫异虫")},
            {TEXT("Glyphid Tank Radioactive"), TEXT("Rad. Praetorian"), TEXT("放射性禁卫异虫")},
            {TEXT("Glyphid Grunt Rockpox Plague"), TEXT("Rockpox Grunt"), TEXT("岩痘战士异虫")},
            {TEXT("Glyphid Tank Rockpox Plague"), TEXT("Rockpox Praetorian"), TEXT("岩痘禁卫异虫")},
            // No separate zh-CN creature names for these regional grunts. Keep their original IDs.
            {TEXT("Glyphid Grunt Attacker Ice"), TEXT("Ice Slasher"), TEXT("刀锋异虫")},
            {TEXT("Glyphid Grunt Attacker Radioactive"), TEXT("Rad. Slasher"), TEXT("刀锋异虫")},
            {TEXT("Glyphid Grunt Ice"), TEXT("Ice Grunt"), TEXT("战士异虫")},
            {TEXT("Glyphid Grunt Radioactive"), TEXT("Rad. Grunt"), TEXT("战士异虫")},
            {TEXT("Glyphid Grunt Guard Ice"), TEXT("Ice Guard"), TEXT("护卫异虫")},
            {TEXT("Glyphid Grunt Guard Radioactive"), TEXT("Rad. Guard"), TEXT("护卫异虫")},
            {TEXT("Glyphid Grunt Attacker Elite"), TEXT("Elite Slasher"), TEXT("精英刀锋异虫")},
            {TEXT("Glyphid Slasher Elite"), TEXT("Elite Slasher"), TEXT("精英刀锋异虫")},
            {TEXT("Elite Glyphid Slasher"), TEXT("Elite Slasher"), TEXT("精英刀锋异虫")},
            {TEXT("Bomber"), TEXT("Goo Bomber"), TEXT("黏液轰炸蝇")},
            {TEXT("Bomber Ice"), TEXT("Frost Bomber"), TEXT("冰霜轰炸蝇")},
            {TEXT("Bomber Fire"), TEXT("Fire Bomber"), TEXT("火焰轰炸蝇")},
            {TEXT("Grabber"), TEXT("Grabber"), TEXT("捕手异虫蝇")},
            {TEXT("Mactera Shooter Normal"), TEXT("Mactera Spawn"), TEXT("吐刺异虫蝇")},
            {TEXT("Mactera Triple Shooter"), TEXT("Tri-Jaw"), TEXT("三颚异虫蝇")},
            {TEXT("Mactera Shooter Heavy Veteran"), TEXT("Mactera Brundle"), TEXT("坚甲异虫蝇")},
            {TEXT("Mactera Amber"), TEXT("Kursite Spawn"), TEXT("氪化吐刺异虫蝇")},
            {TEXT("Glyphid Tank Amber"), TEXT("Kursite Praetorian"), TEXT("氪化禁卫异虫")},
            {TEXT("Glyphid Swarmer Ice"), TEXT("Ice Swarmer"), TEXT("蜂拥异虫")},
            {TEXT("Glyphid Swarmer Radioactive"), TEXT("Rad. Swarmer"), TEXT("蜂拥异虫")},
            {TEXT("Glyphid Swarmer Pheromoned"), TEXT("Swarmer"), TEXT("蜂拥异虫")},
            {TEXT("Glyphid Exploding Warning"), TEXT("Exploder"), TEXT("自爆异虫")},
            {TEXT("Glyphid Exploding Warning Radioactive"), TEXT("Rad. Exploder"), TEXT("放射性自爆异虫")},
            {TEXT("Glyphid Boss Heavy"), TEXT("Hiveguard"), TEXT("巢主无畏异虫")},
            {TEXT("Core Spawn Enemy"), TEXT("Corespawn"), TEXT("核生兽")},
            {TEXT("Shooting Plant"), TEXT("Spitball Infector"), TEXT("瘟疫吐珠")},
            {TEXT("Barrage Infector"), TEXT("Barrage Infector"), TEXT("瘟疫霰射吐珠")},
            {TEXT("Cave Leech"), TEXT("Cave Leech"), TEXT("洞穴水蛭")},
            {TEXT("Stabber Vines"), TEXT("Stabber Vines"), TEXT("穿刺藤蔓")},
            {TEXT("Stabber Vines2"), TEXT("Stabber Vines"), TEXT("穿刺藤蔓")},
            {TEXT("Stabber Vine Tentacle"), TEXT("Stabber Vines"), TEXT("穿刺藤蔓")},
            {TEXT("Pit Jaw"), TEXT("Pit Jaw"), TEXT("陷颚虫")},
            {TEXT("Bone Collector"), TEXT("Bone Collector"), TEXT("囤骨虫")},
            {TEXT("Tentacle Plant"), TEXT("Vartok Scalebramble"), TEXT("瓦托克鳞甲荆丛")},
            {TEXT("Shooting Plant Small"), TEXT("Korlok Sprout"), TEXT("科洛克新芽")},
            {TEXT("Small Shooting Plant Regen Pod"), TEXT("Korlok Healing Pod"), TEXT("科洛克治疗荚实")},
            {TEXT("Spider Spawner"), TEXT("Brood Nexus"), TEXT("异虫母巢")},
            {TEXT("Insect Swarm Spawner"), TEXT("Deeptora Honeycomb"), TEXT("雷鸣蜂巢")},
            {TEXT("Insect Swarm"), TEXT("Deeptora Swarm"), TEXT("雷鸣蜂群")},
            {TEXT("Bough Wasp Nest Small"), TEXT("Bough Wasp Nest"), TEXT("枯树蜂窝")},
            {TEXT("Bough Wasp Nest Medium"), TEXT("Bough Wasp Nest"), TEXT("枯树蜂窝")},
            {TEXT("Bough Wasp Nest Medium2"), TEXT("Bough Wasp Nest"), TEXT("枯树蜂窝")},
            {TEXT("Bough Wasp Nest Medium3"), TEXT("Bough Wasp Nest"), TEXT("枯树蜂窝")},
            {TEXT("Bough Wasp Swarm"), TEXT("Bough Wasp Swarm"), TEXT("枯树蜂群")},
            {TEXT("Glyphid Stinger"), TEXT("Stingtail"), TEXT("蛭尾异虫")},
            {TEXT("Glyphid Hoarder"), TEXT("Huuli Hoarder"), TEXT("嗜矿异虫")},
            {TEXT("Jelly Breeder Normal"), TEXT("Naedocyte Breeder"), TEXT("纳多赛特饲育水母")},
            {TEXT("Jelly Breeder Rockpox Plague"), TEXT("Rockpox Breeder"), TEXT("岩痘纳多赛特饲育水母")},
            {TEXT("Jelly Swarmer"), TEXT("Naedocyte Shocker"), TEXT("纳多赛特电胞水母")},
            {TEXT("Jelly Spawn Child"), TEXT("Naedocyte Hatchling"), TEXT("纳多赛特水母幼体")},
            {TEXT("Glyphid Exploding Rockpox Plague"), TEXT("Rockpox Exploder"), TEXT("岩痘自爆异虫")},
            {TEXT("Bomber Rockpox Plague"), TEXT("Rockpox Goo Bomber"), TEXT("岩痘黏液轰炸蝇")},
            {TEXT("Plague Larva"), TEXT("Rockpox Larva"), TEXT("岩痘幼虫")},
            {TEXT("Walking Plagueheart"), TEXT("Lithophage Corruptor"), TEXT("噬岩腐化者")},
            {TEXT("Parasite"), TEXT("Xynarch Charge-Sucker"), TEXT("赛伊纳奇电噬吸虫")},
            {TEXT("Crawler"), TEXT("Core Spawn Crawler"), TEXT("匍行核生兽")},
            {TEXT("Facility Turret Burst"), TEXT("Burst Turret"), TEXT("连射炮塔")},
            {TEXT("Facility Turret Sniper"), TEXT("Sniper Turret"), TEXT("狙击炮塔")},
            {TEXT("Facility Turret Barrier"), TEXT("Repulsion Turret"), TEXT("推斥炮塔")},
            {TEXT("Facility Caretaker"), TEXT("Caretaker"), TEXT("看守者")},
            {TEXT("Shredder"), TEXT("Shredder"), TEXT("粉碎者")},
            {TEXT("Prospector"), TEXT("Prospector Drone"), TEXT("勘探者无人机")},
            {TEXT("Terminator"), TEXT("Nemesis"), TEXT("深渊复仇者")},
            {TEXT("Patrol Bot Caretaker"), TEXT("Patrol Bot"), TEXT("巡逻机器人")},
            {TEXT("Tentacle Node"), TEXT("Scalebramble"), TEXT("瓦托克鳞荆结节")},
            {TEXT("Hydra Weed Core"), TEXT("Korlok Heart"), TEXT("科洛克王草")},
            {TEXT("Infected Mule"), TEXT("BET-C"), TEXT("BET-C")},
            {TEXT("Patrol Bot"), TEXT("Patrol Bot"), TEXT("巡逻机器人")},
            {TEXT("Shark"), TEXT("Nayaka Trawler"), TEXT("纳亚卡鲨虫")},
            {TEXT("Woodlouse"), TEXT("Shellback"), TEXT("丘罗那地虱")},
            {TEXT("Woodlouse Youngling"), TEXT("Youngling"), TEXT("地虱幼体")}
        };
        for (const auto& Item : Enemies)
            G.If(EqualText(G, Key, Item[0]), [&] { G.Return(LocalText(G, Item[1], Item[2])); });
    });
    G.If(Not(G, G.Get(TEXT("Chinese"))), [&] { G.Return(Key); });
    // Some source fallbacks also use the cleaned damage class.
    const TCHAR* const Names[][2] = {
        {Unknown, TEXT("未归因")}, {TEXT("Self damage"), TEXT("自身伤害")}, {TEXT("Friendly fire"), TEXT("队友误伤")},
        {TEXT("Kinetic"), TEXT("动能")}, {TEXT("Physical"), TEXT("物理")}, {TEXT("Piercing"), TEXT("穿刺")},
        {TEXT("Poison"), TEXT("中毒")}, {TEXT("Burn"), TEXT("燃烧")}, {TEXT("Heat"), TEXT("高温")},
        {TEXT("Fire"), TEXT("火焰")}, {TEXT("Electric"), TEXT("电击")}, {TEXT("Electricity"), TEXT("电流")},
        {TEXT("Cold"), TEXT("寒冷")}, {TEXT("Ice"), TEXT("冰霜")}, {TEXT("Freezing"), TEXT("冰冻")},
        {TEXT("Radiation"), TEXT("辐射")}, {TEXT("Corrosive"), TEXT("腐蚀")}, {TEXT("No Oxygen"), TEXT("缺氧")},
        {TEXT("Explosive"), TEXT("爆炸")}, {TEXT("Explosion"), TEXT("爆炸冲击")}, {TEXT("Event Explosion"), TEXT("事件爆炸")},
        {TEXT("Falling"), TEXT("坠落")}, {TEXT("Fall damage"), TEXT("坠落伤害")}, {TEXT("Infectious"), TEXT("感染")},
        {TEXT("Disintegrate"), TEXT("瓦解")}, {TEXT("Lithofoam"), TEXT("清岩泡沫")}, {TEXT("Thorns"), TEXT("荆棘")},
        {TEXT("Vampire"), TEXT("吸血鬼")}, {TEXT("Challenge"), TEXT("挑战")},
        {TEXT("Glyphid Grunt"), TEXT("战士异虫")}, {TEXT("Glyphid Guard"), TEXT("护卫异虫")},
        {TEXT("Glyphid Slasher"), TEXT("刀锋异虫")}, {TEXT("Glyphid Praetorian"), TEXT("禁卫异虫")},
        {TEXT("Glyphid Oppressor"), TEXT("暴君异虫")}, {TEXT("Glyphid Exploder"), TEXT("自爆异虫")},
        {TEXT("Glyphid Warden"), TEXT("异虫典狱长")}, {TEXT("Glyphid Swarmer"), TEXT("蜂拥异虫")},
        {TEXT("Glyphid Spawn"), TEXT("异虫幼虫")}, {TEXT("Glyphid Stalker"), TEXT("潜影异虫")}
    };
    for (const auto& Pair : Names)
        G.If(EqualText(G, Key, Pair[0]), [&] { G.Return(Pair[1]); });
    G.Return(Key);
}

// Explicitly pass the axis because a pinned filter belongs to the opposite axis.
Pin* RecapName(FRecapGraph& G, Pin* Key, FRecapArg Types)
{
    return Port(G.Local(TEXT("TranslateName"), {{TEXT("RawName"), Key}, {TEXT("IsType"), Types}}), TEXT("Result"));
}
