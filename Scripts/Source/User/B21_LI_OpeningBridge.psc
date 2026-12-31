ScriptName B21_LI_OpeningBridge Extends Quest
{London's opening for a character who did not take the folon.london start: an existing save, Fallout 4's own start
or any other start. Once Fallout 4's start is over (Out of Time past "left the vault"), London's opening quests that run
in its lab are completed and stopped. On the first arrival in London (the Vertibird lands in LondonWorld) the player
gets what the lab hands out and Broken Angel starts at its train crash: the film, then the talk with the Vagabonds,
which starts Charybdis and Swan & Mitre. A London-start character plays the opening and is never bridged; the quest is
RunOnce and stops once the hand-off is done.}

String LondonPlugin = "LondonWorldSpace.esm"
; BACUP's clone of London's MQ101 override, London's FOLON_MQ101 "Overture" and FOLON_MQ102 "Broken Angel".
Int LondonMQ101ID = 0xFFFFB5
Int OvertureID = 0x19ABAA
Int BrokenAngelID = 0x1B77DD
; FOLON_MQ103 "Charybdis" and Folon_GW101 "Swan & Mitre"; stage 5 is "(Optional) Visit the Vagabonds".
Int CharybdisID = 0x19FC6F
Int SwanAndMitreID = 0x1C76B4
Int SwanAndMitreVagabondsStage = 5
Int BrokenAngelTrainCrashStage = 130
Int BrokenAngelAwakeStage = 140
Int BrokenAngelLabObjective = 10
Int TimeScaleID = 0x00003A
Int LondonWorldID = 0x00E701
Int RuntimeQuestID = 0x000806
Int OutOfTimeID = 0x01CC2A
Int OutOfTimeLeftVaultStage = 10
Int SettleTimerID = 1
Float SettleSeconds = 2.0

Bool OpeningRetired = False
Bool ItemsGiven = False
Bool HandingOff = False

Function Log(String asMessage)
    Debug.Trace("[B21_LI_OpeningBridge] " + asMessage)
EndFunction

Quest Function LondonQuest(Int aiFormID)
    Return Game.GetFormFromFile(aiFormID, LondonPlugin) as Quest
EndFunction

; A StartGameEnabled quest added to an existing save starts on its load; the delay lets the load settle.
Event OnQuestInit()
    StartTimer(SettleSeconds, SettleTimerID)
EndEvent

Event OnTimer(Int aiTimerID)
    CheckFallout4Start()
EndEvent

Event Quest.OnStageSet(Quest akSender, Int auiStageID, Int auiItemID)
    CheckFallout4Start()
EndEvent

Event Quest.OnQuestShutdown(Quest akSender)
    CheckFallout4Start()
EndEvent

Event Actor.OnLocationChange(Actor akSender, Location akOldLoc, Location akNewLoc)
    If PlayerInLondon()
        HandOff()
    EndIf
EndEvent

; Overture's start-up stage runs only when London's opening is played (the folon.london start).
Bool Function LondonOpeningPlayed()
    Quest overture = LondonQuest(OvertureID)
    Return overture.IsRunning() || overture.GetStageDone(0)
EndFunction

Function CheckFallout4Start()
    If OpeningRetired
        Return
    EndIf
    If LondonOpeningPlayed()
        Log("London's opening is being played; no bridge")
        UnregisterForAllEvents()
        Stop()
        Return
    EndIf
    Quest outOfTime = Game.GetFormFromFile(OutOfTimeID, "Fallout4.esm") as Quest
    If !outOfTime.IsCompleted() && !outOfTime.GetStageDone(OutOfTimeLeftVaultStage)
        RegisterForRemoteEvent(outOfTime, "OnStageSet")
        RegisterForRemoteEvent(outOfTime, "OnQuestShutdown")
        Log("waiting for Fallout 4's start to end")
        Return
    EndIf
    OpeningRetired = True
    UnregisterForRemoteEvent(outOfTime, "OnStageSet")
    UnregisterForRemoteEvent(outOfTime, "OnQuestShutdown")
    RetireOpeningQuest(LondonMQ101ID, "London MQ101")
    RetireOpeningQuest(OvertureID, "Overture")
    If PlayerInLondon()
        HandOff()
    Else
        RegisterForRemoteEvent(Game.GetPlayer(), "OnLocationChange")
        Log("opening retired; London's story starts on the first arrival in London")
    EndIf
EndFunction

Function RetireOpeningQuest(Int aiFormID, String asName)
    Quest opening = LondonQuest(aiFormID)
    If !opening.IsCompleted()
        opening.CompleteQuest()
    EndIf
    If opening.IsRunning()
        opening.Stop()
    EndIf
    ; The spot in the street where the Vagabonds wait sets a stage of Broken Angel, which would start it from the lab.
    B21_LI_Native.NeverStart(opening)
    Log(asName + " completed=" + opening.IsCompleted() + " running=" + opening.IsRunning())
EndFunction

Bool Function PlayerInLondon()
    Return Game.GetPlayer().GetWorldSpace() == Game.GetFormFromFile(LondonWorldID, LondonPlugin) as WorldSpace
EndFunction

; Broken Angel stages 40 and 45 hand these out in the lab.
Function GiveOpeningItems()
    If ItemsGiven
        Return
    EndIf
    ItemsGiven = True
    GiveOnce(0x1E0A35, "Utility Belt")
    GiveOnce(0x1E0A39, "Torch")
EndFunction

Function GiveOnce(Int aiFormID, String asName)
    Form item = Game.GetFormFromFile(aiFormID, LondonPlugin)
    If item != None && Game.GetPlayer().GetItemCount(item) == 0
        Game.GetPlayer().AddItem(item, 1, False)
        Log("gave " + asName)
    EndIf
EndFunction

; Broken Angel stage 130 moves the Vagabonds to the crash site before it hands over to Swan & Mitre.
Function PlaceVagabonds()
    PlaceVagabond(0x2DCDDC, 0x1C6C68, "Gaunt")
    PlaceVagabond(0x2DCDDD, 0x1C6C67, "Johnny Shrapnel")
    PlaceVagabond(0x2DCDDE, 0x1C6C69, "Winston")
EndFunction

Function PlaceVagabond(Int aiActorID, Int aiMarkerID, String asName)
    Actor vagabond = Game.GetFormFromFile(aiActorID, LondonPlugin) as Actor
    ObjectReference marker = Game.GetFormFromFile(aiMarkerID, LondonPlugin) as ObjectReference
    If vagabond == None || marker == None
        Log(asName + " or the crash-site marker is missing")
        Return
    EndIf
    If vagabond.IsDisabled()
        vagabond.Enable()
    EndIf
    vagabond.MoveTo(marker)
    vagabond.EvaluatePackage()
EndFunction

; Saves from before the opening was locked: Broken Angel is over, or it started in the street and took the controls away.
; Its last stage gives them back. Past stage 130 (the train crash) the player went on with it, so it is left alone.
Function CloseRetiredOpening()
    Quest brokenAngel = LondonQuest(BrokenAngelID)
    If brokenAngel == None || LondonOpeningPlayed() || brokenAngel.GetStageDone(BrokenAngelTrainCrashStage)
        Return
    EndIf
    Bool startedInTheStreet = brokenAngel.IsRunning()
    If !startedInTheStreet && !brokenAngel.IsCompleted()
        Return
    EndIf
    RetireOpeningQuest(BrokenAngelID, "Broken Angel")
    If startedInTheStreet && LondonQuest(SwanAndMitreID).GetCurrentStageID() <= SwanAndMitreVagabondsStage
        PlaceVagabonds()
    EndIf
EndFunction

Bool Function PlayTrainCrash()
    Quest brokenAngel = LondonQuest(BrokenAngelID)
    Quest swanAndMitre = LondonQuest(SwanAndMitreID)
    If swanAndMitre.IsRunning() || swanAndMitre.IsCompleted()
        Return False
    EndIf
    ; A flown vertibird reaches London with the player still in its seat.
    While Game.GetPlayer().GetSitState() != 0
        Utility.Wait(SettleSeconds)
    EndWhile
    GlobalVariable timeScale = Game.GetFormFromFile(TimeScaleID, "Fallout4.esm") as GlobalVariable
    Float playersTimeScale = timeScale.GetValue()
    ; Saves from before arrivals played the crash have it completed and locked.
    If brokenAngel.IsCompleted()
        brokenAngel.Reset()
    EndIf
    B21_LI_Native.AllowStart(brokenAngel)
    If !brokenAngel.Start()
        Log("Broken Angel did not start")
        Return False
    EndIf
    ; Its start-up stage sends the Vagabonds to the lab; the crash stage has to move them after that.
    Utility.Wait(SettleSeconds)
    brokenAngel.SetStage(BrokenAngelTrainCrashStage)
    While !brokenAngel.GetStageDone(BrokenAngelAwakeStage)
        Utility.Wait(1.0)
    EndWhile
    ; The start-up stage leaves the menus locked and the lab's objective open until the player gets out of the lab.
    InputEnableLayer controls = brokenAngel.CastAs("FOLON_MQ:folon_mq102script").GetPropertyValue("MQ102EnableLayer") as InputEnableLayer
    controls.EnablePlayerControls()
    controls.EnableSprinting(True)
    brokenAngel.SetObjectiveDisplayed(BrokenAngelLabObjective, False)
    brokenAngel.SetActive()
    timeScale.SetValue(playersTimeScale)
    Log("Broken Angel plays from the train crash")
    Return True
EndFunction

Function HandOff()
    If HandingOff
        Return
    EndIf
    HandingOff = True
    ; Each item opens Fallout 4's inspect screen, so they come after the film.
    If PlayTrainCrash()
        GiveOpeningItems()
        UnregisterForAllEvents()
        Stop()
    Else
        GiveOpeningItems()
        RetireOpeningQuest(BrokenAngelID, "Broken Angel")
        StartAfterCrash()
    EndIf
    HandingOff = False
EndFunction

; Broken Angel stage 155: Charybdis and Swan & Mitre at stage 5. Retried on the next location change until both run.
Function StartAfterCrash()
    GiveOnce(0x2D372B, "Balisong")
    (Game.GetFormFromFile(RuntimeQuestID, "B21_LondonImmigration.esp") as B21_LI_Runtime).StartRadioStations()
    Quest charybdis = LondonQuest(CharybdisID)
    If !charybdis.IsRunning() && !charybdis.IsCompleted()
        Log("Charybdis started=" + charybdis.Start())
        charybdis.SetActive()
    EndIf
    Quest swanAndMitre = LondonQuest(SwanAndMitreID)
    If !swanAndMitre.IsRunning() && !swanAndMitre.IsCompleted()
        PlaceVagabonds()
        Log("Swan & Mitre started=" + swanAndMitre.Start())
        If swanAndMitre.IsRunning()
            swanAndMitre.SetStage(SwanAndMitreVagabondsStage)
        EndIf
    EndIf
    Bool charybdisReady = charybdis.IsRunning() || charybdis.IsCompleted()
    Bool swanAndMitreReady = swanAndMitre.IsRunning() || swanAndMitre.IsCompleted()
    If charybdisReady && swanAndMitreReady
        UnregisterForAllEvents()
        Log("London's story handed off")
        Stop()
    Else
        RegisterForRemoteEvent(Game.GetPlayer(), "OnLocationChange")
        Log("hand-off incomplete (Charybdis=" + charybdisReady + ", Swan & Mitre=" + swanAndMitreReady + "); retrying on the next location change")
    EndIf
EndFunction
