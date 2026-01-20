# Projektbericht: Cache-Simulation in SystemC

## A. Team & Aufgabenverteilung
Das Team: Hisham Sameer Shaikh

Das komplette Projekt wurde von mir allein konzipiert, implementiert, getestet und dokumentiert. Dies umfasst das Rahmenprogramm in C, die SystemC-Simulation, die Modularchitektur, Fehlerbehandlung, sowie die Literaturrecherche.
---

## B. Funktionsbeschreibung

### CLI-Parameter

Folgende Argumente sind über Kommandozeile einstellbar:

- `--latency-rom`: Simuliert den Latenz des ROMs
- `--rom-size`: Definiert der Große des ROMs. Es kann nur eine Zweierpotenz oder null sein
- `--block-size`: Die Größe eines Speicherblocks in Bytes
- `--rom-content`: Definiert den Pfad zu einer Datei, die den Inhalt von dem ROM enthält
- `--tf`: Pfad zur CSV-Datei bzw. Tracefile
- `--cycles`: Die Anzahl der Zyklen, die simuliert werden sollen
- `--help`: Gibt eine kurze Beschreibung von alle CLI Parametern und bricht das Programm ab

Ungültige Eingaben führen zu einer sinnvollen Fehlerausgabe und Abbruch des Programms.
Alle Argumente haben dafaulte Werte und dadurch müssen nicht alle von dem User eingegeben werden.

---

### Statistiken und Analyse

Das Memory Control Unit (MCU) liefert zur Laufzeit:

- Anzahl an Errors
- Gesamte Taktzyklen (SystemC `wait()`)

Diese Werte ermöglichen eine quantitative Bewertung der Effizienz und Korrektheit der Implementierung.

---

## C. Hintergrund und Recherche

### Was ist ein Memory Control Unit?

Ein Memory-Control-Unit ist eine digitale Schaltung, die den Datenfluss zum und vom Hauptspeicher eines Computers steuert.Wenn ein Speichercontroller in einen anderen Chip integriert ist, beispielsweise als integraler Bestandteil eines Mikroprozessors, wird er üblicherweise als integrierter Speichercontroller (IMC) bezeichnet. Speichercontroller enthalten die Logik zum Lesen und Schreiben von dynamischem Direktzugriffsspeicher (DRAM) sowie zur Bereitstellung der wichtigen Speicherauffrischung und anderer Funktionen. Einige Speichercontroller, wie beispielsweise der in PowerQUICC II-Prozessoren integrierte, beinhalten Hardware zur Fehlererkennung und -korrektur.

### Das Strategie in diesem Projekt

Das Projekt implementiert eine vereinfachte, aber realitätsnahe Memory-Controller-Simulation mit folgenden Kernfunktionen:

Memory Mapping: Adressbereich [0x0, rom_size) wird auf ROM abgebildet 
Memory Protection: Speicherblöcke besitzen dynamische Owner-Zuweisung
Data-Width Adaptation: Unterstützung von 1-Byte- und 4-Byte-Zugriffen

Die Logik ist modular aufgebaut und ermöglicht klare Trennung zwischen Schutzlogik, ROM-Zugriff und Hauptspeicherkommunikation. Dadurch kann jede Funktionalität unabhängig implementiert, getestet und erweitert werden. Insbesondere erleichtert diese Struktur die Fehlersuche, verbessert die Lesbarkeit des Codes und erhöht die Nachvollziehbarkeit des Gesamtsystems.

### Wie kann ein Error auftreten?

1. Unbefugter Zugriff
Es kann sein, dass ein User versucht auf einem Speicherblock zuzugreifen, der schon zu einem anderen User gehört. In dieser Situation tritt ein Error auf und dies führt zur Inkrementierung der Errors

2. Schreibzugriffe in ROM
ROM steht für Read Only Memory, d.h. hier kann nur Lesezugriffe passieren und darf nichts hier geschrieben werden. Deswegen tritt in dieser Situation ein Error auf.

3. Falsche Eingabe 
Bei falscher Eingaben darf das Programm nicht ausführen, weil dies kann zu mehrerer Problemen in der Laufzeit führen.

In allen Fällen wird error = 1 gesetzt und die Fehlerstatistik inkrementiert.

### Implementierung in meinem Projekt

Unser Projekt implementiert Memory-Control-Unit-Simulation in **SystemC** mit Unterstützung durch C/C++:

- Die C-Komponente übernimmt das Einlesen von Parametern (Anzahl Cache-Level, CSV-Datei, Strategien etc.).
- Die Simulation findet in SystemC statt. Es gibt 4 Modulen insgesamt:
    - Driver : nimmt die ganze Liste von Request am Anfang und verarbeitet die Request nacheinander durch Senden an die andere Untermodulen
    - Memory-Protection-Unit : dient dazu, dass kein unbefugter Zugriff stattfindet.
    - Main-Memory : simuliert das Main-memory
    - ROM : simuliert das ROM
- Der Zugriff erfolgt über Signale: `r`, `w`, `addr`, `wdata`, `wide`, `user`, usw.
- Die Verwendung von driver.hpp erleichtert und führt zu der Ergfolg von der Synchronisation zwischen den Modulen und sc_main

### Beispiel-Abläufe

**Read**:

1. Driver setzt r=1, Adresse und User
2. MCU prüft ROM-Bereich
3. ROM liefert nach latency-rom Zyklen Daten
4. rdata wird gesetzt, ready=1

**Write**:

1. MCU liest zuerst den 4-Byte-Wert aus dem Hauptspeicher
2. Ersetzt das relevante Byte
3. Schreibt den modifizierten 4-Byte-Wert zurück


### CSV-Zugriff

Zugriffe erfolgen z.B. durch:

W,0x00001000,0xAB,0,T
R,0x00001000,,0,T
...

Jede Zeile beschreibt genau einen Speicherzugriff mit Typ, Adresse, Daten, User und Datenbreite.

---

## D. Beantwortung der Pflichtfragen

### 1. Wie unterscheiden sich die von Neumann und Harvard Architetkuren?

Der Unterschied von Harvad Architektur zur von-Neumann-Architektur besteht darin, dass sie Daten und Programme jeweils in getrennten Speichern unterbringt und diese auch mittels getrennter Bussysteme im System integriert. Das sorgt zwar für zusätzliche Kosten durch den Mehraufwand an Hardware – schließlich müssen wir nun die doppelte Menge Speicher und Busse anfertigen – aber es bringt auch mehrere Vorteile mit sich. Der erste ist eine höhere Geschwindigkeit. Zweitens ist die Anfälligkeit für Viren behoben.

---

### 2. In welchen Situationen wird Memory Mapping verwendet?

Memory Mapping (Memory-Mapped I/O / Memory-Mapped Files) wird immer dann eingesetzt, wenn man Speicher und externe Ressourcen so behandeln möchte, als wären sie normaler RAM.

- Sehr große Dateien
- Häufiger Zugriff auf Teile der Datei
- Zufälliger Zugriff (Random Access)

---

## E. Quellenverzeichnis

1. https://studyflix.de/informatik/von-neumann-vs-harvard-786
2. https://en.wikipedia.org/wiki/Memory-mapped_I/O_and_port-mapped_I/O
3. https://en.wikipedia.org/wiki/Memory_controller

---