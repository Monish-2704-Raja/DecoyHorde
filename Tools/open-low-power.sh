#!/bin/bash
# Opens DecoyHorde with a 30 fps cap and background power saving on.
# Refuses to start on battery power, or while BizSphere training is running (use --with-training to allow it).
if ! pmset -g batt | grep -q "AC Power"; then
  echo "On battery. Plug in the charger first."; exit 1
fi
if pgrep -f "ml\.train" >/dev/null && [ "$1" != "--with-training" ]; then
  echo "BizSphere training is running. Unreal would slow it and heat the Mac."
  echo "Wait for it to finish, or run again with --with-training."; exit 2
fi
if pgrep -x UnrealEditor >/dev/null; then echo "Unreal is already open."; exit 3; fi
open -a "/Users/Shared/Epic Games/UE_5.9/Engine/Binaries/Mac/UnrealEditor.app" --args \
  "$(cd "$(dirname "$0")/.." && pwd)/DecoyHorde.uproject" \
  "-ini:EditorSettings:[/Script/UnrealEd.EditorPerformanceSettings]:bThrottleCPUWhenNotForeground=True" \
  "-ExecCmds=t.MaxFPS 30"
