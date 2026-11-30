; LM 101 - Windows installer (built by GitHub Actions with Inno Setup 6)
#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef Root
  #define Root ".."
#endif

[Setup]
AppId={{6C1E0B5A-4D1F-4B8E-9A10-1D10F0A10101}
AppName=LM 101
AppVersion={#AppVersion}
AppPublisher=Norrsken
DefaultDirName={autopf}\Norrsken\LM 101
DefaultGroupName=Norrsken
DisableProgramGroupPage=yes
OutputDir={#Root}\dist
OutputBaseFilename=LM101-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
UninstallDisplayName=Norrsken LM 101 Drum Computer

[Components]
Name: "vst3";       Description: "VST3 plug-in (for Norrsken and other hosts)"; Types: full compact custom; Flags: fixed
Name: "standalone"; Description: "Standalone application";                     Types: full custom

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Components: standalone; Flags: unchecked

[Files]
Source: "{#Root}\build\LM101_artefacts\Release\VST3\LM 101.vst3\*"; DestDir: "{commoncf64}\VST3\LM 101.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Root}\build\LM101_artefacts\Release\Standalone\LM 101.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{group}\LM 101"; Filename: "{app}\LM 101.exe"; Components: standalone
Name: "{autodesktop}\LM 101"; Filename: "{app}\LM 101.exe"; Components: standalone; Tasks: desktopicon
