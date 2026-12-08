; Script de Inno Setup para Pultec-1A Lilac Pro v3.1 (VST3 64-bit)
[Setup]
AppName=Pultec-1A Lilac Pro
AppVersion=3.1.0
AppPublisher=Lilac Audio
DefaultDirName={commoncf64}\VST3
DefaultGroupName=Lilac Audio
DisableProgramGroupPage=yes
AllowNoIcons=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=dist
OutputBaseFilename=Instalador_Pultec-1A_Lilac_Pro_v3.1_x64
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
DirExistsWarning=no
DisableDirPage=no

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Messages]
SelectDirLabel3=El programa instalara [name] (VST3 64 bits) en la siguiente carpeta.
SelectDirBrowseLabel=Por defecto se instala en la carpeta oficial VST3 de Windows. Si usas otra ruta en tu DAW, haz clic en Examinar.

[Files]
Source: "build\PultecLilacPro_artefacts\Release\VST3\Pultec-1A Lilac Pro.vst3\*"; DestDir: "{app}\Pultec-1A Lilac Pro.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Desinstalar Pultec-1A Lilac Pro"; Filename: "{uninstallexe}"
