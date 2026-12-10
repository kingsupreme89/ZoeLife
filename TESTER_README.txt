ZOELIFE - TESTER BUILD
1. Close the game completely.
   Updating? Delete the old corner_selling.asi from plugins (it would load twice). Keep your old .ini files: zoelife.asi copies them to the new names on first load.
2. Copy zoelife.asi, zoelife.ini, zoelife_turf.ini into  Larp\bin\shvi\plugins\
3. Start the game. F9 (or hold R3 = click right stick + D-pad Left) = menu. Read ZoeLife-Guide.pdf / CONTROLS.md.
4. M0 is optional. Without M0 the mod makes you Tal KB and keeps you Tal KB (F8 toggles Jason/Tal KB).
   With M0's Protagonist Swap, M0 handles the look and the mod leaves it alone.
   Don't want auto-keep? set  keep_tal = off  in zoelife.ini.
AUDIO CRACKLE (DualSense): open Larp\bin\launch.ps1, under the LARP_DS_TRIGGERS line add:
   $env:LARP_DS_HAPTICS = '0'
Still crackling? also try  $env:LARP_XMA_PRIORITY = '1'
Bugs: send play.log, shvishvi.log, corner_discover.log + what you were doing.
