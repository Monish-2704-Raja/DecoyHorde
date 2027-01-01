#!/bin/bash
# orun.sh plan tag [args]: opens the packaged game the way Finder does, with the test bot
. /private/tmp/claude-501/s/084649044005/scratchpad/env.sh; P=$1; K=$2; shift 2
C=~/Library/Containers/com.decoyhorde.DecoyHorde/Data/tmp/bot_$K; rm -rf "$C"; L=$C/game.log
/usr/bin/time -p open -W -a /Users/monish/Downloads/DecoyHorde-Game/DecoyHorde.app --args -abslog=$L -DecoyBot=$P -DecoyShots=$C "$@" 2>/dev/null & O=$!
for i in $(seq ${T:-120}); do sleep 1; kill -0 $O 2>/dev/null || break; done
kill -0 $O 2>/dev/null && { echo "TIMEOUT, stopping my own game"; pkill -9 -f DecoyHorde-Game/DecoyHorde.app/Contents/MacOS; }
rm -rf $S/pshots/$K; mkdir -p $S/pshots/$K; cp $C/*.png $S/pshots/$K/; cp $L $S/pkg_$K.log
grep -E "BOT (fps|retry|stuck)|ROUND (screen|stage|WON|LOST|restart|picked)|Error:|Fatal|nsure" $L | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-200; $S/heat.sh
