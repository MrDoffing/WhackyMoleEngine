@ECHO OFF
copy /y ".\DLL\DLLDebug\*.dll" ".\x64\Debug\"
copy /y ".\PhysXPDB\*.pdb" ".\x64\Debug\"
mkdir .\x64\Debug\Assets
mkdir .\x64\Debug\Source
xcopy .\MineralMadness\Assets .\x64\Debug\Assets\ /Y/E/H
xcopy .\MineralMadness\Source .\x64\Debug\Source\ /Y/E/H
copy /y ".\MineralMadness\steam_appid.txt" ".\x64\Release\"