; Installeur Windows commun a tous les plugins (Inno Setup 6).
; Lance par compilation.yml avec /DNom, /DVersion, /DBuild, /DSource, /DSortie, /DFichier.
; Un double-clic : demande le dossier VST3 (par defaut C:\Program Files\Common Files\VST3) et y pose <Nom>.vst3.
; Le dossier choisi est retenu pour tous les plugins Droz et toutes les versions. Reinstaller remplace l'ancienne version.
; Le Droz Software Center (apps/centre) lance ce meme installeur en silencieux avec /DIR=<dossier VST3>,
; et lit la version posee dans <Nom>.vst3\Contents\Resources\droz.ini.
; Facultatif, /DAppli=<dossier> : le plugin a aussi une application autonome (<Nom>.exe dans ce dossier, ex. Compost).
; Une case cochee par defaut la pose dans Program Files\Droz\<Nom>, avec un raccourci dans le menu Demarrer.
; Facultatif, /DBitwig=<dossier> : scripts de controleur Bitwig du plugin (*.control.js dans plugins/<dossier>/bitwig,
; ex. le tempo de Cosmogony), poses dans Documents\Bitwig Studio\Controller Scripts\Droz. Il reste a l'ajouter une fois
; dans Bitwig (Reglages > Controleurs > Ajouter > Droz).
; Facultatif, /DLive=<dossier> : ce que le plugin apporte a Ableton Live (plugins/<dossier>/m4l, ex. Compost), pose dans la
; User Library : les devices Max for Live (*.amxd) avec les effets MIDI, les Sets (*.als) dans Templates. Live dit lui-meme
; ou est sa User Library (Library.cfg). Pas de Live sur la machine : rien n'est pose. Les Sets poses sont notes dans
; <Nom>.vst3\Contents\Resources\live.txt (un chemin par ligne, UTF-8), que lit le Droz Software Center. Une nouvelle version remplace ces
; fichiers : un Set qu'on a change se garde sous un autre nom.

#ifndef Nom
  #define Nom "Plugin"
#endif
#ifndef Version
  #define Version "0.0.0"
#endif
#ifndef Build
  #define Build ""
#endif
#ifndef Source
  #define Source "."
#endif
#ifndef Sortie
  #define Sortie "."
#endif
#ifndef Fichier
  #define Fichier "Setup"
#endif

[Setup]
AppId=DrozLab {#Nom}
AppName={#Nom}
AppVersion={#Version}
AppPublisher=Droz
AppPublisherURL=https://github.com/droz-lab/plugins
DefaultDirName={reg:HKLM\Software\DrozLab,DossierVST3|{commoncf64}\VST3}
DisableDirPage=no
AppendDefaultDirName=no
DirExistsWarning=no
UsePreviousAppDir=no
DisableProgramGroupPage=yes
DisableReadyPage=yes
DisableWelcomePage=yes
Uninstallable=no
PrivilegesRequired=admin
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
OutputDir={#Sortie}
OutputBaseFilename={#Fichier}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ShowLanguageDialog=no

[Languages]
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"

[Messages]
fr.SelectDirDesc=Dans quel dossier VST3 installer {#Nom} ?
fr.SelectDirLabel3=Le plugin sera pose dans ce dossier. Garde celui qui est propose, sauf si ton DAW lit ses VST3 ailleurs.
fr.SelectDirBrowseLabel=Clique sur Suivant pour installer. Parcourir : choisir un autre dossier, il sera retenu pour les prochains plugins Droz.

#ifdef Appli
[Tasks]
Name: "appli"; Description: "Installer aussi l'application {#Nom} (sans DAW)"

[Icons]
Name: "{commonprograms}\Droz\{#Nom}"; Filename: "{commonpf64}\Droz\{#Nom}\{#Nom}.exe"; Tasks: appli
#endif

[Registry]
; Dossier retenu pour les prochains installeurs Droz.
Root: HKLM; Subkey: "Software\DrozLab"; ValueType: string; ValueName: "DossierVST3"; ValueData: "{app}"

[Files]
Source: "{#Source}\*"; DestDir: "{app}\{#Nom}.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
#ifdef Appli
Source: "{#Appli}\*"; DestDir: "{commonpf64}\Droz\{#Nom}"; Tasks: appli; Flags: recursesubdirs createallsubdirs ignoreversion
#endif
#ifdef Bitwig
Source: "{#Bitwig}\*.control.js"; DestDir: "{userdocs}\Bitwig Studio\Controller Scripts\Droz"; Flags: ignoreversion
#endif
#ifdef Live
; Copies par le script plus bas, apres le plugin : un refus de ce cote n'annule pas l'installation du plugin.
Source: "{#Live}\*.amxd"; Flags: dontcopy skipifsourcedoesntexist
Source: "{#Live}\*.als"; Flags: dontcopy skipifsourcedoesntexist
#endif

[INI]
; Ce qui est installe, lu par le Droz Software Center : version, et build (commit) pour distinguer deux essais.
Filename: "{app}\{#Nom}.vst3\Contents\Resources\droz.ini"; Section: "droz"; Key: "version"; String: "{#Version}"
Filename: "{app}\{#Nom}.vst3\Contents\Resources\droz.ini"; Section: "droz"; Key: "build"; String: "{#Build}"

#ifdef Live
[Code]
var
  Bibliotheque: String;
  Cherchee: Boolean; { une seule recherche par installation }
  Poses: TArrayOfString; { les Sets poses, pour live.txt }

{ Valeur d'une ligne <Cle Value="..." /> de Library.cfg ; vide si la ligne n'est pas celle-la. }
function ValeurDe(const Ligne, Cle: String): String;
var
  Debut: Integer;
begin
  Result := '';
  Debut := Pos('<' + Cle + ' Value="', Ligne);
  if Debut = 0 then
    Exit;
  Result := Copy(Ligne, Debut + Length(Cle) + 9, Length(Ligne));
  Result := Copy(Result, 1, Pos('"', Result) - 1);
  StringChangeEx(Result, '&apos;', '''', True);
  StringChangeEx(Result, '&quot;', '"', True);
  StringChangeEx(Result, '&amp;', '&', True);
end;

{ Dossier de la User Library lu dans un Library.cfg : ProjectPath est son parent, ProjectName son nom. }
function LireBibliotheque(const Fichier: String): String;
var
  Lignes: TArrayOfString;
  I: Integer;
  Dossier, Nom, V: String;
begin
  Result := '';
  if not LoadStringsFromFile(Fichier, Lignes) then
    Exit;
  for I := 0 to GetArrayLength(Lignes) - 1 do
  begin
    V := ValeurDe(Lignes[I], 'ProjectName');
    if (V <> '') and (Nom = '') then
      Nom := V;
    V := ValeurDe(Lignes[I], 'ProjectPath');
    if (V <> '') and (Dossier = '') then
      Dossier := V;
  end;
  if (Dossier = '') or (Nom = '') then
    Exit;
  StringChangeEx(Dossier, '/', '\', True);
  Result := AddBackslash(Dossier) + Nom;
end;

{ La User Library du Live utilise en dernier (le Library.cfg le plus recent), si elle existe ; sinon celle par defaut. }
function UserLibrary: String;
var
  Racine, Fichier, Lue: String;
  Dossiers, Cfg: TFindRec;
  Haut, Bas: Cardinal;
begin
  if not Cherchee then
  begin
    Cherchee := True;
    Haut := 0;
    Bas := 0;
    Racine := ExpandConstant('{userappdata}\Ableton\');
    if FindFirst(Racine + 'Live *', Dossiers) then
    try
      repeat
        Fichier := Racine + Dossiers.Name + '\Preferences\Library.cfg';
        if FindFirst(Fichier, Cfg) then
        begin
          if (Cfg.LastWriteTime.dwHighDateTime > Haut)
             or ((Cfg.LastWriteTime.dwHighDateTime = Haut) and (Cfg.LastWriteTime.dwLowDateTime > Bas)) then
          begin
            Lue := LireBibliotheque(Fichier);
            if (Lue <> '') and DirExists(Lue) then
            begin
              Bibliotheque := Lue;
              Haut := Cfg.LastWriteTime.dwHighDateTime;
              Bas := Cfg.LastWriteTime.dwLowDateTime;
            end;
          end;
          FindClose(Cfg);
        end;
      until not FindNext(Dossiers);
    finally
      FindClose(Dossiers);
    end;
    Fichier := ExpandConstant('{userdocs}\Ableton\User Library');
    if (Bibliotheque = '') and DirExists(Fichier) then
      Bibliotheque := Fichier;
    Log('User Library de Live : ' + Bibliotheque);
  end;
  Result := Bibliotheque;
end;

{ Pose les fichiers d'un motif dans un dossier de la User Library. Un echec s'ecrit dans le journal, rien de plus. }
procedure Poser(const Motif, Dossier: String);
var
  F: TFindRec;
begin
  try
    ExtractTemporaryFiles(Motif);
    ForceDirectories(Dossier);
    if FindFirst(ExpandConstant('{tmp}\') + Motif, F) then
    try
      repeat
        if FileCopy(ExpandConstant('{tmp}\') + F.Name, Dossier + '\' + F.Name, False) then
        begin
          Log('Pose dans Live : ' + Dossier + '\' + F.Name);
          if CompareText(ExtractFileExt(F.Name), '.als') = 0 then
          begin
            SetArrayLength(Poses, GetArrayLength(Poses) + 1);
            Poses[GetArrayLength(Poses) - 1] := Dossier + '\' + F.Name;
          end;
        end
        else
          Log('Pas pose dans Live : ' + Dossier + '\' + F.Name);
      until not FindNext(F);
    finally
      FindClose(F);
    end;
  except
    Log('Pas pose dans Live (' + Motif + ') : ' + GetExceptionMessage);
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Liste: String;
begin
  if CurStep <> ssPostInstall then
    Exit;
  Liste := ExpandConstant('{app}\{#Nom}.vst3\Contents\Resources\live.txt');
  DeleteFile(Liste); { celle de la version d'avant }
  if UserLibrary = '' then
    Exit;
  Poser('*.amxd', UserLibrary + '\Presets\MIDI Effects\Max MIDI Effect');
  Poser('*.als', UserLibrary + '\Templates');
  if GetArrayLength(Poses) > 0 then
    if not SaveStringsToUTF8File(Liste, Poses, False) then
      Log('Liste des Sets non ecrite : ' + Liste);
end;
#endif
