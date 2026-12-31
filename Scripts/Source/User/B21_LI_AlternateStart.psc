ScriptName B21_LI_AlternateStart Extends FusionFramework:AlternateStartQuest
{folon.london: Fallout: London's own opening instead of Vault 111. Once Fallout 4's intro is over and MQ101 is
finished, London's MQ101 (BACUP's clone of London's MQ101 override) starts the way London's own new game starts it:
with MQ101Debug at 2 its start-up stage starts Overture and completes. Overture moves the player to its lab, plays
London's intro movie (Fallout 4's is skipped, src/Main.cpp), runs London's character creation and the lab scenes up
to the wall explosion, then starts Broken Angel and stops. Then Fallout 4's main quest starts as if the player had
left Vault 111, as at the end of every alternate start.}

String LondonPlugin = "LondonWorldSpace.esm"
; FOLON_MQ101 "War Never Changes", BACUP's clone of London's MQ101 override (shares its EditorID with Overture).
Int LondonMQ101ID = 0xFFFFB5
; FOLON_MQ101 "Overture", London's opening, and its StartMarker.
Int OvertureID = 0x19ABAA
Int OvertureStartMarkerID = 0x19ABAB
; Folon_OTFT_StarterSuit_Default, the DefaultOutfit of London's dropped Player override.
Int LondonPlayerOutfitID = 0x1F5F28
Int MQ101DebugID = 0x0A7D31
Float StartLondonDebugValue = 2.0
Int OpeningPollTimerID = 1
Float OpeningPollSeconds = 2.0
Int OvertureStartMaxPolls = 25

String Function StartId()
    Return "folon.london"
EndFunction

ObjectReference Function StartMarker()
    Return Game.GetFormFromFile(OvertureStartMarkerID, LondonPlugin) as ObjectReference
EndFunction

Function OnPlayerAtStart()
    Outfit londonOutfit = Game.GetFormFromFile(LondonPlayerOutfitID, LondonPlugin) as Outfit
    If londonOutfit != None
        Game.GetPlayer().SetOutfit(londonOutfit)
    EndIf
    StartLondonOpening()
    StartTimer(OpeningPollSeconds, OpeningPollTimerID)
EndFunction

Function StartLondonOpening()
    Quest overture = Game.GetFormFromFile(OvertureID, LondonPlugin) as Quest
    If overture == None
        Log(LondonPlugin + " has no Overture; the player stays at its start marker")
        Return
    EndIf
    Quest londonMQ101 = Game.GetFormFromFile(LondonMQ101ID, LondonPlugin) as Quest
    If londonMQ101 != None && !londonMQ101.IsRunning() && !londonMQ101.IsCompleted()
        GlobalVariable mq101Debug = Game.GetFormFromFile(MQ101DebugID, "Fallout4.esm") as GlobalVariable
        Float previousDebug = mq101Debug.GetValue()
        mq101Debug.SetValue(StartLondonDebugValue)
        Log("London MQ101 started=" + londonMQ101.Start())
        Int polls = 0
        While !overture.IsRunning() && !overture.IsCompleted() && polls < OvertureStartMaxPolls
            Utility.Wait(0.2)
            polls += 1
        EndWhile
        mq101Debug.SetValue(previousDebug)
    EndIf
    If !overture.IsRunning() && !overture.IsCompleted()
        Log("London MQ101 did not start Overture; starting it directly")
        overture.Start()
    EndIf
    Log("Overture running=" + overture.IsRunning() + ", London MQ101 completed=" + (londonMQ101 != None && londonMQ101.IsCompleted()))
EndFunction

Event OnTimer(Int aiTimerID)
    If aiTimerID != OpeningPollTimerID
        Parent.OnTimer(aiTimerID)
        Return
    EndIf
    ; Overture's last stage (50) fades out, starts Broken Angel and stops it.
    Quest overture = Game.GetFormFromFile(OvertureID, LondonPlugin) as Quest
    If overture == None || !overture.IsRunning()
        ; The frozen spouse is picked from the sex chosen in London's character creation.
        StartFallout4MainQuest()
        Stop()
    Else
        StartTimer(OpeningPollSeconds, OpeningPollTimerID)
    EndIf
EndEvent
