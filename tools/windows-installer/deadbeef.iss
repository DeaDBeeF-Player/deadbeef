#define MyAppName "DeaDBeeF"
#define MyAppNameShort "DeaDBeeF"
; Version based on date
; #define MyAppVersion GetDateTimeString('yyyy-mm-dd', '', '');
; Version defined manually
;#define MyAppVersion "1.8.0"
; Version saved in deadbeef source ('PORTABLE' file)
#define VerFile FileOpen("../../build_data/VERSION")
#define VerLine Trim(FileRead(VerFile))
#expr FileClose(VerFile)
; the line is DDB_VERSION=x.y.z
#define MyAppVersion Copy(VerLine, Pos("=", VerLine) + 1, Len(VerLine))
;#undef VerFile

;#define DEBUG

#define MyAppPublisher "DeaDBeeF"
#define MyAppURL "https://deadbeef.sourceforge.net"
#define MyAppExeName "deadbeef.exe"

#ifdef DEBUG
#define BuildPath "..\..\bin\debug"
#define OutputSuffix "windows-x86_64_DEBUG"
#else
#define BuildPath "..\..\bin\release"
#define OutputSuffix "windows-x86_64"
#endif
#define IconPath "deadbeef.bmp"

[Setup]
; NOTE: The value of AppId uniquely identifies this application.
; Do not use the same AppId value in installers for other applications.
; (To generate a new GUID, click Tools | Generate GUID inside the IDE.)
AppId={{4E5B405A-0184-4256-B305-5B57F71B6093}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName}
ArchitecturesInstallIn64BitMode=x64
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={autopf64}\DeaDBeeF
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
DisableDirPage=no
OutputBaseFilename=deadbeef-{#MyAppVersion}-{#OutputSuffix}
Compression=lzma
SolidCompression=yes
WizardSmallImageFile=deadbeef.bmp
UninstallDisplayIcon={app}\{#MyAppExeName}
ChangesAssociations = yes
PrivilegesRequiredOverridesAllowed=commandline dialog

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: association; Description: "Associate with supported audio files"; GroupDescription: File extensions:

[Files]
Source: "{#BuildPath}\*"; DestDir: "{app}"; Excludes: "config"; Flags: recursesubdirs ignoreversion 
; There is no default configuration to install, the default plugins are compiled in. The player creates
; %APPDATA%\deadbeef itself. A config folder is only there if someone made one to use the build as a portable version.
; NOTE: Don't use "Flags: ignoreversion" on any shared system files

[InstallDelete]
; Of older versions, when they are updated: what curl needed before it used the TLS and the certificates of Windows
Type: files; Name: "{app}\libcrypto-*.dll"
Type: files; Name: "{app}\libssl-*.dll"
Type: files; Name: "{app}\libngtcp2*.dll"
Type: files; Name: "{app}\libnghttp*.dll"
Type: files; Name: "{app}\libssh2-*.dll"
Type: files; Name: "{app}\libpsl-*.dll"
Type: files; Name: "{app}\libidn2-*.dll"
Type: files; Name: "{app}\libunistring-*.dll"
Type: files; Name: "{app}\libbrotli*.dll"
Type: files; Name: "{app}\share\ssl\certs\ca-bundle*.crt"
Type: dirifempty; Name: "{app}\share\ssl\certs"
Type: dirifempty; Name: "{app}\share\ssl"

[Dirs]
Name: "{userappdata}\deadbeef\plugins"; Flags: uninsneveruninstall

[Icons]
Name: "{group}\{#MyAppNameShort}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppNameShort}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent

[Registry]
; HKA is the registry of the computer, or of the user if installed "for me only", which has no access to HKCR
Root: HKA; Subkey: "Software\Classes\.cue"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.aac"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mp4"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.m4a"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.m4b"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.ape"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.flac"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue    ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.oga"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mp1"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mp2"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mp3"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mpga"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue    ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mpc"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mpp"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mp+"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.ogg"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.opus"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue    ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.ogv"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.psf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.psf2"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue    ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.spu"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.ssf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.qsf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.dsf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.minipsf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.minipsf2"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue; Tasks: association
Root: HKA; Subkey: "Software\Classes\.minissf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.miniqsf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.minidsf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.wav"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.aif"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.aiff"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue    ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.snd"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.au"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue      ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.paf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.svx"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.nist"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue    ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.voc"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.ircam"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue   ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.w64"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mat4"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue    ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.mat5"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue    ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.pvf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.xi"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue      ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.htk"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.sds"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.avr"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.wavex"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue   ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.sd2"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.caf"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.wve"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.ogg"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.ogx"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.oga"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\.wv"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletevalue      ; Tasks: association
Root: HKA; Subkey: "Software\Classes\{#MyAppName}"; ValueType: string; ValueName: ""; ValueData: "{#MyAppName}"; Flags: uninsdeletekey  ; Tasks: association
Root: HKA; Subkey: "Software\Classes\{#MyAppName}\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\deadbeef.exe,0"     ; Tasks: association
Root: HKA; Subkey: "Software\Classes\{#MyAppName}\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1""" ; Tasks: association
