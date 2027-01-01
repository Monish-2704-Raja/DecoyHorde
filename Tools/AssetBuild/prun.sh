#!/bin/bash
# prun.sh plan tag [args]: plays the packaged game with the test bot
. /private/tmp/claude-501/s/084649044005/scratchpad/env.sh; chk || exit 1
P=$1; K=$2; shift 2; A=${APP:-$S/pkg/Mac/DecoyHorde.app}; ID=$(/usr/libexec/PlistBuddy -c "Print CFBundleIdentifier" "$A/Contents/Info.plist"); C=~/Library/Containers/$ID/Data/tmp/bot_$K; rm -rf $C; D=$C; L=$C/game.log
"$A/Contents/MacOS/DecoyHorde" ${MAP:+/Game/Decoy/Maps/$MAP} -abslog=$L -DecoyBot=$P -DecoyShots=$D "$@" >/dev/null 2>&1 &
G=$!; for i in $(seq ${T:-120}); do sleep 1; kill -0 $G 2>/dev/null || break; done; kill -0 $G 2>/dev/null && { echo "TIMEOUT, stopping my own game"; kill $G; }
wait $G; echo "exit code $?"; rm -rf $S/pshots/$K; mkdir -p $S/pshots/$K; cp $C/*.png $S/pshots/$K/ 2>/dev/null; cp $L $S/pkg_$K.log; L=$S/pkg_$K.log
grep -E "CHECK|BOT (INSIDE|PUSH|after|pickups|fps|retry|stuck|gate)|ROUND|Missing asset|Error:|Fatal|nsure|Failed to" $L | sed 's/^\[[^]]*\]\[[^]]*\]//' | grep -v "LogTemp: " | cut -c1-220 | uniq | head -${N:-60}; $S/heat.sh; el
