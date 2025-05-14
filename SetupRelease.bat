@ECHO OFF
copy /y ".\DLL\DLLRelease\*.dll" ".\x64\Release\"
copy /y ".\PhysXPDB\*.pdb" ".\x64\Release\"
mkdir .\x64\Release\Assets
mkdir .\x64\Release\Source
mkdir .\x64\Release\Licenses
xcopy .\MineralMadness\Assets .\x64\Release\Assets\ /Y/E/H
xcopy .\MineralMadness\Source .\x64\Release\Source\ /Y/E/H
xcopy .\MineralMadness\Licenses .\x64\Release\Licenses\ /Y/E/H
copy /y ".\MineralMadness\steam_appid.txt" ".\x64\Release\"
copy /y ".\MineralMadness\README.txt" ".\x64\Release\"