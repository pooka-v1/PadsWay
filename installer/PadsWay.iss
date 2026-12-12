; PadsWay - Inno Setup installer script
; Build with: ISCC.exe installer\PadsWay.iss   (run from the repo root)
; Requires Inno Setup 7+  (https://jrsoftware.org/isdl.php)
;
; Design note: PadsWay stores its configuration (controllers.json, virtualpad.json,
; profiles, macros, pad_layouts.json, logs) under %LOCALAPPDATA%\PadsWay, NOT next to the
; executable, so it keeps working even when installed into a UAC-protected location such
; as Program Files. The factory copies shipped in data\ are seeded into that per-user
; folder on first run. (A portable.txt next to the exe would force the old next-to-exe
; behaviour, but the installer never ships one.)
;
; Drivers: the setup bundles the ViGEmBus and HidHide installers (fetched and hash-checked
; into installer\redist\ by package.ps1) and silently installs each one that is missing.
; Installing drivers needs admin rights, so the setup always installs for all users. The
; drivers are separate products and are left in place on uninstall (other apps may use
; them); the uninstaller only tells the user so.

#define AppName     "PadsWay"
; Version can be overridden from the command line: ISCC /DAppVersion=0.19 ...
; (package.ps1 passes it so the staging folder and installer stay in sync.)
#ifndef AppVersion
  #define AppVersion "0.18"
#endif
#define AppPublisher "pooka-v1"
#define AppURL      "https://github.com/pooka-v1/PadsWay"
#define AppExe      "PadsWay.exe"
; Staging folder produced by the packaging step (mirrors the portable zip contents):
#define StageDir    "..\dist\PadsWay-v" + AppVersion + "-win64"
#define IconFile    "..\PadsWay\images\icon\padsWayIcon.ico"
; Bundled driver installers. Names must match the $drivers table in package.ps1.
#define ViGEmBusSetup "ViGEmBus_1.22.0_x64_x86_arm64.exe"
#define HidHideSetup  "HidHide_1.5.230_x64.exe"

[Setup]
; A unique, fixed AppId keeps upgrades/uninstall consistent across versions.
AppId={{A7F3C2E1-9B4D-4E6A-8F12-3C5D7E9A1B2C}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}
AppUpdatesURL={#AppURL}/releases
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
; Always all-users: installing the drivers requires admin rights anyway.
PrivilegesRequired=admin
LicenseFile={#StageDir}\LICENSE
OutputDir=..\dist
OutputBaseFilename=PadsWay-v{#AppVersion}-setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
SetupIconFile={#IconFile}
; Use the exe's own embedded icon (from PadsWay.rc) rather than the loose .ico,
; so the uninstall entry shows the icon consistently across install modes.
UninstallDisplayIcon={app}\{#AppExe}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[CustomMessages]
; %n = newline, %1 = the LOCALAPPDATA\PadsWay path (filled in at runtime).
english.AskRemoveUserData=Do you also want to delete your PadsWay settings, profiles and macros?%n%n%1%n%nChoose No to keep them for a future reinstall.
spanish.AskRemoveUserData=¿Quieres borrar también tus ajustes, perfiles y macros de PadsWay?%n%n%1%n%nElige No para conservarlos para una futura reinstalación.
; %1 = driver name.
english.InstallingDriver=Installing the %1 driver...
spanish.InstallingDriver=Instalando el driver %1...
; %1 = driver name, %2 = installer exit code.
english.DriverInstallFailed=The %1 driver could not be installed (code %2).%n%nPadsWay is installed, but it needs this driver to work. You can install it by hand from https://github.com/nefarius/%1/releases
spanish.DriverInstallFailed=No se ha podido instalar el driver %1 (código %2).%n%nPadsWay está instalado, pero necesita este driver para funcionar. Puedes instalarlo a mano desde https://github.com/nefarius/%1/releases
english.DriversKept=The ViGEmBus and HidHide drivers have been left installed, as other programs may use them.%n%nIf you no longer need them, you can remove them from Settings > Apps > Installed apps.
spanish.DriversKept=Los drivers ViGEmBus y HidHide se han dejado instalados, porque otros programas pueden usarlos.%n%nSi ya no los necesitas, puedes quitarlos desde Configuración > Aplicaciones > Aplicaciones instaladas.

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
; The whole portable payload: exe, factory data\, images\, docs and LICENSE. These are
; read-only / seed files; the user's real config lives in %LOCALAPPDATA%\PadsWay (seeded on
; first run), so a reinstall/upgrade that refreshes data\ never touches the user's settings.
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion
; App icon, used by the Start Menu / Desktop shortcuts below.
Source: "{#IconFile}"; DestDir: "{app}"; Flags: ignoreversion
; Licenses of the bundled drivers (BSD-3 and MIT both require shipping their notice).
Source: "THIRD_PARTY_NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion
; Driver installers: not copied to {app}. [Code] extracts each one to {tmp} only when
; that driver is missing (dontcopy), and {tmp} is wiped when the setup ends.
Source: "redist\{#ViGEmBusSetup}"; Flags: dontcopy
Source: "redist\{#HidHideSetup}"; Flags: dontcopy

[Icons]
; Shortcuts take their icon from the exe's embedded resource (more reliable than a
; separate .ico across install modes and the Windows icon cache).
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExe}"; IconFilename: "{app}\{#AppExe}"
Name: "{group}\Quick Start Guide"; Filename: "{app}\QUICK_START.md"
Name: "{group}\{cm:UninstallProgram,{#AppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; IconFilename: "{app}\{#AppExe}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; The user's data normally lives in %LOCALAPPDATA%\PadsWay (offered for deletion by the
; [Code] prompt below). These entries only matter for the rare "installed + portable.txt"
; case, where runtime files end up next to the exe; harmless no-ops otherwise.
Type: filesandordirs; Name: "{app}\data\profiles"
Type: filesandordirs; Name: "{app}\logs"
Type: files; Name: "{app}\data\controllers.json"
Type: files; Name: "{app}\data\virtualpad.json"
Type: files; Name: "{app}\data\macros.json"

[Code]
const
  // A driver counts as installed when its kernel service is registered. This is what
  // both Nefarius installers create, and it survives the driver's own upgrades.
  ViGEmBusServiceKey = 'SYSTEM\CurrentControlSet\Services\ViGEmBus';
  HidHideServiceKey  = 'SYSTEM\CurrentControlSet\Services\HidHide';
  // Standard Windows Installer exit codes meaning "success, but reboot to finish".
  ExitRebootRequired  = 3010;
  ExitRebootInitiated = 1641;

var
  // Set when a driver installer asks for a reboot; NeedRestart() then makes the
  // final wizard page offer "restart now / later".
  DriverRestartNeeded: Boolean;

function IsDriverInstalled(const ServiceKey: String): Boolean;
begin
  Result := RegKeyExists(HKLM, ServiceKey);
end;

// Installs one bundled driver if it is missing. Both installers are Advanced
// Installer packages: /exenoui hides the bootstrapper UI, /qn makes the inner MSI
// silent and /norestart leaves the reboot decision to us. A failure does not abort
// the setup: PadsWay itself is already in place, so we warn and let it finish.
procedure InstallDriverIfMissing(const DriverName, SetupFile, ServiceKey: String);
var
  ResultCode: Integer;
  Started: Boolean;
begin
  if IsDriverInstalled(ServiceKey) then
  begin
    Log(DriverName + ': already installed, skipped.');
    Exit;
  end;

  WizardForm.StatusLabel.Caption := FmtMessage(CustomMessage('InstallingDriver'), [DriverName]);
  ExtractTemporaryFile(SetupFile);
  Started := Exec(ExpandConstant('{tmp}\' + SetupFile), '/exenoui /qn /norestart', '',
                  SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Log(DriverName + ': installer started=' + IntToStr(Ord(Started)) + ' exit code=' + IntToStr(ResultCode));

  if Started and ((ResultCode = 0) or (ResultCode = ExitRebootRequired)
                  or (ResultCode = ExitRebootInitiated)) then
  begin
    if ResultCode <> 0 then
      DriverRestartNeeded := True;
  end
  else
    // Keep the open-array on the same line: Inno reads any line starting with '['
    // as a section header, even inside [Code].
    SuppressibleMsgBox(FmtMessage(CustomMessage('DriverInstallFailed'), [DriverName, IntToStr(ResultCode)]),
                       mbError, MB_OK, IDOK);
end;

// Drivers go in after the app files, so a driver failure never leaves PadsWay half-copied.
procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
  begin
    InstallDriverIfMissing('ViGEmBus', '{#ViGEmBusSetup}', ViGEmBusServiceKey);
    InstallDriverIfMissing('HidHide', '{#HidHideSetup}', HidHideServiceKey);
  end;
end;

function NeedRestart(): Boolean;
begin
  Result := DriverRestartNeeded;
end;

// After the app is removed:
//  - The per-user data in %LOCALAPPDATA%\PadsWay is kept by default (so a reinstall finds
//    the user's controllers, profiles and macros intact). We offer a one-click full wipe
//    via the standard Yes/No prompt.
//  - The drivers stay installed; we only tell the user, and how to remove them.
procedure CurUninstallStepChanged(CurStep: TUninstallStep);
var
  UserData: String;
begin
  if CurStep = usPostUninstall then
  begin
    UserData := ExpandConstant('{localappdata}\PadsWay');
    if DirExists(UserData) then
    begin
      if MsgBox(FmtMessage(CustomMessage('AskRemoveUserData'), [UserData]),
                mbConfirmation, MB_YESNO) = IDYES then
        DelTree(UserData, True, True, True);
    end;

    if (not UninstallSilent) and (IsDriverInstalled(ViGEmBusServiceKey)
                                  or IsDriverInstalled(HidHideServiceKey)) then
      MsgBox(CustomMessage('DriversKept'), mbInformation, MB_OK);
  end;
end;
