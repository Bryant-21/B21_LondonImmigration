ScriptName B21_LI_Runtime Extends Quest
{What London's dropped overrides of vanilla records added, applied at runtime on start-up and every load: London
factions' reactions on the vanilla side, London's affinity events on Followers, London's food types registered
with WorkshopFramework, and London's radio stations for a character who never played its opening. Every step skips what is already there. London's form-list additions are applied by the DLL.}

String LondonPlugin = "LondonWorldSpace.esm"
Int OpeningBridgeID = 0x000805
Int Neutral = 0
Int Enemy = 1
Int Ally = 2
Int Friend = 3

Function Log(String asMessage)
    Debug.Trace("[B21_LI_Runtime] " + asMessage)
EndFunction

Event OnQuestInit()
    RegisterForRemoteEvent(Game.GetPlayer(), "OnPlayerLoadGame")
    Apply()
EndEvent

Event Actor.OnPlayerLoadGame(Actor akSender)
    Apply()
EndEvent

Function Apply()
    (Game.GetFormFromFile(OpeningBridgeID, "B21_LondonImmigration.esp") as B21_LI_OpeningBridge).CloseRetiredOpening()
    StartRadioStations()
    RestartFallout4Quests()
    SendTaxCollectorHome()
    ApplyFactionRelations()
    ApplyAffinityEvents()
    RegisterFoodTypes()
EndFunction

; Broken Angel starts these when the player wakes at the train crash. The opening bridge completes it without that stage.
Function StartRadioStations()
    Quest brokenAngel = Game.GetFormFromFile(0x1B77DD, LondonPlugin) as Quest
    If brokenAngel == None || !brokenAngel.IsCompleted()
        Return
    EndIf
    StartRadioStation(0x22DA10) ; FOLON_RadioBBM
    StartRadioStation(0x23119E) ; FOLON_RadioTheMend
    StartRadioStation(0x2E02C3) ; FOLON_RadioCrystalPalace
EndFunction

Function StartRadioStation(Int aiQuestID)
    Quest station = Game.GetFormFromFile(aiQuestID, LondonPlugin) as Quest
    If station != None && !station.IsRunning()
        Log("radio station " + aiQuestID + " started=" + station.Start())
    EndIf
EndFunction

; ---- Fallout 4's quests that London stopped in saves made with earlier conversions ----

Function RestartIfStopped(String asPlugin, Int aiQuestID)
    Quest stopped = Game.GetFormFromFile(aiQuestID, asPlugin) as Quest
    If stopped != None && !stopped.IsRunning()
        Log("restarting quest " + aiQuestID + " of " + asPlugin + ": " + stopped.Start())
    EndIf
EndFunction

; A DLC's opening quest also stops when the player finishes it, so only one still on its first stage starts again.
Function RestartIfUntouched(String asPlugin, Int aiQuestID, Int aiFirstStage)
    If !Game.IsPluginInstalled(asPlugin)
        Return
    EndIf
    Quest stopped = Game.GetFormFromFile(aiQuestID, asPlugin) as Quest
    If stopped != None && !stopped.IsCompleted() && stopped.GetCurrentStageID() <= aiFirstStage
        RestartIfStopped(asPlugin, aiQuestID)
    EndIf
EndFunction

Function RestartFallout4Quests()
    RestartIfStopped("Fallout4.esm", 0x0179EF) ; DialogueGenericPlayer
    RestartIfStopped("Fallout4.esm", 0x01E5EA) ; DialogueGenericPlayerCombatHellos
    RestartIfStopped("Fallout4.esm", 0x01E5E9) ; DialogueGenericPlayerDrunkLines
    RestartIfStopped("Fallout4.esm", 0x0EF267) ; DialogueCommandPlayer
    RestartIfStopped("Fallout4.esm", 0x0E7725) ; HoldupQuest
    RestartIfStopped("Fallout4.esm", 0x048AA0) ; WorkshopVendorGreetingsGeneric
    RestartIfStopped("Fallout4.esm", 0x07BAFF) ; DialogueFarmGeneric
    RestartIfStopped("Fallout4.esm", 0x0B24A7) ; CreatureDialogueProtectron
    RestartIfStopped("Fallout4.esm", 0x06DFAF) ; DogmeatQuest
    RestartIfUntouched("DLCRobot.esm", 0x000805, 10) ; DLC01MQ00
    RestartIfUntouched("DLCRobot.esm", 0x000808, 0) ; DLC01MechanistRadio
    RestartIfUntouched("DLCRobot.esm", 0x0008BA, 10) ; DLC01MasterQuest
    RestartIfUntouched("DLCCoast.esm", 0x001B3E, 0) ; DLC03MQ00
    RestartIfUntouched("DLCworkshop03.esm", 0x0043E5, 10) ; DLC06MQ01
    RestartIfUntouched("DLCworkshop03.esm", 0x004FB2, 0) ; DLC06MQ01RadioBeacon
    RestartIfUntouched("DLCNukaWorld.esm", 0x000800, 10) ; DLC04MQ00
    RestartIfUntouched("DLCNukaWorld.esm", 0x00A520, 10) ; DLC04MasterQuest
EndFunction

; ---- Kingsley Baxter, in saves where he already followed the player outside London ----

; Stage 15 moves him to the player, 20 is their talk. The quest starts over because its stage 15 runs only once: without it he
; stays at home in London too. Stage 10 also enables him again, for players who disabled him to be rid of him.
Function SendTaxCollectorHome()
    Quest footInTheGrave = Game.GetFormFromFile(0x2D9E00, LondonPlugin) as Quest
    Actor kingsley = Game.GetFormFromFile(0x34DFA8, LondonPlugin) as Actor
    If footInTheGrave == None || kingsley == None || kingsley.IsDead() || !footInTheGrave.GetStageDone(15) || footInTheGrave.GetStageDone(20)
        Return
    EndIf
    WorldSpace place = kingsley.GetWorldSpace()
    If place == None || place == Game.GetFormFromFile(0x00E701, LondonPlugin) as WorldSpace
        Return
    EndIf
    kingsley.MoveToMyEditorLocation()
    footInTheGrave.Reset()
    footInTheGrave.SetStage(10)
    Log("sent Kingsley Baxter home to London")
EndFunction

; ---- Factions: the reactions London's overrides gave vanilla factions toward London's ----

; SetAlly/SetEnemy set both sides and persist in the save, so re-applying is harmless.
Function Relate(Int aiVanillaID, Int aiLondonID, Int aiReaction, Int aiLondonReaction)
    Faction vanilla = Game.GetFormFromFile(aiVanillaID, "Fallout4.esm") as Faction
    Faction london = Game.GetFormFromFile(aiLondonID, LondonPlugin) as Faction
    If vanilla == None || london == None
        Log("faction pair " + aiVanillaID + "/" + aiLondonID + " not loaded")
    ElseIf aiReaction >= Ally
        vanilla.SetAlly(london, aiReaction == Friend, aiLondonReaction == Friend)
    Else
        vanilla.SetEnemy(london, aiReaction == Neutral, aiLondonReaction == Neutral)
    EndIf
EndFunction

Function ApplyFactionRelations()
    ; AnimalFriendFaction01 / 02
    Relate(0x052407, 0x2EC663, Friend, Friend)
    Relate(0x052407, 0x31ACBC, Friend, Friend)
    Relate(0x052407, 0x32AAFA, Ally, Ally)
    Relate(0x052407, 0x32C849, Ally, Ally)
    Relate(0x052408, 0x2EC663, Ally, Ally)
    Relate(0x052408, 0x31ACBC, Ally, Ally)
    Relate(0x052408, 0x32AAFA, Ally, Ally)
    Relate(0x052408, 0x32C849, Ally, Ally)
    ; Bloatfly, Bloodbug
    Relate(0x0EDCE3, 0x0D4549, Friend, Friend)
    Relate(0x0EDCE2, 0x0D4549, Friend, Friend)
    ; CaptiveFaction
    Relate(0x03E0C8, 0x31ACBC, Friend, Friend)
    Relate(0x03E0C8, 0x32AAFA, Friend, Friend)
    Relate(0x03E0C8, 0x32C849, Friend, Friend)
    ; FeralGhoulFaction
    Relate(0x077C6C, 0x2F125E, Neutral, Neutral)
    ; PlayerFaction
    Relate(0x01C21C, 0x19BF02, Enemy, Enemy)
    Relate(0x01C21C, 0x1B7806, Friend, Friend)
    Relate(0x01C21C, 0x2EB415, Ally, Ally)
    Relate(0x01C21C, 0x2FC647, Ally, Ally)
    Relate(0x01C21C, 0x2FD8DE, Ally, Ally)
    Relate(0x01C21C, 0x3052DF, Friend, Friend)
    Relate(0x01C21C, 0x30ACA1, Friend, Ally)
    Relate(0x01C21C, 0x30BC0B, Neutral, Neutral)
    Relate(0x01C21C, 0x337E4A, Neutral, Neutral)
    ; RadStag
    Relate(0x0267BF, 0x32AAFA, Friend, Friend)
    Relate(0x0267BF, 0x33D453, Friend, Friend)
    ; RaiderFaction
    Relate(0x01CBED, 0x29A0DC, Neutral, Neutral)
    ; TurretFaction
    Relate(0x11EA70, 0x31ACBB, Neutral, Neutral)
    Relate(0x11EA70, 0x32B768, Friend, Friend)
EndFunction

; ---- Followers: London's 20 affinity events (keywords 3148EB-3148FE) ----

Function ApplyAffinityEvents()
    FollowersScript followers = Game.GetFormFromFile(0x0289E4, "Fallout4.esm") as FollowersScript
    GlobalVariable coolDownDays = Game.GetFormFromFile(0x0A1B7C, "Fallout4.esm") as GlobalVariable
    GlobalVariable eventSize = Game.GetFormFromFile(0x018CFF, "Fallout4.esm") as GlobalVariable
    If followers == None || followers.AffinityEvents == None
        Log("Followers has no affinity events yet")
        Return
    EndIf
    Int added = 0
    Int formID = 0x3148EB
    While formID <= 0x3148FE
        Keyword eventKeyword = Game.GetFormFromFile(formID, LondonPlugin) as Keyword
        If eventKeyword != None && followers.AffinityEvents.FindStruct("EventKeyword", eventKeyword) < 0
            FollowersScript:AffinityEventData data = new FollowersScript:AffinityEventData
            data.EventKeyword = eventKeyword
            data.CoolDownDays = coolDownDays
            data.EventSize = eventSize
            followers.AffinityEvents.Add(data)
            added += 1
        EndIf
        formID += 1
    EndWhile
    If added > 0
        Log("added " + added + " London affinity events")
    EndIf
EndFunction

; ---- WorkshopFramework: London's 20 food types (WSFW skips repeats) ----

Function RegisterFood(Int aiFoodID, Int aiResourceID)
    LeveledItem food = Game.GetFormFromFile(aiFoodID, LondonPlugin) as LeveledItem
    ActorValue resource = Game.GetFormFromFile(aiResourceID, LondonPlugin) as ActorValue
    If food == None || resource == None
        Log("food type " + aiFoodID + "/" + aiResourceID + " not loaded")
        Return
    EndIf
    ; CallGlobalFunction fills no default arguments, so the optional container keyword is passed too.
    Var[] args = new Var[3]
    args[0] = food
    args[1] = resource
    args[2] = None
    Utility.CallGlobalFunction("WorkshopFramework:WSFW_API", "RegisterResourceProductionType", args)
EndFunction

Function RegisterFoodTypes()
    If !Game.IsPluginInstalled("WorkshopFramework.esm")
        Return
    EndIf
    RegisterFood(0x333B68, 0x333B81)
    RegisterFood(0x333B5B, 0x333B78)
    RegisterFood(0x333B69, 0x333B82)
    RegisterFood(0x333B6A, 0x333B83)
    RegisterFood(0x333B65, 0x333B80)
    RegisterFood(0x333B6B, 0x333B84)
    RegisterFood(0x333B5E, 0x333B7A)
    RegisterFood(0x333B6D, 0x333B86)
    RegisterFood(0x333B67, 0x333B7F)
    RegisterFood(0x333B60, 0x333B7B)
    RegisterFood(0x333B5A, 0x333B87)
    RegisterFood(0x333B61, 0x333B7C)
    RegisterFood(0x333B6C, 0x333B85)
    RegisterFood(0x333B62, 0x333B7D)
    RegisterFood(0x333B5F, 0x2CD68B)
    RegisterFood(0x333B5C, 0x333B77)
    RegisterFood(0x333B63, 0x333B7E)
    RegisterFood(0x333B64, 0x2CD68C)
    RegisterFood(0x333B5D, 0x333B79)
    RegisterFood(0x333B66, 0x1A0025)
EndFunction
