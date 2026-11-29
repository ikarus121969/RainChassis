# RainChassis für Rainmeter

Das Plugin liefert den SMBIOS-Geh�usecode als Zahl und die Bezeichnung als Text.
Die Plugin-Einstiegspunkte folgen dem offiziellen C++-Template
[PluginEmpty](https://github.com/rainmeter/rainmeter-plugin-sdk/blob/master/C%2B%2B/PluginEmpty/PluginEmpty.cpp).

## Installation

[ZIP mit 32- und 64-Bit-DLLs herunterladen](ChassisType_Rainmeter.zip?raw=true).

1. Kopiere `x64/ChassisType.dll` f�r 64-Bit-Rainmeter oder `x86/ChassisType.dll`
   f�r 32-Bit-Rainmeter in `%APPDATA%\Rainmeter\Plugins`. Bei einer portablen
   Installation verwende den Plugins-Ordner unter dem Rainmeter-Einstellungspfad.
2. F�r den Beispielskin lege einen Ordner `ChassisType` unter deinen Rainmeter-Skins
   an und kopiere `ChassisType.ini` hinein. Aktualisiere Rainmeter und lade den Skin.

## Verwendung

```ini
[MeasureChassis]
Measure=Plugin
Plugin=ChassisType
UpdateDivider=-1
```

`[MeasureChassis:0]` liefert die Nummer als Ganzzahl. Ein String-Meter mit
`MeasureName=MeasureChassis` erh�lt die Bezeichnung als `%1`. Der Beispielskin
zeigt beides in derselben Zeile.

Der erste Geh�useeintrag (SMBIOS Type 3) wird einmal pro Measure beim Laden
�ber die Windows-Firmware-API gelesen. Die Zahl stammt aus demselben
SMBIOS-Feld wie `Win32_SystemEnclosure.ChassisTypes`. Code 0 steht f�r
einen fehlenden oder nicht lesbaren Eintrag. Codes au�erhalb 1 bis 36
werden numerisch beibehalten und als unbekannt beschriftet.

F�r die Textausgabe z�hlt die urspr�ngliche Windows-Installationssprache
(`GetSystemDefaultUILanguage`). Deutsch und Englisch sind f�r alle Codes
eingebaut. F�r andere Sprachen verwendet das Plugin die lokalisierte
Windows-WMI-Bezeichnung, sofern sie vorhanden und lesbar ist. Andernfalls
erscheint die englische Bezeichnung. Das gilt insbesondere f�r neuere Codes,
die in �lteren WMI-Sprachdaten fehlen.

## Selbst kompilieren

Unter Windows sind Visual Studio mit der C++-Desktop-Workload und ein Windows SDK
erforderlich. Rufe `build.cmd x64` oder `build.cmd x86` auf. Die DLL wird im
jeweiligen Architekturordner erzeugt. Das Beispiel ben�tigt keine Rainmeter-
Importbibliothek, da es ausschlie�lich die Plugin-Einstiegspunkte exportiert.

