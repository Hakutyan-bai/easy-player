; Inno Setup Script for VideoPlayer
; Compile with: ISCC.exe installer.iss

[Setup]
AppName=Qt Video Player
AppVersion=1.0
DefaultDirName={commonpf}\QtVideoPlayer
DefaultGroupName=Qt Video Player
OutputDir=.\output
OutputBaseFilename=VideoPlayerSetup
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "release\VideoPlayer.exe"; DestDir: "{app}"
Source: "release\*.dll"; DestDir: "{app}"
Source: "release\iconengines\*"; DestDir: "{app}\iconengines"; Flags: recursesubdirs
Source: "release\imageformats\*"; DestDir: "{app}\imageformats"; Flags: recursesubdirs
Source: "release\multimedia\*"; DestDir: "{app}\multimedia"; Flags: recursesubdirs
Source: "release\platforms\*"; DestDir: "{app}\platforms"; Flags: recursesubdirs
Source: "release\styles\*"; DestDir: "{app}\styles"; Flags: recursesubdirs
Source: "release\generic\*"; DestDir: "{app}\generic"; Flags: recursesubdirs
Source: "release\networkinformation\*"; DestDir: "{app}\networkinformation"; Flags: recursesubdirs
Source: "release\tls\*"; DestDir: "{app}\tls"; Flags: recursesubdirs

[Icons]
Name: "{group}\Qt Video Player"; Filename: "{app}\VideoPlayer.exe"
Name: "{commondesktop}\Qt Video Player"; Filename: "{app}\VideoPlayer.exe"

[Run]
Filename: "{app}\VideoPlayer.exe"; Description: "Launch Qt Video Player"; Flags: nowait postinstall skipifsilent