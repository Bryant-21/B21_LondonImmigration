ScriptName B21_LI_Native Native Hidden

; A run-once quest that never ran can no longer be started, not even by setting a stage of it.
Function NeverStart(Quest akQuest) Global Native

; Undoes NeverStart.
Function AllowStart(Quest akQuest) Global Native
