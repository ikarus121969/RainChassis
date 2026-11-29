# RainChassis für Rainmeter

Das Plugin liefert den SMBIOS-Gehäusecode als Zahl und die Bezeichnung als Text.
Die Plugin-Einstiegspunkte folgen dem offiziellen C++-Template
[PluginEmpty](https://github.com/rainmeter/rainmeter-plugin-sdk/blob/master/C%2B%2B/PluginEmpty/PluginEmpty.cpp).

## Installation

[RainChassis.rmskin herunterladen](RainChassis.rmskin?raw=true), per Doppelklick öffnen und im Rainmeter Skin Installer auf **Install** klicken. Das Paket enthält den Beispielskin und beide Plugin-Versionen. Installiert wird die zur Rainmeter-Architektur passende DLL. Der Installer setzt Rainmeter 4.5 oder neuer voraus.

### Manuelle Installation

[ZIP mit beiden DLLs und Quellcode herunterladen](ChassisType_Rainmeter.zip?raw=true).

1. Kopiere `x64/ChassisType.dll` für 64-Bit-Rainmeter oder `x86/ChassisType.dll`
   für 32-Bit-Rainmeter in `%APPDATA%\Rainmeter\Plugins`. Bei einer portablen
   Installation verwende den Plugins-Ordner unter dem Rainmeter-Einstellungspfad.
2. Für den Beispielskin lege einen Ordner `RainChassis` unter deinen Rainmeter-Skins
   an und kopiere `ChassisType.ini` hinein. Aktualisiere Rainmeter und lade den Skin.

## Verwendung

```ini
[MeasureChassis]
Measure=Plugin
Plugin=ChassisType
UpdateDivider=-1
```

`[MeasureChassis:0]` liefert die Nummer als Ganzzahl. Ein String-Meter mit
`MeasureName=MeasureChassis` erhält die Bezeichnung als `%1`. Der Beispielskin
zeigt `This PC is a ` auf blauem Hintergrund und die Bezeichnung auf rotem Hintergrund.

Der erste Gehäuseeintrag (SMBIOS Type 3) wird einmal pro Measure beim Laden
über die Windows-Firmware-API gelesen. Die Zahl stammt aus demselben
SMBIOS-Feld wie `Win32_SystemEnclosure.ChassisTypes`. Code 0 steht für
einen fehlenden oder nicht lesbaren Eintrag. Codes außerhalb 1 bis 36
werden numerisch beibehalten und als unbekannt beschriftet.

Für die Textausgabe zählt die ursprüngliche Windows-Installationssprache
(`GetSystemDefaultUILanguage`). Deutsch und Englisch sind für alle Codes
eingebaut. Für andere Sprachen verwendet das Plugin die lokalisierte
Windows-WMI-Bezeichnung, sofern sie vorhanden und lesbar ist. Andernfalls
erscheint die englische Bezeichnung. Das gilt insbesondere für neuere Codes,
die in älteren WMI-Sprachdaten fehlen.

## Selbst kompilieren

Unter Windows sind Visual Studio mit der C++-Desktop-Workload und ein Windows SDK
erforderlich. Rufe `build.cmd x64` oder `build.cmd x86` auf. Die DLL wird im
jeweiligen Architekturordner erzeugt. Das Beispiel benötigt keine Rainmeter-
Importbibliothek, da es ausschließlich die Plugin-Einstiegspunkte exportiert.
