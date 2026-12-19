// Bind original, tintable shapes from Draw-Badges.ps1 to source labels.
// The game keeps separate damage records and colors for each variant.

// Match the 24-point cells drawn by Draw-Badges.ps1.
constexpr int32 BadgeColumns = 5;
// Keep the row count in sync with the packed texture.
constexpr int32 BadgeRows = 5;
// Slate units per badge before rasterization.
constexpr int32 BadgeSide = 24;

// Store the atlas views after the final compile, which would otherwise replace the defaults.
void SaveBadges(UBlueprint* BP, UTexture2D* Atlas)
{
    UClass* Class = BP->GeneratedClass;
    auto* Defaults = Class->GetDefaultObject();
    auto* Names = FindFProperty<FArrayProperty>(Class, TEXT("BadgeKeys"))->ContainerPtrToValuePtr<TArray<FString>>(Defaults);
    auto* Art = FindFProperty<FArrayProperty>(Class, TEXT("BadgeArt"))->ContainerPtrToValuePtr<TArray<FSlateBrush>>(Defaults);
    auto* Slots = FindFProperty<FArrayProperty>(Class, TEXT("BadgeSlots"))->ContainerPtrToValuePtr<TArray<int32>>(Defaults);
    Slots->Reset();
    Names->Reset();
    Art->Reset();

    // Keep fallback brushes outside the source dictionary so no player name can match them.
    const auto CellBrush = [&](int32 Slot) {
        const FVector2D Cell(Slot % BadgeColumns, Slot / BadgeColumns);
        const FVector2D Grid(BadgeColumns, BadgeRows);
        FSlateBrush Brush;
        Brush.SetResourceObject(Atlas);
        Brush.SetUVRegion(FBox2D(Cell / Grid, (Cell + FVector2D(1.f, 1.f)) / Grid));
        return Brush;
    };
    *FindFProperty<FStructProperty>(Class, TEXT("MissingArt"))->ContainerPtrToValuePtr<FSlateBrush>(Defaults) = CellBrush(19);
    *FindFProperty<FStructProperty>(Class, TEXT("GroupArt"))->ContainerPtrToValuePtr<FSlateBrush>(Defaults) = CellBrush(21);
    // Only the artwork is shared. Do not normalize source keys used by the mission ledger.
    const auto Badge = [&](int32 Slot, std::initializer_list<const TCHAR*> Keys) {
        const FSlateBrush Brush = CellBrush(Slot);
        for (const auto* Key : Keys)
        {
            Slots->Add(Slot);
            Names->Add(Key);
            Art->Add(Brush);
        }
    };
    // Match complete cleaned class names before localization. Most elites already use the base class.
    Badge(0, {TEXT("Glyphid Grunt"), TEXT("Glyphid Grunt Ice"), TEXT("Glyphid Grunt Radioactive"), TEXT("Glyphid Grunt Rock")});
    Badge(1, {TEXT("Glyphid Slasher"), TEXT("Glyphid Grunt Attacker Ice"), TEXT("Glyphid Grunt Attacker Radioactive"),
        TEXT("Glyphid Grunt Attacker Elite"), TEXT("Glyphid Slasher Elite"), TEXT("Elite Glyphid Slasher")});
    Badge(2, {TEXT("Glyphid Guard"), TEXT("Glyphid Grunt Guard Ice"), TEXT("Glyphid Grunt Guard Radioactive")});
    Badge(4, {TEXT("Glyphid Praetorian"), TEXT("Glyphid Tank Ice"), TEXT("Glyphid Tank Radioactive"),
        TEXT("Glyphid Tank Rock"), TEXT("Glyphid Tank Amber")});
    Badge(5, {TEXT("Glyphid Oppressor")});
    Badge(6, {TEXT("Glyphid Warden")});
    Badge(7, {TEXT("Glyphid Stalker")});
    Badge(8, {TEXT("Glyphid Exploder"), TEXT("Glyphid Exploding Radioactive"),
        TEXT("Glyphid Exploding Warning"), TEXT("Glyphid Exploding Warning Radioactive")});
    Badge(9, {TEXT("Glyphid Exploder Tank"), TEXT("Glyphid Exploder Tank King"), TEXT("Glyphid Exploder Tank Ghost")});
    Badge(10, {TEXT("Glyphid Rapid Shooter"), TEXT("Glyphid Rapid Shooter Elite")});
    Badge(11, {TEXT("Glyphid Tank Boss"), TEXT("Glyphid Boss Heavy"), TEXT("Glyphid Boss Twin A"), TEXT("Glyphid Boss Twin B")});
    Badge(12, {TEXT("Mactera Shooter Normal"), TEXT("Mactera Shooter Heavy Veteran"), TEXT("Mactera Amber")});
    Badge(13, {TEXT("Grabber")});
    Badge(14, {TEXT("Bomber"), TEXT("Bomber Child"), TEXT("Bomber Fire"), TEXT("Bomber Ice")});
    Badge(15, {TEXT("Mactera Triple Shooter")});
    // The game's Spitter class fires webs. Shooter is the acid spitter.
    Badge(16, {TEXT("Glyphid Spitter")});
    Badge(17, {TEXT("Glyphid Shooter Normal"), TEXT("Glyphid Shooter Normal Elite"),
        TEXT("Glyphid Amber Shooter")});
    Badge(18, {TEXT("Glyphid Lobber")});
    Badge(20, {TEXT("Stabber Vines"), TEXT("Stabber Vines2"), TEXT("Stabber Vine Tentacle")});
    Badge(22, {TEXT("Spider Spawner")});
    Badge(23, {TEXT("Glyphid Stinger")});
    // Leave Barrage Infector on the stock family emblem.
    Badge(24, {TEXT("Shooting Plant")});
}

// Resolve each source once, using the complete raw key and keeping player names out of the art lookup.
void RememberBadge(FRecapGraph& G, Pin* Name)
{
    auto* Player = Port(G.Array(TEXT("Array_Contains"), TEXT("PlayerNames"), {{TEXT("ItemToFind"), Name}}), TEXT("ReturnValue"));
    auto* Id = Port(G.Array(TEXT("Array_Find"), TEXT("BadgeKeys"), {{TEXT("ItemToFind"), Name}}), TEXT("ReturnValue"));
    Append(G, TEXT("SourceBadges"), G.Value(Math::StaticClass(), TEXT("SelectInt"),
        {{TEXT("A"), TEXT("-1")}, {TEXT("B"), Id}, {TEXT("bPickA"), Player}}));
}

// Replace the entire brush to discard atlas coordinates when a slot switches to a stock icon.
void MakeIconPainter(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("PaintIcon"), {
        {TEXT("TargetIcon"), RecapType(K2::PC_Object, UImage::StaticClass())},
        {TEXT("Emblem"), RecapType(K2::PC_Object, UTexture2D::StaticClass())},
        {TEXT("LargeAtlas"), RecapType(K2::PC_Object, UTexture2D::StaticClass())},
        {TEXT("Tone"), RecapType(K2::PC_Struct, TBaseStructure<FLinearColor>::Get())},
        {TEXT("SlotId"), RecapType(K2::PC_Int)}, {TEXT("Side"), RecapType(K2::PC_Int)},
        {TEXT("ShowSource"), RecapType(K2::PC_Boolean)}});
    auto* Image = RecapInput(G, TEXT("TargetIcon"));
    auto* Side = RecapInput(G, TEXT("Side"));
    // Every slot is reused. Restore both scale axes even after a ceiling-mounted icon.
    const auto PaintBrush = [&](Pin* Brush, const TCHAR* ScaleX, const TCHAR* ScaleY) {
        G.Call(UImage::StaticClass(), TEXT("SetBrush"), {{TEXT("InBrush"), Brush}}, Image);
        G.Call(UImage::StaticClass(), TEXT("SetColorAndOpacity"), {{TEXT("InColorAndOpacity"), RecapInput(G, TEXT("Tone"))}}, Image);
        auto* Factor = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), ScaleX}, {TEXT("Y"), ScaleY}});
        G.Call(UWidget::StaticClass(), TEXT("SetRenderScale"), {{TEXT("Scale"), Factor}}, Image);
    };
    // Atlas cells include a transparent gutter. Enlarge the ink without moving the text.
    const auto PaintCell = [&](Pin* Brush) {
        PaintBrush(Brush, TEXT("1.14"), TEXT("1.14"));
        auto* Large = RecapInput(G, TEXT("LargeAtlas"));
        G.If(G.Valid(Large), [&] {
            G.Call(UImage::StaticClass(), TEXT("SetBrushResourceObject"), {{TEXT("ResourceObject"), Large}}, Image);
        });
        auto* Size = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), Side}, {TEXT("Y"), Side}});
        G.Call(UImage::StaticClass(), TEXT("SetBrushSize"), {{TEXT("DesiredSize"), Size}}, Image);
        G.Return();
    };
    auto* Index = RecapInput(G, TEXT("SlotId"));
    auto* Texture = RecapInput(G, TEXT("Emblem"));
    G.If(G.Calc(TEXT("Less_IntInt"), Index, TEXT("0")), [&] { PaintCell(G.Get(TEXT("GroupArt"))); });
    auto* Emblem = G.Value(UWidgetBlueprintLibrary::StaticClass(), TEXT("MakeBrushFromTexture"),
        {{TEXT("Texture"), Texture}, {TEXT("Width"), Side}, {TEXT("Height"), Side}});
    G.If(RecapInput(G, TEXT("ShowSource")), [&] {
        auto* Id = G.At(TEXT("SourceBadges"), Index);
        auto* HasArt = Port(G.Array(TEXT("Array_IsValidIndex"), TEXT("BadgeArt"), {{TEXT("IndexToTest"), Id}}), TEXT("ReturnValue"));
        G.If(HasArt, [&] { PaintCell(G.At(TEXT("BadgeArt"), Id)); });
        // Both parts hang from the ceiling. Exempt players with a matching name.
        auto* Source = G.At(TEXT("Sources"), Index);
        auto* Plant = G.Calc(TEXT("BooleanOR"), EqualText(G, Source, TEXT("Tentacle Plant")), EqualText(G, Source, TEXT("Tentacle Node")));
        auto* Jaw = EqualText(G, Source, TEXT("Pit Jaw"));
        G.If(G.Calc(TEXT("BooleanAND"), G.Calc(TEXT("BooleanOR"), Plant, Jaw), G.Valid(Texture)), [&] {
            auto* Player = Port(G.Array(TEXT("Array_Contains"), TEXT("PlayerNames"), {{TEXT("ItemToFind"), Source}}), TEXT("ReturnValue"));
            G.If(Not(G, Player), [&] {
                // The unframed campaign icon has a wide transparent margin on all sides.
                G.If(Jaw, [&] { PaintBrush(Emblem, TEXT("1.52"), TEXT("1.52")); G.Return(); });
                PaintBrush(Emblem, TEXT("1"), TEXT("-1"));
                G.Return();
            });
        });
    });
    G.If(Not(G, G.Valid(Texture)), [&] { PaintCell(G.Get(TEXT("MissingArt"))); });
    PaintBrush(Emblem, TEXT("1"), TEXT("1"));
}
