// Optional Mod Hub integration. No interface type is referenced by the standalone HUD or its two entry points.

// Only these assets implement the optional interfaces.
const TCHAR* const HubActorPath = TEXT("/Game/DownedRecapPak/BP_RecapHub");
const TCHAR* const MissionPath = TEXT("/Game/DownedRecapPak/WBP_MissionPage");
const TCHAR* const OptionsPath = TEXT("/Game/DownedRecapPak/WBP_OptionsPage");

// Transfer a widget without rebuilding its controls, delegates or data model.
void MoveInto(FRecapGraph& G, Pin* Item, Pin* Dock)
{
    G.Call(UWidget::StaticClass(), TEXT("RemoveFromParent"), {}, Item);
    G.Call(UContentWidget::StaticClass(), TEXT("SetContent"), {{TEXT("Content"), Item}}, Dock);
}

// Space Rig mode has the same three stored values as the standalone cycle button.
void HubChoices(UBlueprint* BP)
{
    for (bool Types : {false, true})
    {
        const auto Field = [Types](const TCHAR* Name) { return HubField(Types, Name); };
        auto Fold = RecapFunction(BP, *Field(TEXT("FoldHubRows")));
        Fold.Set(*Field(TEXT("HubAll")), TEXT("false"));
        Fold.Set(*Field(TEXT("HubOffset")), TEXT("0"));
        Fold.Local(TEXT("RankHubSources"));

        auto Scroll = RecapFunction(BP, *Field(TEXT("ScrollHubRows")), {{TEXT("Value"), RecapType(K2::PC_Float)}});
        auto* At = Scroll.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), RecapInput(Scroll, TEXT("Value")));
        auto* Index = Scroll.Calc(TEXT("Round"), Scroll.Calc(TEXT("Multiply_FloatFloat"), At, LastHubOffset(Scroll, Types)));
        Scroll.If(Scroll.Calc(TEXT("NotEqual_IntInt"), Index, Scroll.Get(*Field(TEXT("HubOffset")))), [&] {
            Scroll.Set(*Field(TEXT("HubOffset")), Index);
            Scroll.Local(*Field(TEXT("RefreshHubRows")));
        });
        for (int i = 0; i < DetailRows; ++i)
        {
            auto G = RecapFunction(BP, *RowName(TEXT("HubRowClick"), i + (Types ? DetailRows : 0)));
            auto* Position = G.Calc(TEXT("Add_IntInt"), G.Get(*Field(TEXT("HubOffset"))), FString::FromInt(i));
            G.If(G.Calc(TEXT("GreaterEqual_IntInt"), Position, G.Length(*Field(TEXT("HubOrder")))), [&] { G.Return(); });
            auto* Id = G.At(*Field(TEXT("HubOrder")), Position);
            if (i == DetailRows - 1)
            {
                G.If(G.Calc(TEXT("Less_IntInt"), Id, TEXT("0")), [&] {
                    G.Set(*Field(TEXT("HubAll")), TEXT("true"));
                    G.Set(*Field(TEXT("HubOffset")), FString::FromInt(DetailRows - 1));
                    G.Local(TEXT("RankHubSources"));
                    G.Return();
                });
            }
            G.If(G.Get(TEXT("Drilling")), [&] {
                G.Set(TEXT("Drilling"), TEXT("false"));
                G.Set(TEXT("ByKind"), Not(G, G.Get(TEXT("ByKind"))));
            }, [&] {
                G.Set(TEXT("FilterId"), Id);
                G.Set(TEXT("FocusName"), G.At(Types ? TEXT("Kinds") : TEXT("Sources"), Id));
                G.Set(TEXT("Drilling"), TEXT("true"));
                G.Set(TEXT("ByKind"), Types ? TEXT("false") : TEXT("true"));
            });
            G.Set(TEXT("HubOffset"), TEXT("0"));
            G.Set(TEXT("TypeHubOffset"), TEXT("0"));
            G.Set(TEXT("WaveReady"), TEXT("false"));
            G.Local(TEXT("RenderRecap"));
        }
    }
    for (bool Size : {true, false})
    {
        auto G = RecapFunction(BP, Size ? TEXT("IncreaseHubScale") : TEXT("IncreaseHubOpacity"));
        auto* Mode = Size ? TEXT("ScaleMode") : TEXT("FadeMode");
        // The original cycle goes 100 -> 85 -> 110 (or 70). Traverse it backwards for the right arrow.
        G.Set(Mode, G.Calc(TEXT("Percent_IntInt"), G.Calc(TEXT("Add_IntInt"), G.Get(Mode), TEXT("2")), TEXT("3")));
        G.Local(TEXT("PositionPanel"));
        G.Local(TEXT("SavePrefs"));
    }
    for (int i = 0; i < 3; ++i)
    {
        auto G = RecapFunction(BP, *RowName(TEXT("ChooseRig"), i));
        G.Set(TEXT("RigMode"), FString::FromInt(i));
        G.Local(TEXT("RefreshTab"));
        G.Local(TEXT("KeyLabels"));
        G.Local(TEXT("PositionPanel"));
        G.Local(TEXT("SavePrefs"));
    }
}

// The screen has no framework imports or duplicate history. Bind directly to the existing handlers once.
void EnsureScreen(FRecapGraph& G)
{
    G.If(Not(G, G.Valid(G.Get(TEXT("HubScreen")))), [&] {
        auto* Create = G.Call(UWidgetBlueprintLibrary::StaticClass(), TEXT("Create"),
                              {{TEXT("OwningPlayer"), G.Value(UUserWidget::StaticClass(), TEXT("GetOwningPlayer"), {}, G.Self())}});
        Port(Create, TEXT("WidgetType"))->DefaultObject = ScreenClass;
        G.Set(TEXT("HubScreen"), G.Cast(Port(Create, TEXT("ReturnValue")), ScreenClass));
        G.If(Not(G, G.Valid(G.Get(TEXT("HubScreen")))), [&] { G.Return(); });
        const auto Click = [&](const TCHAR* Id, const TCHAR* Action) {
            BindControl(G, Id, Action, UButton::StaticClass(), TEXT("OnClicked"), true);
        };
        for (int i = 0; i < DetailRows * 2; ++i)
            Click(*RowName(TEXT("Drill"), i), *RowName(TEXT("HubRowClick"), i));
        Click(TEXT("SaveCard"), TEXT("SaveMissionCard"));
        for (bool Types : {false, true})
        {
            Click(*HubField(Types, TEXT("CollapseList")), *HubField(Types, TEXT("FoldHubRows")));
            BindControl(G, *HubField(Types, TEXT("ListScroll")), *HubField(Types, TEXT("ScrollHubRows")),
                        USlider::StaticClass(), TEXT("OnValueChanged"), true);
        }
        Click(TEXT("ModeButton"), TEXT("ToggleMode"));
        Click(TEXT("ReturnFilter"), TEXT("ToggleMode"));
        Click(TEXT("ReviewToggle"), TEXT("ToggleTimeline"));
        Click(TEXT("Short"), TEXT("ShortRange"));
        Click(TEXT("Wide"), TEXT("WideRange"));
        Click(TEXT("All"), TEXT("AllRange"));
        Click(TEXT("ResetButton"), TEXT("ResetRange"));
        Click(TEXT("Older"), TEXT("OlderDown"));
        Click(TEXT("Newer"), TEXT("NewerDown"));
        Click(TEXT("LifeButton"), TEXT("ShowLife"));
        Click(TEXT("AutoButton"), TEXT("AutoFight"));
        Click(TEXT("ChartButton"), TEXT("ToggleChart"));
        Click(TEXT("PeakButton"), TEXT("ShowMoment"));
        Click(TEXT("PlayButton"), TEXT("TogglePlay"));
        Click(TEXT("RateButton"), TEXT("ChangeRate"));
        Click(TEXT("MoveHud"), TEXT("GrabPanel"));
        Click(TEXT("DockHud"), TEXT("ChangeDockHud"));
        Click(TEXT("PrevScaleHud"), TEXT("ChangeScaleHud"));
        Click(TEXT("PrevFadeHud"), TEXT("ChangeFadeHud"));
        Click(TEXT("PrevToneHud"), TEXT("ChangeToneHud"));
        Click(TEXT("ScaleHud"), TEXT("IncreaseHubScale"));
        Click(TEXT("FadeHud"), TEXT("IncreaseHubOpacity"));
        Click(TEXT("ToneHud"), TEXT("ChangeToneHud"));
        Click(TEXT("ResetKeys"), TEXT("DefaultKeys"));
        for (int i = 0; i < 3; ++i)
            Click(*RowName(TEXT("Choice"), i), *RowName(TEXT("ChooseRig"), i));
        BindControl(G, TEXT("OpenPicker"), TEXT("SetHotKey"), UInputKeySelector::StaticClass(), TEXT("OnKeySelected"), true);
        BindControl(G, TEXT("HoldPicker"), TEXT("SetInteractKey"), UInputKeySelector::StaticClass(), TEXT("OnKeySelected"), true);
    });
}

void EmbedReview(UBlueprint* BP)
{
    for (bool Review : {true, false})
    {
        auto Open = RecapFunction(BP, Review ? TEXT("EmbedArchive") : TEXT("EmbedOptions"),
                                  {{TEXT("Dock"), RecapType(K2::PC_Object, USizeBox::StaticClass())}});
        auto Close = RecapFunction(BP, Review ? TEXT("DetachArchive") : TEXT("DetachOptions"));
        Open.If(Open.Get(TEXT("HubActive")), [&] { Open.Return(); });
        EnsureScreen(Open);
        Open.Set(TEXT("HubActive"), TEXT("true"));
        Open.Set(TEXT("HubReview"), Review ? TEXT("true") : TEXT("false"));
        Open.Local(TEXT("RefreshTab"));
        Open.Set(TEXT("Chinese"), UsesChinese(Open));
        auto* Dock = RecapInput(Open, TEXT("Dock"));
        ScreenShow(Open, TEXT("MissionBody"), Review ? TEXT("SelfHitTestInvisible") : TEXT("Collapsed"));
        ScreenShow(Open, TEXT("SettingsBody"), Review ? TEXT("Collapsed") : TEXT("SelfHitTestInvisible"));
        auto* Matching = Close.Calc(TEXT("EqualEqual_BoolBool"), Close.Get(TEXT("HubReview")), Review ? TEXT("true") : TEXT("false"));
        Close.If(Not(Close, Close.Calc(TEXT("BooleanAND"), Close.Get(TEXT("HubActive")), Matching)), [&] { Close.Return(); });
        if (Review)
        {
            Open.Set(TEXT("ShareDock"), Dock);
            Open.Local(TEXT("RefreshShare"));
            Close.Set(TEXT("ShareDock"), TEXT(""));
            ScreenShow(Close, TEXT("ShareGroup"), TEXT("Collapsed"));
            HideReview(Open);
            Open.Set(TEXT("PaletteReady"), TEXT("false"));
            for (bool Types : {false, true})
            {
                Open.Set(*HubField(Types, TEXT("HubOffset")), TEXT("0"));
                Open.Set(*HubField(Types, TEXT("HubAll")), TEXT("false"));
            }
            MoveInto(Open, Open.Self(), Dock);
            MoveInto(Open, Open.Get(TEXT("HubScreen")), Open.Get(TEXT("Spread")));
            MoveInto(Open, Open.Get(TEXT("PlotLayer")), ScreenItem(Open, TEXT("ChartDock")));
            Visible(Open, TEXT("Spread"), true, true);
            Open.Set(TEXT("Browsing"), TEXT("true"));
            Open.Set(TEXT("Expanded"), TEXT("true"));
            Open.Set(TEXT("TimelineOpen"), TEXT("false"));
            StartReview(Open);
            HideReview(Close);
            Visible(Close, TEXT("Spread"), false);
            MoveInto(Close, Close.Get(TEXT("PlotLayer")), Close.Get(TEXT("PlotBed")));
            Close.Call(UWidget::StaticClass(), TEXT("RemoveFromParent"), {}, Close.Self());
        }
        else
        {
            Open.Set(TEXT("Playing"), TEXT("false"));
            Open.Set(TEXT("DragHud"), TEXT("false"));
            MoveInto(Open, Open.Get(TEXT("HubScreen")), Dock);
            Open.Local(TEXT("PositionPanel"));
            Open.Local(TEXT("KeyLabels"));
            Visible(Open, TEXT("RecapPanel"), false);
            Close.Set(TEXT("ShowPrefs"), TEXT("false"));
        }
        Close.Call(UWidget::StaticClass(), TEXT("RemoveFromParent"), {}, Close.Get(TEXT("HubScreen")));
        Close.Set(TEXT("HubActive"), TEXT("false"));
        Close.Set(TEXT("HubReview"), TEXT("false"));
        Close.Local(TEXT("RefreshTab"));
        if (!Review)
            Close.If(Close.Calc(TEXT("BooleanOR"), Close.Get(TEXT("Displayed")), Close.Get(TEXT("Browsing"))),
                     [&] { Close.Local(TEXT("RenderRecap")); });
    }
}

// Obtain the editor's copy of a public interface without packaging it.
UClass* HubInterface(const TCHAR* Name)
{
    auto* Class = LoadClass<UInterface>(nullptr, *FString::Printf(TEXT("/Game/_ModHub/%s.%s_C"), Name, Name));
    check(Class);
    return Class;
}

// Locate the result node created when implementing an interface.
UK2Node_FunctionResult* HubResult(UBlueprint* BP, const TCHAR* Name)
{
    for (const auto& Interface : BP->ImplementedInterfaces)
        for (auto* Graph : Interface.Graphs)
            if (Graph->GetFName() == FName(Name))
            {
                TArray<UK2Node_FunctionResult*> Results;
                Graph->GetNodesOfClass(Results);
                return Results[0];
            }
    checkNoEntry();
    return nullptr;
}

// The Hub owns the tab label and mouse focus. Scale to the page itself, not the game viewport.
UClass* MakeHubPage(UClass* Widget, bool Review)
{
    const TCHAR* Path = Review ? MissionPath : OptionsPath;
    auto* BP = CastChecked<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UUserWidget::StaticClass(),
        CreatePackage(Path), FName(*FPackageName::GetLongPackageAssetName(Path)), BPTYPE_Normal,
        UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
    auto* Interface = HubInterface(TEXT("IHubPageWidget"));
    check(FBlueprintEditorUtils::ImplementNewInterface(BP, Interface->GetFName()));
    check(FBlueprintEditorUtils::AddMemberVariable(BP, TEXT("SourceView"), RecapType(K2::PC_Object, Widget)));
    GetDefault<K2>()->TrySetDefaultText(*Port(HubResult(BP, TEXT("GetPageInfo")), TEXT("PageName")),
        FText::FromString(Review ? TEXT("Last Mission") : TEXT("Settings")));
    Port(HubResult(BP, TEXT("GetContainerMode")), TEXT("bStretchToContainer"))->DefaultValue = TEXT("true");
    auto* Tree = BP->WidgetTree;
    auto* Dock = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PageDock"));
    Dock->bIsVariable = true;
    Tree->RootWidget = Dock;
    CompileRecap(BP);
    auto Open = Override(BP, Interface, TEXT("HubPageOpened"));
    Open.If(Open.Valid(Open.Get(TEXT("SourceView"))), [&] {
        Open.Call(Widget, Review ? TEXT("EmbedArchive") : TEXT("EmbedOptions"), {{TEXT("Dock"), Open.Get(TEXT("PageDock"))}}, Open.Get(TEXT("SourceView")));
    });
    for (bool Destroy : {false,true})
    {
        auto Close = Override(BP, Destroy ? UUserWidget::StaticClass() : Interface, Destroy ? TEXT("Destruct") : TEXT("HubPageClosed"));
        Close.If(Close.Valid(Close.Get(TEXT("SourceView"))), [&] {
            Close.Call(Widget, Review ? TEXT("DetachArchive") : TEXT("DetachOptions"), {}, Close.Get(TEXT("SourceView")));
        });
    }
    CompileRecap(BP);
    SaveBlueprint(BP, Path);
    return BP->GeneratedClass;
}

// Load by string to keep the interface-dependent packages out of the two loader import tables.
Pin* LoadHubActor(FRecapGraph& G, const TCHAR* Path)
{
    auto* SoftPath = G.Value(System::StaticClass(), TEXT("MakeSoftClassPath"), {{TEXT("PathString"), Path}});
    auto* Ref = G.Value(System::StaticClass(), TEXT("Conv_SoftClassPathToSoftClassRef"), {{TEXT("SoftClassPath"), SoftPath}});
    auto* Loaded = G.Value(System::StaticClass(), TEXT("LoadClassAsset_Blocking"), {{TEXT("AssetClass"), Ref}});
    auto* Class = G.Add<UK2Node_ClassDynamicCast>();
    Class->TargetType = AActor::StaticClass();
    Class->SetPurity(true);
    Class->AllocateDefaultPins();
    Link(Loaded, Class->GetCastSourcePin());
    return Class->GetCastResultPin();
}

// Both managers discover the same IHubMod. Only Mod Hub needs an explicit refresh.
void RegisterRecapPages(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RegisterRecapPages"));
    G.If(G.Valid(G.Get(TEXT("Registrar"))), [&] { G.Return(); });
    auto* Type = LoadHubActor(G, TEXT("/Game/DownedRecapPak/BP_RecapHub.BP_RecapHub_C"));
    G.If(Not(G, G.Value(System::StaticClass(), TEXT("IsValidClass"), {{TEXT("Class"), Type}})), [&] { G.Return(); });
    auto* Transform = G.Value(Math::StaticClass(), TEXT("MakeTransform"));
    auto* Spawn = G.Value(Gameplay::StaticClass(), TEXT("BeginDeferredActorSpawnFromClass"),
        {{TEXT("ActorClass"), Type}, {TEXT("SpawnTransform"), Transform}, {TEXT("CollisionHandlingOverride"), TEXT("AlwaysSpawn")}, {TEXT("Owner"), G.Self()}});
    G.If(G.Valid(Spawn), [&] {
        G.Call(Gameplay::StaticClass(), TEXT("FinishSpawningActor"), {{TEXT("Actor"), Spawn}, {TEXT("SpawnTransform"), Transform}});
        G.Set(TEXT("Registrar"), Spawn);
    });
}

void HubDiscovery(UBlueprint* BP)
{
    RegisterRecapPages(BP);
    auto G = RecapFunction(BP, TEXT("FindRecapHub"));
    auto* Hub = G.Value(Gameplay::StaticClass(), TEXT("GetActorOfClass"), {{TEXT("ActorClass"), G.Get(TEXT("HubClass"))}});
    G.If(Not(G, G.Valid(Hub)), [&] { G.Return(); });
    G.If(Not(G, G.Valid(G.Get(TEXT("RecapView")))), [&] { G.Return(); });
    G.Call(System::StaticClass(), TEXT("K2_ClearTimer"), {{TEXT("Object"), G.Self()}, {TEXT("FunctionName"), TEXT("FindRecapHub")}});
    G.Local(TEXT("RegisterRecapPages"));
    for (bool Refresh : {false,true})
        G.Call(System::StaticClass(), TEXT("K2_SetTimer"), {{TEXT("Object"), Hub}, {TEXT("FunctionName"), Refresh ? TEXT("RefreshPages") : TEXT("SearchForMods")},
            {TEXT("Time"), Refresh ? TEXT(".15") : TEXT(".05")}});
}

// Return the same pages to each Hub refresh. Only the rig with a valid archive offers Last Mission.
void MakeRegistrar(UClass* Widget, UClass* Cave, UClass* Rig)
{
    auto* Review = MakeHubPage(Widget, true);
    auto* Options = MakeHubPage(Widget, false);
    auto* BP = FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(), CreatePackage(HubActorPath),
        TEXT("BP_RecapHub"), BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass());
    check(FBlueprintEditorUtils::ImplementNewInterface(BP, HubInterface(TEXT("IHubMod"))->GetFName()));
    auto* Result = HubResult(BP, TEXT("GetModPages"));
    auto* List = Port(Result, TEXT("HubPages"));
    check(FBlueprintEditorUtils::AddMemberVariable(BP, TEXT("PageCache"), List->PinType));
    check(FBlueprintEditorUtils::AddMemberVariable(BP, TEXT("LocalView"), RecapType(K2::PC_Object, Widget)));
    auto* Info = HubResult(BP, TEXT("GetModInfo"));
    GetDefault<K2>()->TrySetDefaultText(*Port(Info, TEXT("ModName")), FText::FromString(TEXT("Damage Recap")));
    GetDefault<K2>()->TrySetDefaultText(*Port(Info, TEXT("ModAuthor")), FText::FromString(TEXT("LostPatrol")));
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    // Hub 1.2.5 queries pages lazily. Build the cache on registration so Auto needs no first click.
    auto G = Override(BP, AActor::StaticClass(), TEXT("ReceiveBeginPlay"));
    auto* Owner = G.Value(AActor::StaticClass(), TEXT("GetOwner"), {}, G.Self());
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("PageCache")), TEXT("0")), [&] {
        for (auto* Loader : {Cave, Rig})
        {
            auto* Local = G.Cast(Owner, Loader);
            G.If(G.Valid(Local), [&] { G.Set(TEXT("LocalView"), G.Get(TEXT("RecapView"), Local, Loader)); });
        }
        auto* View = G.Get(TEXT("LocalView"));
        G.If(G.Valid(View), [&] {
            const auto Page = [&](UClass* Class) {
                auto* Create = G.Call(UWidgetBlueprintLibrary::StaticClass(), TEXT("Create"),
                    {{TEXT("OwningPlayer"), G.Value(Gameplay::StaticClass(), TEXT("GetPlayerController"))}});
                Port(Create, TEXT("WidgetType"))->DefaultObject = Class;
                auto* Item = G.Cast(Port(Create, TEXT("ReturnValue")), Class);
                G.If(G.Valid(Item), [&] {
                    G.Set(TEXT("SourceView"), View, Item, Class);
                    Append(G, TEXT("PageCache"), Item);
                    if (Class == Review)
                    {
                        G.Set(TEXT("HubReady"), TEXT("true"), View, Widget);
                        G.Call(Widget, TEXT("RefreshTab"), {}, View);
                    }
                });
            };
            G.If(G.Get(TEXT("Archived"), View, Widget), [&] { Page(Review); });
            Page(Options);
        });
    });
    FRecapGraph Read{BP, Result->GetGraph(), nullptr, {}};
    Link(Read.Get(TEXT("PageCache")), List);
    CompileRecap(BP);
    SaveBlueprint(BP, HubActorPath);
}
