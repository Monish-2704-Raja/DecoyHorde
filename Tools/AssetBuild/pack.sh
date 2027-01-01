#!/bin/bash
. /private/tmp/claude-501/s/084649044005/scratchpad/env.sh; chk || exit 1
nice -n 15 "$U/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$W/DecoyHorde.uproject" -noP4 -platform=Mac -clientconfig=Development -build -cook -stage -pak -iostore -archive -archivedirectory="$S/pkg" -unattended -utf8output -nocompileeditor -skipbuildeditor -ubtargs="-MaxParallelActions=4" -AdditionalCookerOptions="-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocolEngine.ModelContextProtocolSettings]:bAutoStartServer=False" "$@" > $S/pack.log 2>&1
echo "exit $?"; grep -E "error|ERROR|BUILD|Error:" $S/pack.log | grep -v "HttpL\|UnifiedError" | head -20; $S/heat.sh; el
# the archive step may copy the bare app, without its data: always take the staged one
B="$W/Saved/StagedBuilds/Mac/DecoyHorde.app"; [ -f "$B/Contents/UE/DecoyHorde/Content/Paks/DecoyHorde-Mac.ucas" ] && rm -rf "$S/pkg/Mac/DecoyHorde.app" && cp -cR "$B" "$S/pkg/Mac/" || { echo "NO COMPLETE APP"; exit 1; }
