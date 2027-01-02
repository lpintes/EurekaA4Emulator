# Eureka A4 — stav práce

Reverzné inžinierstvo ROM počítača pre nevidiacich **Eureka A4** (Robotron
P/L, Austrália, 1989) a emulátor, ktorý ju spúšťa.

Tento dokument je nosič kontextu. Zachytáva, čo je zistené, čím je to
doložené, a čo je otvorené. Podrobná mapa hardvéru je v `hardware-map.md`.

**Od 7. 9. 2026 platí jedna zmena v tom, ako sa tento dokument číta.**
Otvorená práca sa eviduje v **beads** (`bd`, prefix `ea4`): `bd ready`
povie, čo sa dá robiť, `bd list --priority 1`, čo horí, a obsah je aj
v `.beads/issues.jsonl`, čo je commitovaný text čitateľný bez `bd`.
Tento dokument zostáva **doložením** — prečo je niečo pravda a čím je to
zmerané. Bead je naň ukazovateľ, nie jeho kópia, a čísla `6.x` sa
nemenia; odkazuje sa na ne zo zdrojákov.

Prakticky to znamená, že sekcia 6 aj poradie v sekcii 8 sa ďalej čítajú
ako rozbor, nie ako pracovný zoznam. Ten je v `bd`. Keď sa niečo z toho
uzavrie, zavrieť patrí **oboje** — bead aj odsek tu.

---

## 1. Zdroj

### Oficiálna dokumentácia (od 24. 8. 2026)

V `eurekatech/` je **Eureka A4 Technical Manual** od Robotronu aj
s vývojárskou diskétou. `TECHMAN1/` má 14 kapitol, 9 príloh a hlavne
zdrojové knižnice s pomenovanými adresami a bitovými maskami
(`IOPORT.LIB`, `SYSEQU.LIB`, `SYSJUMPS.LIB`, `DEVICE.LIB`, `KB.LIB`…).
`TECHMAN2/` je len Borlandov tutoriál k Turbo Pascalu, pre tento projekt
bez hodnoty.

**Zmenené 20. 9. 2026 (`ea4-fo1`): priečinok už nie je v repozitári.**
O obsahu platí všetko vyššie aj nižšie, len leží mimo stromu — je to
materiál Robotronu a Borlandu a projekt sa má dať zverejniť. Cesta je
v premennej `EUREKATECH`, inak `C:\b\eurekatech`; odkazy tvaru
`eurekatech/TECHMAN1/…` čítaj ako relatívne voči nej.

Čo je kde:

- `IOPORT.H` + `IOPORT.LIB` — úplná mapa externých I/O portov
- `DEVICES.10` — volania zariadení vrátane chybových bitov diskety
- `SYSRAM.A` — pomenované premenné SYSRAM
- `MEMMAP.E` — fyzické mapy pamäte piatich variantov stroja
- `FILE-FMT.D` — formáty `.TEL`, `.DIA`, `.MEL`, `.DAT`, `.BAS` a textového procesora
- `PHONEMES.B` — zoznam fonémov, sedí s tabuľkou 64 alofónov na `0x1FE0`
- `READ.COM`, `TP.COM`, `TPS.COM` — dobové binárky, testovacia záťaž pre EurekaDOS

**Pred hádaním sa pozri sem.** Manuál uzavrel štyri z piatich otvorených
otázok a ukázal, že dve „zistenia" odvodené z ROM boli nesprávne.

### ROM

Analyzovaný dump: `C:\b\a4rom.dmp`, 262144 B, MD5 `9aa101ab69fc367e114e1a84b08feea1`.

Do repozitára **nepatrí** (viď `PRAVNE.md`). Nástroje ho hľadajú cez
premennú prostredia `A4ROM`, inak na ceste vyššie.

Dump je **kompletný a neporušený** — všetkých päť modulov má platný 8-bitový
súčtový kontrolný bajt (súčet modulu = 0 mod 256). Overiteľné rutinou
v samotnej ROM na fyzickej `0x1DA90`.

---

## 2. Čo je Eureka A4

Procesor **Hitachi HD64180** (Z180). Bez obrazovky — výstupom je reč.
Kódovanie textu **Kamenický / KEYBCS2**. Táto ROM je česká lokalizácia,
preklad Rudolf Volejník; autori Milan Hudecek, Mike Thompson, Rick Collett.

Operačný systém **EurekaDOS** je klon CP/M 2.2 (v ROM sú doslovné BDOS
hlášky). Aplikácie v ROM: záznamník, hodiny a kalendár, kalkulátor,
komunikácia s modemom a videotexom, telefónny zoznam s vytáčaním, BASIC,
hudobný editor, textový procesor s formátom WordStar, diskové funkcie.
Zabudovaný voltmeter a teplomer (`DVM`, `TIC`, `TIF` v BASICu).

### Moduly ROM

| rozsah | obsah | build |
|---|---|---|
| `00000–09FFF` | program reči | Jan 31 13:42:49 1992 |
| `0A000–0CFFF` | BASIC | Dec 31 11:25:53 1990 |
| `0D000–17FFF` | užívateľské programy | Jul 22 14:33:16 1992 |
| `18000–1FFFF` | operačný systém | Jul 22 14:50:14 1992 |
| `20000–3FFFF` | dáta reči (8-bit PCM) | Dec 04 17:39:25 1990 |

---

## 3. Reč a zvuk

- Fonémový syntetizátor, 64 alofónov v tabuľke na `0x1FE0` (ARPABET-ovský
  štýl, s českými `RZ`, `DJ`, `TJ`, `NJ`, `ZH`).
- Pravidlá výslovnosti a slovník cudzích slov `0x2200–0x3200`.
- 128 KB dát reči je 8-bitové unsigned PCM, znelé úseky majú konštantnú
  periódu 41–45 vzoriek.
- Vstupný jazyk syntetizátora kóduje diakritiku prefixmi: `@` = čiarka,
  `[` = háčik.
- **Generátor tónov je čisto softvérový.** Obsluha prerušenia PRT0 na
  `0x0FB6D` sčíta až štyri fázové akumulátory zo 64-bajtovej tabuľky
  priebehu a vyhodí jeden bajt na DAC (port `88h`). Za behu sa vykonáva
  z kópie v RAM (`7B01D`–`7B051`) a pri hraní melódie beží **11 378-krát
  za sekundu** (RLDR0 = `26`); zmerané histogramom PC, viď 6.10.
- Priebehy: 10 tabuliek po 64 B od `0x0677`, hodnota = bajt − `0x20`,
  rozsah −32..+31. `*0` píla, `*1` sínus, `*8` obdĺžnik, `*9` trojuholník.
- Vzorkovacia frekvencia je φ / (20 × (RLDR0+1)). **Nie je konštantná** —
  firmvér RLDR0 prepisuje za behu (13041-krát počas jedného prechodu
  aplikáciami). Manuál to potvrdzuje: Timer 0 obsluhuje reč **asi
  7,5 kHz** a rýchlosť kolíše podľa výšky hlasu a typu alofónu. Zvukové
  efekty bežia na dvojnásobku zvolenej frekvencie.
  **Doplnené 14. 9. 2026:** veľkú časť tých prepisov robí pravdepodobne
  posuvník rýchlosti, ktorý emulátor držal na pevných `80h` — presne na
  úrovni ticha, kde firmvér reštartuje časovač každú ôsmu vzorku pauzy
  (114 zápisov `RLDR0` na vetu namiesto jedného). Od 6.34 stojí predvolene
  na `84h`; počet sa odvtedy znova nemeral.
- Ten potenciometer nie je len hardvérový: `vmsel_mask` (`B0h` bit 6)
  v nule pripája na komparátor `vm1` práve posuvník rýchlosti reči,
  takže firmvér si jeho polohu vie prečítať.
  **Opravené 14. 9. 2026:** nie v nule, ale v **jednotke** — tak to píše
  `IOPORT.H` (príloha H), tak bit nastavuje firmvér na `004EB` a tak to mal
  aj `machine.cpp`; mýlila sa len táto veta. Ako firmvér posuvník číta a na
  čo ho použije, je v 6.34.
- Heartbeat je Timer 1 na **75 Hz**. Bez neho stroj nezaznamená stlačenie
  klávesu ani neozve echo. Zapisuje aj do `power_latch` a `output_latch`,
  preto sa ich tiene v RAM musia aktualizovať *pred* zápisom na port.
- Príkazový jazyk zvuku: `<frekv>[:<frekv>…][/<trvanie>][*<priebeh>]`,
  parser na `0x1636`. `:` sú súčasné hlasy (max 4), CR oddeľuje príkazy
  vnútri reťazca, prázdny reťazec ukončuje melódiu. `&` sa rozvinie na
  `!%T`, `$` na `!%T77:78`.
- **Rečový modul má na `0100h` vlastnú tabuľku skokov.** Stuby SYSJUMPS od
  `CECFh` (v ROM `1D2CF`) nastavia `L`, prepnú MMU a skočia na `0100h+L`:
  `.speak` je `0103h` → `03C5`, `.spchar` `0106h` → `0304`, `.splush`
  `0109h` → `03C4` a `.spconv` `010Fh` → `02D5`.
- **Prepis reči (`TakeSpeechInput`) berie `.speak` aj `.spconv`** (od
  10. 9. 2026, bead ea4-l16). Kým bral len `0103h`, chýbali v ňom celé vety:
  oznámenie času po F2 („9 hodin“ a po nej „45 minut“) aj „diář“ po
  `Shift+F2`. `.spconv` hovorí obsah konverznej pamäte `C7E2h` po nulový bajt
  (kopírovacia slučka `002E3`) a za celý `sweep` sú cez neho práve tieto tri
  vety — zmerané inštrumentáciou všetkých vstupov tabuľky. Drží to režim
  `rtc` v `integration_test`, overené mutáciou: záznam bez `.spconv` dá
  `cas=chyba`. Test žiada obe vety v poradí, lebo druhá je tá, ktorá visí na
  časovaní: minúty prídu asi milión inštrukcií po hodinách, až keď prvá veta
  dohovorí. Hodiny stroja si pritom nastaví na sedem minút po celej, lebo
  **o celej hodine je minútová veta prázdna** — druhé `.spconv` príde, ale
  v pamäti je len nulový bajt, a stroj povie iba „11 hodin“. ROM slová
  skloňuje („1 HODINA“, „2 HODINY“, „0 HODIN“), preto sa porovnávajú len
  kmene `HODIN` a `MINUT`.
- **`.spchar` sa do prepisu zámerne nedáva.** Znak od `09h` vysloví ako
  ozvenu klávesu (v BASICu „b“), bajt `00h`–`08h` a medzeru použije ako
  index do tabuľky deviatich klikov na `00369` a na `C7E2h` z nej zloží `!%`
  a príkaz. Počas `sweep` dostáva len `07h` pri každom otvorení aplikácie
  a `08h`. Nie je v tom nič, čo by volajúci nevedel sám, a ozvena napísaného
  textu by kontrole typu „prepis obsahuje…“ vedela vyhovieť bez toho, aby
  stroj niečo povedal. Tabuľka je v `hardware-map.md` pri klikoch.

Vyrenderované melódie z ROM sú v `audio/melodie/` (`tools/melodies.py`,
**11 378 Hz** — takt DAC pri melódii, φ/540, viď 6.10), dáta reči ako WAV
v `audio/` (`tools/speech_wav.py`, **7493 Hz** = φ/(20·41), RLDR0=`28h`,
viď 6.1). Celý `audio/` je mimo gitu — sú to prevedené dáta ROM.

---

## 4. Braillove tabuľky

**Tri** 64-bajtové tabuľky, nie dve: `0x1D7A0` (počítačový braill
s číslicami v spodnej časti bunky), `0x1D7E0` (česká literárna sada
s diakritikou) a `0x1D820` (číselný režim, `a`–`j` sú `1`–`0`). Vyberá
medzi nimi rutina na `0x1D784` podľa `C835h` a `C668h`.

Poradie bitov indexu: **bit0 = bod 3, bit1 = bod 2, bit2 = bod 1,
bit3 = bod 4, bit4 = bod 5, bit5 = bod 6** — teda poradie klávesov
perkinsovej klávesnice zľava doprava.

To isté poradie má aj **port `89h`**: ROM tým bajtom tabuľku priamo
indexuje (`1D79C`). Kto by chcel simulovať braillovu klávesnicu, nemusí
prekladať nič — stačí vydať bity na port a ROM si znak nájde sama.

---

## 5. Emulátor

Natívny Windows, mingw64 z msys2, `build.bat`. Jadro je superzazu z80 doplnené
o inštrukcie Z180 (`IN0`, `OUT0`, `MLT`, `TST`, `TSTIO`, `OTIM`/`OTDM`,
`SLP`).

**Doplnené 21. 9. 2026:** msys2 už nie je jediná cesta. Zostaviť sa to dá aj
krížovo z Linuxu a z WSL prekladačom `mingw-w64` cez `build.sh`,
`build-tests.sh` a `run-tests.sh`; výsledok je stále EXE pre Windows, cieľová
platforma sa nemení. Ani jeden zdroják a ani jedno prekladové pravidlo sa
kvôli tomu nemenili — `CXX`, `CC` a `RC` sa podajú ako priradenia na
príkazovom riadku. Odmerané na GCC 13 z Ubuntu 24.04: preklad bez jediného
varovania, osemnásť `PASS`. Tri veci, ktoré to stálo a stoja v `CLAUDE.md`:
priečinok diskety nesmie ležať za `\\wsl.localhost\...`, cesty od
používateľa sa normalizujú podľa tvaru (lebo `wslpath -w` na už windowsovej
ceste vráti ticho nezmysel) a `ROM` s `DISK` dostali v recepte `CHECK_RULE`
úvodzovky.

Tie úvodzovky nie sú vec Linuxu. Recept sa vykonáva shellom, ktorý si `make`
vyberie podľa PATH, a `sh` spätné lomky v necitovanej ceste zje ako escape
sekvencie — takže `mingw32-make check ROM=C:\b\a4rom.dmp` zavolané z bashu
padalo aj na Windows, a hlavička `Makefile` pritom priame volanie výslovne
ponúka. Dávky to zakrývali tým, že cestu vopred prepísali cez `%A4ROM:\=/%`.
Odmerané 24. 9. 2026: s úvodzovkami prejdu obe podoby cesty.

**Doplnené 24. 9. 2026:** vlákno stroja pod takto preloženým EXE **beží** —
overené ručne, emulátor nabootoval a povedal „inicializace eureky“. Stálo to
za meranie: `emulator_thread.o` nie je v žiadnom linkovaní testu, takže
osemnásť `PASS` o vlákne nehovorí nič, a predvolený prekladač na Ubuntu je
variant s modelom vlákien win32.

### Overený stav

Emulátor **nabootuje, vysloví „inicializace eureky" a otvorí všetky
aplikácie z ROM**. Overené sondou (`tests/diag_probe.cpp`, režim `sweep`).

Mapa funkčných klávesov:

| kláves | aplikácia | kláves | aplikácia |
|---|---|---|---|
| F1 | záznamník | Shift+F1 | textový procesor |
| F2 | hodiny a kalendár | Shift+F2 | diář |
| F3 | kalkulátor | Shift+F3 | teplomer |
| F4 | komunikácia | Shift+F4 | voltmeter |
| F5 | telefónny zoznam | Shift+F5 | databáza |
| F6 | BASIC | Shift+F6 | diskové funkcie |
| F7 | hudobný editor | Shift+F7 | spustiť program z disku |
| F8 | adresár disku | Shift+F8 | formátovať disk |
| F9 | režim | Shift+F9 | stav batérie |
| F10 | kde som | Shift+F10 | sebekontrola |

F2 sa pri otvorení neohlási — že to sú hodiny a kalendár, povie až F10.

**Predošlá veta neplatí (10. 9. 2026), a neplatilo ani „(mlčí)“ pri
`Shift+F2` v tabuľke.** F2 pri otvorení povie čas dvoma vetami — „9 hodin“
a keď dohovorí, „45 minut“ — a `Shift+F2` povie „diář“. Obe tvrdenia vznikli
z prepisu reči, ktorý tie vety nezachytával: idú cez `.spconv`, nie cez
`.speak`. Rozpísané v sekcii 3 (bead ea4-l16).
F9 a F10 nie sú klávesy, ale akordy medzerníka a braillových bodov; viď
`hardware-map.md`.

Prompt „ano nebo ne?" odpovedá na **`Y`**, nie na `a` — na `0x19FD1` je
`CP 59h` dvakrát po sebe, zjavne pozostatok z anglickej verzie.

### Opravené počas analýzy

1. **`BIT b,(HL)` robil zápis do pamäte.** `exec_opcode_cb` zapisoval
   operand späť bezpodmienečne. Na kremíku `BIT` žiadny zápisový cyklus
   nerobí. Doplnená podmienka `x_ != 1`.
2. **`OTIM`/`OTDM` posielal B na horný bajt adresy.** Na Z180 tam patrí
   nula; tento stroj horný bajt dekóduje (hodiny na `0190h`/`0290h`).
2. **DMA kanál 1 sa neemuloval** (obsluha `DSTAT` testovala len bit 6).
3. **DMA obchádzalo ochranu pamäte** a mohlo natrvalo poškodiť obraz ROM,
   ktorý `Reset()` neobnovuje.

### Opravené po získaní manuálu

Formátovanie diskety **prejde celé** a stroj ohlási „formátování
skončeno". Tým sú prvýkrát naozaj vykonané DMA kanál 1 aj príkaz Write
Track — kód, ktorý bol napísaný, ale nikdy nespustený. Vyžiadalo si to
šesť opráv, každá odhalená až tou predchádzajúcou:

1. **INTRQ radiča bol na porte `A8h` bit 1.** Tam ale patrí komparátor
   batérie a nastavený bit znamená *vybitú batériu*. Preto každý diskový
   príkaz končil hláškou „slabá baterie" — a preto zdvihnutie prahov na
   `E0h` nič nezmenilo, lebo o výsledku rozhodoval `fdcIntrq_`, nie prah.
   Zrušené; INTRQ sa na `A8h` nedá čítať.
2. **Type I príkazy nehlásili INDEX.** Slučka na 19828 pýta po seeku bit 1
   *stavového registra radiča* (98h), nie portu `A8h`. Doplnené
   `TypeOneStatus()`: INDEX pri vloženom médiu (pripojený priečinok aj
   disketa v RAM sú vždy vložený a točiaci sa disk), TRACK 00 podľa
   stopy. Bez média INDEX nepríde — viď 6.6.
3. **DMA sa spúšťala pri zápise do DSTAT.** Firmvér ale povolí DMA
   (19ED1) **skôr**, než vydá Write Track (19EE8), takže celá stopa
   odtiekla do radiča, ktorý ešte neprenášal, a BUSY nikdy nezhaslo.
   Kanál sa teraz „zaparkuje" a rozbehne až keď radič dáta naozaj chce.
4. **Zaparkovanie nerozlišovalo smer.** Nevyprázdnený buffer po
   overovacom čítaní vyzeral ako radič čakajúci na dáta, takže druhý
   Write Track opäť prišiel o obsah. `FdcWantsDma()` teraz porovnáva smer
   prenosu z DCNTL s tým, či radič zapisuje.
4. **Čítacie príkazy držali BUSY, kým buffer niekto nevyprázdnil.**
   Skutočný WD177x sektor dočíta aj bez obsluhy DRQ — nastaví Lost Data,
   ale BUSY zhasne. Firmvér po formáte overuje stopu bez DMA, takže na
   starom modeli visel na 19EF3. Čítania teraz končia stavom DRQ bez BUSY.
5. **Krokovacie príkazy (`20h`–`70h`) sa neemulovali.** Formát chodí po
   disku Step In (`50h`), nie seekom, takže sa všetkých 160 stôp
   zapisovalo na stopu 0. Doplnené vrátane príznaku U a smeru kroku.

Naviac: overovacie čítanie práve naformátovanej stopy uspeje aj mimo
obrazu 800 KB. Firmvér zapíše **162 logických stôp** (0–161, teda
o cylinder viac, než má dátová oblasť) a každú si overí; skutočná
mechanika sa na cylinder 80 posunie a práve zapísanú stopu prečíta.

Zmerané po oprave: 162 zápisov stopy, 1620 overovacích čítaní, 81 krokov,
žiadna stopa zapísaná dvakrát.

Ďalej opravené podľa manuálu:

- **RTC dostal zapuzdrenie.** Čítanie registra `90h` zapuzdrí ostatné,
  takže dávkové čítanie nepreskočí sekundu. Poradie registrov zostalo —
  bolo správne, viď `hardware-map.md`.
- **Adresný priestor zúžený na 19 bitov** (`kPhysicalMask = 0x7ffff`).

### Klávesnica prepísaná

Funkčné klávesy nerobili v BASICu ani v hudobnom editore nič a šípka
v adresári disku hlásila „opouštím adresář disku". Boli to štyri
nezávislé chyby a každá z nich sama stačila na nezmysel:

1. **Kurzorové klávesy sa vydávali na porte `89h`.** Tam sú braillove
   body, kurzory sú na `8Ch`. Šípka vľavo tak bola bod 3 a stroj
   poslušne vykonal, čo braillov znak v tej aplikácii znamená. Text
   prílohy H si riadky 0 a 2 prehodil; rozhodla ROM, viď
   `hardware-map.md`.
2. **Stlačenie trvalo 25 skenov, nie čas.** Skeny počítala aj obsluha
   generátora tónov (00642), ktorá beží rýchlosťou DAC — kláves stlačený
   počas tónu tak zhasol za tri milisekundy a heartbeat na 75 Hz ho
   nikdy nevidel. Preto nefungoval hudobný editor. Stlačenie teraz trvá
   **120 ms hosťovského času** a pustenie 80 ms, aby ROM videla aj to.
3. **Klávesy s bitom 7 sa pri čakaní BIOS-u podstrčili priamo do
   `keys_`.** Lenže ROM s nimi robí oveľa viac, než že ich podá
   programu: dekóduje ich vo svojom heartbeate a MODE, WHERE aj
   prepínanie aplikácií platia všade. Skratka ich v BASICu umŕtvila.
   Teraz idú vždy cez porty klávesnice a `InterceptBios` na čas ich
   priechodu prepúšťa konzolový vstup ROM-ke.
4. **F9 a F10 nevydávali vôbec nič** — hľadali sa medzi ôsmimi
   funkčnými klávesmi, kde nie sú. Sú to akordy medzerníka a bodov
   (1D541).

Naviac: ALT je medzerník, a keďže dekodér zlučuje všetko stlačené do
troch tikov do jedného akordu, medzerník musí ísť dole o skúsenosť
skôr. Emulátor preto ALT-akord stláča na dvakrát (80 ms + 120 ms).
Držaný kláves sa nepremieňa na sériu ťuknutí, ale predlžuje stlačenie,
takže opakovanie robí typematic ROM (1 s, potom 7,5-krát za sekundu),
nie Windows. Ak hostiteľ hlási aj pustenie klávesu — konzola áno —
`ReleaseKey` stlačenie skráti na 40 ms, aby ťuknutie neodpovedalo
oneskorene.

Overuje to `integration_test ROM DISK kbd`: prejde 38 kódov, ktoré
vie hostiteľská klávesnica vyrobiť, a porovná ich s tým, čo dekodér ROM
zapísal na C638h. Bez neho sa prehodený riadok nijako neprejaví — nič
nezahlási chybu, len sa deje niečo iné.

Každý kód musí začať na stroji, ktorého sa nič iné nedotklo, a nie je to
opatrnosť pre opatrnosť: **tie klávesy konajú**. Kým boli kurzory na
porte 89h, dekódovali sa ako braillove body a aplikácia urobila, čo bod
znamená — šípka vľavo bola bod 3, čiže v adresári disku „opouštím
adresář". Jedna zle dekódovaná klávesa tak odniesla stroj tam, kde sa
ďalšia nedala dekódovať vôbec, a jedna chyba sa vrátila ako
tridsaťosem. Tá izolácia je to, vďaka čomu je regresia čitateľná.

Získavala sa ale rebootom, čo stálo 8M inštrukcií na klávesu, spolu asi
300M a dve tretiny celého behu `kbd`. Teraz sa bootuje raz a pred každou
klávesou sa stav obnoví z kópie (`EurekaMachine::CopyStateFrom`).
Zmerané: všetkých 38 kódov sa dekóduje rovnako a `kbd` spadol z 27 s na
11 s. Jediná vec, ktorú kópia neprenesie, je `cpu_.userdata` — ukazuje
na stroj a musí ukazovať na ten, ktorý stav prevzal; inak by callbacky
obnoveného stroja siahali do snímky.

Tú istú snímku používajú aj `CheckBraille`, `CheckBrailleShiftSpace`
a `CheckAltGr`. Merateľne to už nepridá skoro nič — tri booty sa v
rozptyle stratia — ale nie je dôvod ich platiť.

**`CheckPcKeyboard` snímku použiť nesmie** a to je vecné, nie
kozmetické: predmetom tej kontroly je práve boot. Dva break kódy musia
čakať skôr, než stroj vykoná prvú inštrukciu, lebo overujú, že
neprežijú príkaz Reset — a kým existuje snímka, ROM sa už dávno
rozhodla, či je klávesnica pripojená.

Pozor pri meraní na tomto stroji vôbec: procesor vie spadnúť na 1200 MHz
z 2601 a zostať tam. Čísla namerané v takom stave sa s ostatnými
porovnať nedajú, aj keby vyzerali rozumne. Overuj takt počas záťaže,
nie v pokoji — v pokoji hlási minimum vždy.

### Dva režimy písania

Toľko, koľko mal stroj klávesníc. Prepína sa medzi nimi `F11`, `Ctrl+K`:

| režim | čo je pod rukami |
|---|---|
| **externá klávesnica** (štartový) | všetko ide scancodmi po sériovom porte, ROM si prekladá sama |
| **braillovská klávesnica** | dvadsať klávesov: body na `F D S J K L`, medzerník, funkčné, kurzory, shift |

**Default zanikol 26. 8. 2026** (6.11). Nebol to režim stroja, bola to
obchádzka: text z neho išiel skratkou do fronty ROM, čo skutočná Eureka
nevedela urobiť, a keď sa zrušilo parkovanie, prestal fungovať aj tak.
Štartuje sa v **exterke**, teda v stave „Eureka s pripojenou klávesnicou".

**Od 16. 9. 2026 to platí len pre stroj bez nastavení** (ea4-0vw). Režim
klávesnice sa ukladá do `nastavenia.txt`, takže sa štartuje na tej
klávesnici, na ktorej sa skončilo; slovo „(štartový)" v tabuľke vyššie
hovorí o prvom spustení, keď si emulátor nemá čo pamätať. Prepínače
`--braille` a `--pc` zapamätanú voľbu prebijú. Zvyšok je v 6.18,
v podsekcii „Čo zostáva".

Cena, ktorú 6.11 za to priznávala — že sa nebude dať napísať
`ľ ĺ ŕ ô ä Ľ` — **žiadna cena nebola**. Preverené pred zrušením, ako si
tá poznámka pýtala: v Kamenických majú tie znaky kódy `8C 8D AA 93 84 9C`,
teda všetky nad `7Fh`, a staré `QueueKey` posielalo každý taký bajt do
`PressMembraneKey`. Napísať sa nedali nikdy — stlačili sa ako akord.
Napísať `ä` znamenalo šípku vľavo a napísať `Á` (`8Fh`) štyri kurzory
naraz, teda vypnutie stroja.

~~`Ctrl+K` a nie `Ctrl+Shift+K`~~ — a od 28. 8. 2026 `F11`, `Ctrl+K`, lebo
okno už Eureke `Ctrl+písmeno` neberie vôbec (viď 6.18). Meranie, ktoré
k tomu patrí, platí ďalej a je dobré ho mať: ROM na exterke Ctrl+písmeno
**rešpektuje**, dekodér ho na `1DE0E` maskuje cez `AND 1Fh` na riadiaci
znak. Zmerané, že sa písmeno nenapíše: `a`, `b`, Ctrl+K, `c`, `d` dá riadok
„abcd". Žiadna aplikácia ROM na to viditeľne nereaguje — ale rozhodovať
sa podľa toho už netreba, hosť tie kódy dostáva.

### Braillovská klávesnica

`F11`, `Ctrl+K` prepne písanie na šesť bodových klávesov: `F D S` sú
body 1, 2, 3 a `J K L` body 4, 5, 6, medzerník zostáva medzerníkom.
**Písmená sa v tomto režime nepíšu** — kto v ňom chce písať, píše bodmi,
tak ako na stroji. Stlačené `a` neurobí nič a pri `--diag` to trasovanie
klávesov povie, lebo inak je „nič" na nerozoznanie od „kláves neprišiel".
S textom padlo aj Ctrl+písmeno, a nie je to strata: na tejto klávesnici
riadiaci kláves nie je, riadiace znaky sa na nej robia akordom.
Akord sa zbiera, kým sú prsty dole, a vydá sa naraz pri pustení
posledného — to je perkinsovské správanie a `ReleaseKey` ho umožňuje.

**Toto už neplatí (11. 9. 2026, ea4-v1j).** Hostiteľ akord nezbiera do
jedného rámca odoslaného pri pustení posledného prsta — drží živý stav
troch riadkov matice (`HoldMembrane`, `machine.h`) a ROM vidí každú zmenu
tak, ako na kremíku. Odmerané oboje, čo si k tomu pýtal majiteľ
(7. 9. 2026): postupné pridávanie bodov 1, potom 2, potom 4 je pri
každom kroku počuteľné — vidno to len na `zvuk`, nie v prepise reči,
lebo ozvena ide cez `.spchar` (sekcia 3) — a pustenie jedného bodu z troch
držaných je ticho, keď sa matica vráti do stavu, ktorý už bola videla.
Čo sa napíše, keď sa zvyšok pustí, **nie je** posledný stav pred pustením
— je to zjednotenie všetkých bodov, ktorých sa počas jedného súvislého
stlačenia dotkli prsty. Akord 1-2-4 dá „f" bez ohľadu na to, ktorý bod sa
pustí prvý; pôvodná spomienka na „b" pri čiastočnom pustení sa pri meraní
(sondou aj naživo v emulátore) nepotvrdila — bez skutočného stroja sa
nedá rozhodnúť, či ide o nepresnosť spomienky, alebo o niečo, čo
klávesnica PC vlastnou obmedzenou rollover schopnosťou nevie predviesť.
Drží to `integration_test … akord`.

**Shift patrí do akordu, nie len vedľa neho** (doplnené 26. 8. 2026).
Je to dvadsiaty kláves braillovej klávesnice a leží na riadku `8Ch`,
bit 6. Dekodér ROM ho číta na dvoch miestach a obe robia niečo, čo sa
bez neho nedá vyrobiť vôbec:

- `1D60C` — pri bodovom akorde pošle písmeno cez `D72D`, takže vznikne
  **veľké písmeno**. Zmerané: tie isté štyri akordy dajú bez shiftu
  „ahoj" a so shiftom na prvom „Ahoj".
- `1D52F` — pri **samotnom medzerníku** nevydá medzeru, ale `1Bh`, teda
  **Escape**. Zmerané: `C638h` = `1Bh`. Je to jediný kód na tomto stroji,
  ktorý potrebuje dva riadky naraz, a preto je to zároveň najostrejšia
  skúška, či hostiteľ shift naozaj stláča ako kláves.

Kým `PressBraille` písal len riadok `89h`, nebolo dostupné ani jedno.
Hostiteľská strana shift zbiera po celý akord, na stlačeniach aj
pusteniach: kto pustí shift skôr než posledný bod, ten posledný záznam
už `SHIFT_PRESSED` nenesie.

**A patrí aj vedľa akordu — ako držaný kláves** (doplnené 28. 8. 2026,
nahlásené používateľom). Predošlý odsek je pravdivý a bol neúplný: shift
zbieraný do akordu stačí na všetko, čo akord vyrába, ale **samotný shift
sa do stroja nedostal vôbec**, a to je tretia vec, ktorú tento kláves na
Eureke robí — **zastaví reč**. V braillovskom režime to bol bežný spôsob,
ako sa pozastavilo plynulé čítanie v textovom procesore.

Cesta je celá mimo dekodéra klávesnice:

- `C621h` je `FFh` **len počas reči** — nastaví sa na `002D5` pri spustení
  dávky a vynuluje na `0055E`, keď dohovorí.
- Nový stlačený kláves ho skopíruje do `spabrt` (`C620h`). Robia to dve
  miesta nezávisle: vzorkovacia slučka syntetizátora na `0063D` (`OR (HL)`
  / `CP (HL)` proti tieňom `C62E`–`C630`, teda „má port bit, ktorý tieň
  nemá?") a zachytávacia rutina heartbeatu na `1D216` (`CPL` / `AND B`).
- `SYSJUMPS.11` to pomenúva priamo: `.sprem` vracia, koľko znakov sa
  nestihlo povedať, „**used by Word Processor to calculate what word was
  being spoken when 'continuous speak' mode is aborted**".

Dôležité pri tom je, že tieň `C62E`–`C630` sa plní **surovým** bajtom
(`LD (HL),B` na `1D22A`), zatiaľ čo maska `0Fh` sa týka len záchytu pre
dekodér. Preto shift v tieni je, hoci v kóde klávesu nie je — a preto
stlačenie shiftu je pre vzorkovaciu slučku viditeľná zmena.

Odmerané na bežiacej ROM: bez shiftu trvá veta „hlavní menu" **783 493**
krokov; so shiftom stlačeným na kroku 200 000 padne `spabrt` po 2 390
krokoch (asi 0,4 ms, lebo slučka beží rýchlosťou DAC) a veta končí na
**202 880**. Je z toho test `CheckBrailleShiftStopsSpeech` v režime `kbd`;
overené aj to, že po odpojení shiftu na porte zvoní.

Riešenie na strane emulátora je `HoldShift(bool)`: bit `40h` sa **prilepí
k riadku `8Ch` pri čítaní portu**, mimo frontu rámcov. Fronta je
postupnosť, ktorú stroj prehráva, kým shift je kláves, ktorý používateľ
drží cez celú tú postupnosť — sú to dve rôzne veci a nepatria do jednej
štruktúry. Rámec, ktorý si bit nesie sám (akord veľkého písmena), sa tým
nemení, takže `PressBraille` zostal ako bol.

**Shift už nie je jediný kláves mimo frontu (11. 9. 2026, ea4-v1j).** Bol
to precedens — komentár pri `membraneShift_` to hovoril priamo — a teraz
platí pre zvyšných devätnásť klávesov cez `HoldMembrane`. Shift zostal
oddelený zámerne, nie zabudnutý: nejde cez debounce frontu, ktorou
`HoldMembrane` prechádza (`kHoldStepMs`), lebo naň nič nebrzdí — pozri
komentár nad `HoldShift` v `machine.h`.

**`kHoldStepMs` už neexistuje (26. 10. 2026, ea4-atx).** Držanie každého
stavu 40 ms bolo príčinou oneskorených a stratených akordov. Živá vrstva
teraz drží len body obratu (vrchol akordu a prázdnu maticu medzi akordmi),
stavy po ceste prejdú hneď — viď 6.57.

Overené aj to, čo sa dalo pokaziť: `Shift+F9` a `Shift+F10` sú akordy
medzerníka, ktoré shift bit zámerne nenesú, a s držaným shiftom
dekódujú **rovnako** („nabitá", „sebekontrola"). Naopak `F1` sa
s držaným shiftom stane `Shift+F1` („textový procesor" namiesto
„záznamník") — to nie je chyba, to robí aj skutočný stroj.

Hostiteľ shift **synchronizuje, neprepína**: pri každej klávesovej
udalosti nastaví `HoldShift` podľa živého `SHIFT_PRESSED`, a to **pred**
strážou na Ctrl. Akcelerátorová tabuľka zje stlačenie, nikdy nie
pustenie, takže prepínanie by shift raz nechalo dole navždy a odvtedy by
sa potichu písali samé veľké písmená. Nuluje sa aj pri prepnutí režimu
a strate fokusu.

Emulátor **neprekladá nič**. Pošle šesť bitov na riadok `89h`, shift na
`8Ch` a znak si nájde ROM sama (`1D79C`), takže fungujú všetky tri
tabuľky vrátane číselného režimu aj akordy s medzerníkom, o ktorých
nevieme. Doložené: štyri akordy napíšu v textovom procesore „Ahoj"
a `Home` to prečíta späť — presne to robí `integration_test … kbd`.

**Doplnené 11. 9. 2026 (ea4-cb4, ea4-e9k) — dva z týchto akordov už
zmerané sú.** `medzerník+F1`…`F8` sa dekóduje ako Alt+Fn (bit `k_alt`,
`1D4F3`): meno funkcie sa povie, ale aplikácia sa nespustí. Overené na
`medzerník+F4`: povie „komunikace" (rovnako ako samotné F4), no
nasledujúci samostatný F1 dá „zaznamnik" — sme stále v hlavnom menu,
zatiaľ čo po samotnom F4 dá F1 „vloz telefonni cislo" (sme v komunikácii).
`medzerník+hore/dole` číta celý riadok (A1h/A2h), presne ako v sekcii
„Čítacie klávesy textového procesora". `medzerník+Home/End/PgUp/PgDn`
reagujú (nie sú ticho), ale čo presne čítajú, zmerané nie je: v
`eurekatech/` nie je používateľský návod k textovému procesoru a
jednoriadkový testovací text nevie rozlíšiť „riadok" od dlhšieho úseku —
neodhadovať.

**Kurzory sa v tomto režime chordujú tiež** a je to tak zámerne: kto píše
na braillovej klávesnici, čaká, že sa aj kurzory budú správať ako na
Eureke. Nie je to zvláštnosť tohto režimu — chordovanie je zapnuté všade
okrem exterky, kde sa scancody prekladajú po jednom a chordovať sa
nedajú (viď „Vypínanie stroja").

**Mechanizmus je od 11. 9. 2026 iný, záver rovnaký.** Predošlý odsek
opisoval odosielanie hotového rámca — jeden kurzor ide hneď, druhý ho
zmení na čakajúci akord. Teraz kurzory (aj F1–F8) žijú v tej istej živej
vrstve ako bodky (`HoldMembrane`), takže ROM vidí zmenu okamžite, nie až
pri pustení. Skladanie viacerých kurzorov naraz (napr. Home = hore+vľavo)
funguje rovnako ako predtým, len bez čakania na pustenie — pozri ea4-v1j.

### Čítacie klávesy textového procesora

Od majiteľa, a potom zmerané, lebo testy sa o ne opierajú. Riadok
**nečíta šípka hore** — tá povie len znak pod kurzorom. Riadok prečíta
**medzerník + šípka hore**, teda kód `A1h`.

Napísané „Ahoj Svete", kurzor na konci, a stlačené jedno:

| kláves | kód | povie |
|---|---|---|
| medzerník + hore / dole | `A1h` / `A2h` | „Ahoj Svete." — **celý riadok** |
| Home | `85h` | „Svete " — slovo, v ktorom je kurzor |
| End | `86h` | „Ahoj " |
| shift + hore | `91h` | „strana 1" |
| šípka hore / dole | `81h` / `82h` | nič, len klik `!%E1` |
| šípka vľavo / vpravo | `84h` / `88h` | klik; na okraji navyše `!%E7` |

Na externej klávesnici je to **ľavý Alt + šípka hore** a overené je to
zmeraním, nie odvodením: ROM na `1DD9E` prisadí k šípke bit 5, keď je
v `C670h` bit 3 (ľavý Alt, `DF05[38h]` = `F8h`), takže z `81h` vznikne
to isté `A1h`, ktoré robí medzerníkový akord. Odoslané ako `38 E0 48
E0 C8 B8` stroj povie „Ahoj Svete.".

Pozor na to pri testoch: `tests/README.md` roky tvrdil, že `kbd` si
nechá „prečítať riadok". Nechá si prečítať **slovo**. Test tým neprešiel
omylom — píše jedno slovo, takže je to to isté — ale popis bol nesprávny
a je opravený.

### Klávesnica IBM PC na sériovom porte

`F11`, `Ctrl+K` prepne hostiteľskú klávesnicu na tú, ktorá sa k Eureke
pripájala zvonku. Emulátor **neprekladá zase nič**: Windows dáva
v `wVirtualScanCode` rovno scancode XT sady 1 a príznak `ENHANCED_KEY`
je na drôte prefix `E0h`, takže je to vodič, nie tabuľka.

Cesta v ROM: prerušenie CSI/O → vektor `C18C` → `CD62` naplánuje úlohu
`D409` → `DD2E`. Tam sa scancode preloží tabuľkami `DF05` (základná),
`DF5E` (shift) a `DF98` (pravý Alt), rozšírené kódy tabuľkou `DFD6`.

Dve pasce, ktoré zlyhávajú **potichu** a stáli celý večer; podrobne
v `hardware-map.md`:

1. **Prijatie bajtu zhodí `RE`** — je to vlastnosť 64180, preto ROM
   prijímač po každom bajte znovu zapína (`1E012`). Bez toho zožerie
   zahadzovacie čítanie `TRDR` na `1DFFE` druhý bajt sekvencie `E0h`:
   písmená chodia, šípky nie.
2. **Reset (`FFh`) musí vyprázdniť frontu.** Inak stačí kláves pustený
   pred prvou inštrukciou stroja — Enter, ktorým sa emulátor spustil —
   a ROM si namiesto `AAh` vytiahne break kód, usúdi, že klávesnica nie
   je pripojená, a prijímač vypne natrvalo.

Čo z toho plynie a je prekvapivé: **ROM očakáva českú QWERTZ
klávesnicu.** Na `15h` je `z` a na `2Ch` `y`, nezhiftovaná číselná rada
dáva `ěščřžýáíé` a číslice sú až so shiftom. Pravý Alt je modifikátor
pre `@ # $ ~ ^ & * { } [ ] ' \``. A ROM si sama mapuje aj funkčné
klávesy a kurzory na kódy Eureky (`DF05` od `3Bh`: F1–F10 → `C0h`–`C9h`,
šípky, Home, End, PgUp, PgDn, Insert, Delete).

Model v emulátore je malý, lebo hardvér je malý: `CNTR` bit 7 je EF,
bit 6 EIE, bit 5 RE, bit 4 TE. Bajt sa doručí, keď je RE zapnuté
a predchádzajúci je vyzdvihnutý; čítanie `TRDR` EF zhodí; pri EIE sa
vyvolá prerušenie s vektorom `0Ch`.

Dve veci, na ktorých to stálo:

- **Odpoveď `AAh` musí meškať.** ROM po vydaní `FFh` (Reset) zapne
  prijímač a urobí *zahadzovacie* čítanie `TRDR` (18841). Odpoveď
  doručená okamžite by v ňom zmizla a stroj by usúdil, že klávesnica
  nie je. Emulátor ju dá o 30 ms, čo je hlboko pod timeoutom asi 180 ms
  na 18847.
- **Stroj nesmie byť zaparkovaný.** Kým `InterceptBios` zastavoval CPU
  na čakaní na kláves, scancode nemal ako doraziť — prerušenie sa nemalo
  kedy vyvolať. Riešil to `HardwareInputBusy()`, ktorý parkovanie vypínal,
  kým bol vstup na ceste cez hardvér. Parkovanie aj tá poistka zanikli
  spolu s defaultom; procesor beží stále, tak ako na stroji.

Skratka, ktorá tu roky stála, je preč aj s režimom. Slovenské
`ľ ĺ ŕ ô ä Ľ` sa napísať nedá — v tabuľkách klávesnice PC (`DF05`,
`DF5E`, `DF98`) ani v braillových (`D7A0`, `D7E0`, `D820`) tie znaky nie
sú, sú tam len české `é č ě ž ů ý á í ú ň š ř`. Je to česká ROM, takže
slovensky nevedela písať ani skutočná Eureka. Že to vedel default, sa
roky písalo aj sem a **nebola to pravda**; ako to bolo naozaj, je pri
dvoch režimoch písania v sekcii 5.

#### Dve pasce okolo AltGr (nájdené a opravené 26. 8. 2026)

Hlásené z používania: po pravom Alte zostane pravý Alt akoby stlačený.
Diagnostikované zo záznamu `--diag`, obe pasce zmerané, obe boli naše.

**Prvá: Windows na pustení AltGr nehlási `ENHANCED_KEY`.** V zázname je
to čierne na bielom — stlačenie príde so `stav=0109h` (`0100h` je
`ENHANCED_KEY`), pustenie so `stav=0000h`. `SendScanCode` sa podľa toho
príznaku rozhodoval, či predradiť `E0h`, takže poslal `E0 38` a späť už
len holé `B8`. A holé `B8` ide v ROM druhou cestou: `AND 7Fh`, `DF05[38h]`
= `F8h`, teda **ľavý** Alt, a zhodí bit 3. Bit 4, ktorý nastavilo `E0 38`,
zostane navždy. Zmerané na `C670h`: po `E0 38` je `10h`, po holom `B8`
stále `10h`, po `E0 B8` konečne `00h`.

**Druhá: Windows k AltGr pridáva ľavý Ctrl.** Na rozloženiach, ktoré
AltGr majú, sa robí ako Ctrl+Alt a hlási sa oboje. Skutočná klávesnica PC
po drôte pošle **len pravý Alt**, takže ten Ctrl je artefakt hostiteľa
a nesmie na drôt: so stlačeným Ctrl ROM na `1DE16` maskuje každý znak nad
`3Fh` cez `AND 1Fh`. Zmerané: AltGr+`2` bez neho napíše `@`, s ním
nepríde **nič** (`40h AND 1Fh` = `00h`).

**Oprava nie je záplata na `E0`, je to zmena zdroja pravdy.** Modifikátory
sa už nepreposielajú ako udalosti; `SendScanCode` ich preskakuje
a `SyncModifiers` ich odvodzuje z `dwControlKeyState`, ktorý Windows hlási
pri **každom** zázname. Rozdiel proti tomu, čo stroj drží, sa dopošle —
najprv pustenia, potom stlačenia. Tým zaniká celá trieda týchto chýb,
vrátane pustenia strateného pri strate zamerania okna; je to ten istý
problém, kvôli ktorému existuje `ForgetStaleArrows` pre kurzory.

Padla s tým aj tretia, menšia: skratka `Ctrl+K` sa spúšťala pri AltGr+K,
lebo `ctrl` bol vtedy pravda. Skratky teraz čítajú ten istý `WantedModifiers`
ako stroj, takže Ctrl z AltGr nevidia.

Drží to `integration_test ROM DISK kbd`, časť `altgr`: v BASICu napíše
AltGr+`2` a hneď za tým ten istý kláves sám, a čaká `40 88` — teda `@`
a `ě`. Odskúšané mutáciou: keď sa pustenie pošle holým `B8`, príde `40 40`,
lebo AltGr zostal visieť. Majiteľ opravu odskúšal aj ručne.

### Vypínanie stroja

Eureka sa vypínala **štyrmi kurzorovými klávesmi naraz z hlavného menu**:
zahlásila „konec" a zhasla. Emulátor to teraz robí tiež. Celá cesta
v ROM je rozpísaná v `hardware-map.md` pri porte `B8h`; sem patrí, čo
z nej plynie pre model.

- Kód klávesu je **8Fh** (`k_udlr` v `KB.LIB`) a jediný test naň je
  `CP 8Fh` na 18154, v slučke hlavného menu. Inde chord nerobí nič.
- Vypnutie ide cez **odpočítavadlo nečinnosti** `C66Ch`. Chord ho
  nastaví na 1, takže vypne najbližší tik heartbeatu; bez klávesu
  odpočíta reload `57E4h` = 22500 tikov = **presne 5 minút** a 30 sekúnd
  vopred zahrá výstražnú znelku. Je to teda **jeden mechanizmus**, nie
  dva.
- Samotný vypínač je `IN A,(B8h)` na 1D144 s `JR $-2` za ním. Kým bol
  port bez modelu, emulátor v tej dvojici inštrukcií točil navždy,
  s vypnutými prerušeniami: ticho, hluchý a s vyťaženým jadrom.

Čo robí emulátor teraz: `Step()` vráti `false` a stroj **stojí celý**,
ako keď zhasne napájanie. RAM ani hodiny sa nemažú — na skutočnom stroji
majú vlastné napájanie, ktoré sa nikdy neodpájalo (`GLOSSARY.TXT`), a
práve preto vie firmvér nadviazať tam, kde používateľ skončil. `main.cpp`
počká, kým dohrá „konec" (`AudioPlayer::Close()` volá `waveOutReset` a
inak by koncovku odrezal), zapíše disk a skončí.
*Od 29. 10. 2026 (6.61):* `Close()` zastaví prúd WASAPI, nie waveOut;
koncovku by odrezal rovnako, takže čakanie platí ďalej.

**Posledná veta už neplatí (9. 9. 2026).** Emulátor po vypnutí
neskončí: okno zostáva otvorené, vlákno stroja beží ďalej a späť ho
zapne `Ctrl+P` teplo alebo `Reset` studeno. Dôvod je v 6.31, ktorá je
celá uzavretá a v archíve. Zvyšok odseku platí — o modeli sa nezmenilo
nič okrem toho, že `Reset()` sa rozdelil na studenú a teplú polovicu;
zmenilo sa hlavne to, čo s ním robí hostiteľ.

**Pozor pre každého, kto píše slučku okolo `Step()`.** Vypnutý stroj už
neprikročí, takže `cycles()` ani `instructions()` sa nehýbu a slučka
tvaru „bež, kým nevyprší rozpočet" sa **zacyklí**. `RunUntilPrompt`
v sonde aj v integračnom teste to už ošetrujú.

Ako sa to dá vyvolať z hostiteľa: kurzorové klávesy sú **jedna
klávesnica, nie štyri klávesy** — ROM ich číta ako bitovú množinu na
riadku `8Ch`. `main.cpp` preto jeden kurzor pošle hneď (aby navigácia
zostala okamžitá a typematic ROM ďalej opakoval), ale keď na ňom pristane
druhý prst, čaká na pustenie posledného a pošle zjednotenie — presne ako
braillovský akord. Že sa ten prvý kláves stihol vydať sám, nie je chyba:
na skutočnej membráne vyzerajú prsty dopadnuté o viac než jeden sken
rovnako.

Jedna poistka tam je zámerne: keď okno stratí zameranie uprostred
stlačenia, pustenie klávesu dostane niekto iný a emulátor by ten kurzor
navždy považoval za držaný — a tým by umŕtvil všetky ďalšie jednotlivé
šípky. Sada stlačených sa preto zabudne, ak z nej dve sekundy nič
nepríde. Windows držaný kláves opakuje asi tridsaťkrát za sekundu, takže
skutočne držaný prst sa tak nikdy nestratí, a dve sekundy sú zároveň nad
najdlhším oneskorením prvého opakovania, aké Windows ponúka — pomaly
skladaný akord sa teda nerozpadne.

V režime **externej klávesnice** sa stroj vypnúť nedá, a je to tak
správne — skutočná Eureka to tiež nevedela, `8Fh` nie je ani v jednej
z jej štyroch prekladových tabuliek scancodov.

Drží to `integration_test ROM DISK power`: stlačí 8Fh, počká na „konec",
a overí, že stroj stojí, že `C45Ah` je `FFh` a že sa počítadlá naozaj
zastavili. Odskúšané mutáciou — keď sa `B8h` vráti k `return 0xff`,
test spadne na dvoch z tých kontrol.

#### Uzavreté: znaky nad 7Fh sa stláčali ako akordy

Preverené 26. 8. 2026, tesne pred zrušením defaultu, ako si táto poznámka
pýtala — a dopadlo to opačne, než znel predpoklad. Staré `QueueKey`
posielalo každý bajt s bitom 7 do `PressMembraneKey`, takže **žiadny
akcentovaný znak sa v defaulte nikdy nenapísal**: `ä` (`84h`) bola šípka
vľavo, `Á` (`8Fh`) štyri kurzory naraz, teda vypnutie stroja, a `ľ ĺ ŕ ô Ľ`
(`8C 8D AA 93 9C`) nejaký iný kurzorový akord.

Tvrdenie, že default je jediná cesta k `ľ ĺ ŕ ô ä Ľ`, teda nebolo len
neúplné, bolo nesprávne. Cesta k nim neexistovala. `QueueKey` dnes berie
už len kódy klávesov, text ide výhradne cez `QueueText`, a otázka tým
zaniká.

### Diagnostika

`--diag` zapne záznam: zahodené zápisy pod `kRamBase`, externé porty bez
modelu, interné registre Z180 bez správania, zmeny troch riadiacich
latchov po bitoch, kruhový záznam 512 udalostí. Výpis `F11`, `Ctrl+D`
alebo pri ukončení. Voliteľné trasovanie konkrétnych portov aj vtedy, keď
ich model implementuje (`Diagnostics::set_trace`).

Pri **vypnutej** diagnostike `Ctrl+D` nič nevypisuje a povie to dialógom;
prečo práve dialógom a prečo z vlákna okna, je v 6.20.

Aktuálny stav: **žiadne externé porty bez modelu** naprieč všetkými
aplikáciami. Zahodené zápisy sú jediné tri, na `1C1FA`–`1C1FC` z adresára
disku (viď 6.2); `kRamBase = 0x70000` teda drží.

Pozor pri hodnotení: `boot` tie zápisy neukáže, lebo sa k nim nedostane.
Treba `sweep`, prípadne `seq kC7`.

---

## 6. Otvorené otázky

Pôvodných päť otázok manuál a následné meranie uzavreli. Zostáva iné.

Uzavreté zásahy sa sťahujú do `HANDOFF-archiv.md`, ale **len keď ich záver
niekde inde naozaj stojí** — v kóde, v `CLAUDE.md`, v `hardware-map.md`
alebo v README. Čísla zostávajú platné: po presunutom zásahu tu zostáva
odsek s tým istým číslom, lebo odkazy `6.x` sú roztrúsené po zdrojákoch aj
po ostatných dokumentoch. A otvorený zvyšok uzavretej témy zostáva tu, nie
v archíve — viď 6.1.

### 6.1 Zvuk — rekonštrukčný filter aj latencia hotové

**Uzavreté, celé znenie aj s meraniami je v `HANDOFF-archiv.md`.** Za DAC
patrí rekonštrukčný filter aj väzobný kondenzátor a v kóde ich drží
`machine.cpp` (`RenderAudio`, `couplingState_`); latencia je 23 ms a meria
sa cez `waveOutGetPosition`, nie cez účtovníctvo blokov. Otvorené z tejto
témy zostáva len toto:

*Od 29. 10. 2026 (6.61) ide zvuk cez zdieľané WASAPI* a hĺbka sa číta
z `GetCurrentPadding`, teda priamo z vyrovnávacej pamäte zvukového
systému. Cieľ zostal 22 ms; waveOut pri ňom u majiteľa nechával medzery.

#### Čo zostáva

- ~~**WAV-y v `audio/`** sú stále v štyroch hádaných frekvenciách;
  prerenderovať podľa známych ~7,5 kHz.~~ **Hotové 10. 9. 2026 (`ea4-upc`):**
  pribudol `tools/speech_wav.py` — dáta reči `20000h–40000h` ako 8-bit WAV
  pri **7493 Hz** = round(6 144 000 / (20·41)), teda RLDR0=`28h`, čo sú tie
  „asi 7,5 kHz“ z manuálu (RLDR0=`15h` je dvojnásobok pre efekty).
  `tools/melodies.py` prešiel z 22050 na **11 378 Hz** (φ/540, RLDR0=`26`,
  6.10). Staré hádané súbory (`rec_*Hz.wav`, `ukazka_8000Hz.wav`) zmazané.
  `audio/` je mimo gitu, takže commitovaný je len nástroj.
- `pol_voice` (`A0h` bit 3) sa nemodeluje. Manuál píše, že býva trvalo
  zapnutý, takže hradenie zvuku naň by len riskovalo trvalé ticho.
- Pod ~20 ms sa s `waveOut` ísť nedá. Ak by to niekedy bolo treba,
  cesta je WASAPI v zdieľanom režime riadený udalosťou, prípadne
  `IAudioClient3`. Je to podstatne väčší zásah a dnešných 23 ms ho
  nezdôvodňuje.
  *WASAPI je od 29. 10. 2026 (6.61) zavedené, ale z iného dôvodu* —
  medzery pri 22 ms, nie nižšia latencia — a bez udalostí: slučka píše,
  koľko sa zmestí, pri každom priechode. Pod 22 ms sa to neskúšalo.

### 6.2 Zahodené zápisy na 1C1FA–1C1FC

Adresár disku (`C7`) trikrát zapíše na logickú `C1FA` s BBR=`10h`, čo
padne do ROM na fyzickú `1C1FA`. Zahodenie je pravdepodobne správne
(na kremíku sa zápis do ROM tiež stratí), ale stojí za overenie, či
model BBR v tej chvíli sedí.

**Nie je to regresia** — overené zostavením verzie z `HEAD` v gite.
Tvrdenie „žiadne zahodené zápisy naprieč všetkými aplikáciami"
v predchádzajúcej verzii tohto dokumentu bolo nepresné; sonda to hlási
len pri `sweep` a `seq kC7`, nie pri `boot`.

### 6.3 Port A8h bit 5

Manuál hovorí, že je to `dcd0_mask`, detekcia nosnej z modemu. Táto ROM
ho ale pollne aj v ceste tlačového výstupu (18F99, 18FB1, 19097). Buď je
česká verzia zapojená inak, alebo je odvodenie „pripravenosť tlačiarne"
nepresné. Bez sériovej relácie sa to nerozhodne.

**Doplnené 26. 9. 2026:** `19097` nie je tlačový výstup, je to čakanie na
oznamovací tón pred vytáčaním (6.49) — sedí to s `dcd0_mask`. Pre `18F99`
a `18FB1` to overené nie je. Bit teraz vie ísť do nuly na požiadanie
(Stroj → Telefónna linka); bez nej zostáva v jednotke ako doteraz.

**Doplnené 29. 9. 2026: tlač bit 5 nečíta, odvodenie „pripravenosť
tlačiarne“ bolo nesprávne.** Odmerané sondou na tlači z textového
procesora (Shift+F1, text, Shift+F1, `p`, `y`, `n` — postup majiteľa;
v sonde `kD0 ahoj~ kD0 p . y . n`), s dočasnou inštrumentáciou portov
v kópii mimo repozitára (`C:\b\ea4-serial-scratch`, `PROGRESS.md`):

- Tlačový výstup je slučka na `19AF6` s `DE=07D0h` pokusmi. Pred každým
  bajtom sa pýta na pripravenosť cez `19B75` a tabuľku zariadení na
  `19BF5`; pri nepripravenej tlačiarni volá `E2EC` s `B=5` (odmerané
  31 565 až 32 448 cyklov, asi 5,2 ms). 2000 × 5,2 ms = **10,4 s**, čo sedí
  so stopkami majiteľa, a potom príde „tiskárna není připravena, nové
  spuštění mezerníkem“. `19CD9` je len oneskorenie vnútri `E2EC`.
- Test pripravenosti kanála ASCI1 je `184F2` (logicky `D4F2`): bit 1
  v `C595` je nula (nastavuje ho prijatý XOFF), STAT1 má TDRE a
  **`A8h` bit 2 (`cts1_mask`) je nula**. Bit 5 sa v tejto ceste nečíta.
- Keď sonda hlási CTS1 aktívne, tlač dobehne („tisk ukončen“) a do TDR1
  (`OUT0` na `184E2`) ide 174 bajtov, do TDR0 nič. **Tlačiareň je na
  ASCI1.** Tabuľka odosielacích rutín na `19BC5`: `D446` pre ASCI0,
  `D4C2` pre ASCI1.
- Prúd je čistý text celej strany: tri prázdne riadky, osem medzier okraja,
  text, CR LF až po koniec strany (60 párov), číslo strany v strede a `0Ch`.
  **Ani jeden ESC.** Diakritika v ňom overená nie je — text bol „ahoj“.
- Odosiela sa ankovaním, bez prerušení (348 čítaní STAT1 na 174 bajtov).
  Po každom bajte sa číta CNTLB1 a pri `(CNTLB1 & 0Fh) == 06h` pribudne
  oneskorenie s `B=12h`; prečo, nie je určené.
- Nastavenie z bootu (`18390`–`183C4`), počas tlače sa nemení: CNTLA1 =
  `64h`, CNTLB1 = `12h`, STAT1 = `08h` (RIE, CTS1E vypnuté — CTS teda nejde
  do ASCI, ROM ho číta cez `A8h`). Pri φ = 6,144 MHz je to **9600 Bd, 8N1**.
  Hodnoty idú z `C4DE` (index rýchlosti `06h`), `C4DF` (formát `0Ch`)
  a `C4E0` → `C597` (XON/XOFF, predvolene vypnuté).
- Výpadok CTS uprostred tlače: na asi sekundu tlač počká a pokračuje;
  dlhší dá hlášku a medzerník (scancode `s39`) tlač obnoví od miesta, kde
  stála — 174 bajtov spolu, nič stratené ani zdvojené.

Emulátor dnes hlási CTS1 neaktívne, takže hláška „není připravena“ je
**správna odpoveď** stroja bez tlačiarne. Otvorené zostáva, čo bit 5 robí
na `18F99` a `18FB1`, a tri drobnosti z merania: prečo `k20` po hláške tlač
neobnovil, kým `s39` áno; čo na skutočnom stroji robia zápisy
`OUT (05h),A` na `184DF` a `OUT (04h),A` na `18457` (s `A=09h` v hornom
bajte adresy to nie je interný STAT, emulátor ich zahodí); a úplné
mapovanie indexov rýchlosti v `D411`. Práca na modeli: epic `ea4-7zw`.

### 6.4 Bity latchov, ktoré sa nikdy nezmenili

Počas prechodu aplikáciami zostali nedotknuté `B0` bit 0 (`fdc_side`)
a `B0` bit 7 (`rts1_mask`). Prvý sa zmení pri diskovej práci s druhou
stranou, druhý potrebuje sériovú reláciu. `A0` bit 2 (`pol_relay`) sa
zmení až pri práci s telefónnou linkou.

**Doplnené 7. 9. 2026: pri `fdc_side` je veta „zmení sa pri diskovej práci
s druhou stranou" príliš pokojná.** `HARDWARE.1` hovorí, že mechanika je
3,5" **obojstranná, 80 stôp**, 1 MB nenaformátovaných → 800 K, z toho 8 K
adresár a **792 K dáta** — čo presne sedí s našimi 396 blokmi po 2 KiB.
Druhá strana teda nie je zvláštny prípad, je to bežná polovica každej
plnšej diskety, a niečo ju prepnúť malo. Model stranu vie
(`machine.cpp:912` ju berie z `outputLatch_ & hw::kFdcSide`,
`TrackFormatted` aj `ReadPhysicalSector` ju prijímajú), takže nepokrytá je
skôr **cesta ovládača v ROM**: `InterceptBios` ju obchádza, takže kód,
ktorý stranu prepína, takmer nebeží. Overiť sa to dá technikou z 6.30 —
vypnúť obídenie BIOS-u a nechať bežať pôvodný ovládač.

**Doplnené 29. 9. 2026: `rts1_mask` sa nezmenil ani pri tlači, a je to
správne.** RTS je aktívne v nule, zostáva v nule celý čas a tlač ho
nepoužíva (6.3). Zdvíha ho len príjem: obsluha prerušenia od prijatých dát
na `18582` ho nastaví (zápis na `1860D`), keď je v prijímacom bufferi aspoň `7Ch`
bajtov a XON/XOFF je vypnuté, a na `1856D` ho vráti. Pri zapnutom XON/XOFF
(`C597` bit 0) prijaté `13h` a `11h` namiesto toho menia bit 1 v `C595`.
Bit sa teda pohne až vtedy, keď bude na kanáli 1 niečo, čo vysiela
(epic `ea4-7zw`).

### 6.5 Formátovanie nemaže hostiteľský priečinok

Emulátor formátovanie dokončí a ohlási úspech, ale obsah stopy zahodí:
virtuálny disk je hostiteľský priečinok a mazať používateľove súbory
preto, že emulovaný stroj formátoval, nie je rozhodnutie tohto modelu.
Ak by sa to niekedy malo zmeniť, musí to byť vedomé a s potvrdením.

**Doplnené 28. 8. 2026: teraz je médium, na ktorom formátovanie naozaj
niečo robí** — nenaformátovaná disketa v pamäti (6.22). `VirtualDisk` má
bitovú mapu naformátovaných stôp, Write Track ju zapĺňa a robí to **len
pre disketu bez priečinka**; nad priečinkom platí odsek vyššie bez zmeny.
Držia to kontroly v `disk_test` aj režim `format` v `integration_test`.

**Doplnené 31. 8. 2026 (6.28):** `Media::kRam` už neexistuje a podmienka
sa volá `VirtualDisk::formatting_erases()`. Je to zámerne **vlastný
predikát**, nie `!has_home()`, hoci má rovnakú odpoveď: dôvod je iný
(priečinok je filesystem, nie magnetická plocha) a zdieľanie jedného slova
dvoma otázkami je presne to, čo spôsobilo 6.26.

Pri tom sa odmeralo, ako formátovanie z pohľadu firmvéru vyzerá, a dve
veci z toho boli prekvapenie:

- **ROM sa pýta dvakrát.** Najprv „mám formátovat disk, ano nebo ne?“
  a po potvrdení „disk je už naformátován. Přeformátovat, ano nebo ne?“
  Tá druhá otázka príde **vždy**, aj na diskete, na ktorej nie je jediná
  naformátovaná stopa. Nie je to zistenie o médiu, je to druhé
  potvrdenie deštruktívneho úkonu — vyzerá to ako tvrdenie a nie je.
  **Táto odrážka už neplatí (1. 9. 2026, viď 6.30).** Je to tvrdenie
  o médiu a ROM ho robí vedome: `13CC3` volá `fdc_ctl_disk_test` a `AND 04h`
  na `13CC6` tú otázku **preskočí**, keď je disketa nenaformátovaná. Vyzerala
  ako bezpodmienečná preto, že vtedajší model na tú kontrolu vždy odpovedal
  „naformátovaná“.
- **Odpovedá sa `y`, nie `a`.** Otázka je česká, kláves anglický;
  v manuáli tomu zodpovedá `GETYN.H`. `a` sa berie ako nie a stroj
  povie „příkaz zrušen“. Zistené meraním, keď test odpovedal po česky.
- **A pozor, ktorý fyzický kláves to je.** Odmerané výpisom
  z `QueueText`: `y` je scancode **`2C`**, teda tam, kde má americká
  klávesnica `Z` — tabuľka klávesnice v ROM je česká QWERTZ. Emulátor
  posiela polohu klávesu a preklad robí ROM, takže rozloženie nastavené
  vo Windows do toho nehovorí. Na QWERTY klávesnici sa teda na túto
  otázku odpovedá klávesom označeným `Z`. Platí to pre celé písanie,
  nielen pre formátovanie, a je to prvý podozrivý vždy, keď „stroj na
  napísané písmeno nereaguje“.

**Firmvér médium pri tom vôbec nečíta.** Odmerané inštrumentáciou
`StartFdcCommand` a BIOS stubu: za celý beh do prvej otázky vydá ROM
**tri** FDC príkazy, všetky Type I (Restore a dva Seeky), a **nula**
BIOS čítaní. Až po druhom `y` ich je 1835. Preto neexistuje spôsob, ako
by hláška „disk je už naformátován“ mohla o médiu čokoľvek vedieť —
a preto sa aj nenaformátovaná disketa dá naformátovať bez obchádzok.

### 6.6 Disketa je nepovinná

`VirtualDisk` má tri stavy: žiadne médium, hostiteľský priečinok
a disketa žijúca len v pamäti (`--ram-disk`). Bez média nedáva Type I
príkaz impulz INDEX (bit 1 na porte `98h`), lebo ten pochádza z diery
v médiu; TRACK 00 zostáva, je to snímač mechaniky. Čítania a zápisy
sektorov končia na Record Not Found a hneď zdvihnú INTRQ, inak by
firmvér čakal na prerušenie, ktoré nepríde.

Overené sondou: bez diskety stroj nabootuje normálne, `F8` (adresár)
aj `Shift+F6` (diskové funkcie) ohlásia **„vadný disk"** a vrátia sa do
menu. Manuál (`DEVICES.10`, `fdc_ctl_chkdsk`) pozná aj presnejšie
„disk není založen", ale tá hláška vychádza z vlastnej kontroly INDEX
v ROM, ktorou tieto dve cesty neprechádzajú — rovno čítajú. Na skutočnom
stroji by prázdna mechanika dala tiež RNF, takže hlásenie sedí.

Skúšané a zavrhnuté: nechať bez diskety bežať pôvodný ovládač v ROM
namiesto obídenia BIOS-u (`InterceptBios`, prípady 13 a 14). Hláška
vyšla rovnaká, len o ~20 000 inštrukcií drahšie.

**Toto už neplatí (1. 9. 2026, viď 6.30).** Odsek vyššie hovorí, že
„vadný disk" sedí a že presnejšia hláška vychádza z kontroly, ktorou tieto
cesty neprechádzajú. Obe vety boli nesprávne, a rovnakým spôsobom: cesty ňou
prechádzajú, len jej model neodpovedal. `fdc_ctl_disk_test` vydá **Seek
s verify** (14h na `1980A`) a číta ho troma spôsobmi; model vracal po každom
Type I ten istý stav bez ohľadu na príkaz, takže verify vždy uspel a všetko
skončilo na čítaní, ktoré firmvér ohlásil ako „vadný disk". Prázdna
mechanika teraz povie **„disk není založen"** (adresár) a **„v jednotce
není disk"** (diskové funkcie), nenaformátovaná disketa **„disk není
naformátován. Chceš jej naformátovat?"**. Ten posledný odsek o pôvodnom
ovládači platí ďalej, ale jeho záver sa obrátil: s opraveným modelom
firmvér **„disk není založen" povie sám**, takže obídenie BIOS-u ho
reprodukuje, nenahrádza.

### 6.7 Zápis späť je viazaný na kľud disku, nie na hodiny

Pôvodne sa `Flush` volal každé dve sekundy. To je nezávislé od hosťa,
takže export mohol trafiť rozpísanú úpravu adresára. Najhoršie na tom
bolo mazanie: položka zmazaná na ceste k prepísaniu vyzerá ako zmazaný
súbor a hostiteľský súbor putoval do `.eureka-trash`. Teraz sa
zapisuje, až keď je disk špinavý, radič nie je uprostred prenosu
a od posledného zápisu ubehla sekunda hosťovho času
(`EurekaMachine::DiskSettled`).

### 6.8 Konzola zdvojovala každý znak

BASIC hlásil „hhoottoovvoo". Príčina: BIOS sa zachytáva na dvoch
miestach — skoková tabuľka na `C100` a stuby na `C03A` — a každá
položka `C100` je `JP` do príslušného stubu na `C03A`. Volanie cez
tabuľku teda prejde oboma bodmi. Funkciám, ktoré vybavíme cez
`ReturnFromCall`, to nevadí, lebo sa k stubu nikdy nedostanú. Výstup na
konzolu je jediná funkcia, ktorú **zachytíme a necháme bežať ďalej**,
takže sa započítala dvakrát. Zachytáva sa už len na úrovni stubu.

Reč postihnutá nebola — tá má vlastný hook na `0x0103`.

Test to nechytil, lebo kontroloval `console.size() >= 40`, a zdvojený
výstup ten limit spĺňal ľahšie než správny. `integration_test` teraz
kontroluje obsah (`hotovo`, `RUN`, `Read which file?`), nie dĺžku.

### 6.9 Hudba sa nedá prerušiť — medzerník vyriešený

Hlásené **majiteľom skutočného stroja z ostrého používania**, nie
z merania. Rozpadá sa to na dve veci a prvá je od 26. 8. 2026 hotová.

**Prvá polovica je uzavretá, celé znenie aj s meraniami je
v `HANDOFF-archiv.md`.** Prehrávacia slučka na `10F10` číta porty `89h`
a `8Ch` **priamo**, nie cez frontu, takže znelku zastaví jedine kláves
braillovej klávesnice — hociktorý bod, medzerník alebo kurzor. Emulátor ho
tam po zrušení defaultu (6.11) doručí v oboch režimoch, ktoré zostali, a drží
to `integration_test ROM DISK hudba` dvoma behmi: s medzerníkom a bez ničoho.

**Doplnené 7. 9. 2026, a je to prekvapivé dosť na to, aby to tu stálo
výslovne: z externej klávesnice sa hudba zastaviť NEDÁ — ani na skutočnom
stroji.** Overil to majiteľ naživo. Vyplýva to z odseku vyššie (slučka
číta `89h` a `8Ch` priamo, teda vidí len dvadsaťklávesovú membránu), ale
odvodiť sa to dá až spätne, kým hlásenie znie „nedá sa prerušiť ničím“.
Je to **pravdepodobný pôvod tých hlásení**: kto skúšal medzerník na
exterke, robil vec, ktorá na kremíku nefunguje tiež. Emulátor je tu
verný a nie je čo opravovať.

Otvorená zostáva druhá polovica:

#### Umŕtvená klávesnica po čase — otvorené

Toto je druhá, samostatná vec a postup na reprodukciu stále nikto nemá:

- **Úplná nemožnosť prerušiť skladbu čímkoľvek** — stroj sa do toho stavu
  dá dostať, ale nie na povel. Je to teda skôr stav, do ktorého emulátor
  občas spadne, než trvalá vlastnosť prehrávania.
- **Po čase občas prestanú fungovať aj šípky mimo hudby** — do adresára
  disku sa dá vojsť, ale nedá sa v ňom listovať. Ak sú tie dva javy
  jeden, hľadá sa niečo, čo umŕtvi klávesnicu **naprieč aplikáciami**
  (zaseknutý stav dekodéra ROM alebo fronty emulátora), nie chyba
  prehrávacej slučky editora.

Čo je k tomu známe, aby sa to znovu neodvodzovalo:

- **Nesúvisí to s dĺžkou stlačenia.** Tá je v cykloch hosťa
  (`kPressMs` = 120 ms) a rámce klávesnice sa posúvajú až pri čítaní
  portu `89h`, takže je nezávislá od toho, ako často beží hostiteľská
  slučka.
- **Klávesnica je počas hudby snímaná často, nie zriedka** — slučka sa
  na porty pozrie raz za takt skladby.
- Predchádzajúca oprava hudobného editora (sekcia 5, bod 2) riešila iný
  jav — že sa kláves *stratil*.
- Stojí za pozretie **`C598h`/`C599h`**: `10F21` ich porovnáva a pri
  nezhode zo slučky vyskočí cez `CALL NZ,F172h`. Sú to jediné dva bajty,
  ktoré prehrávač číta a nikde v ROM sa nezapisujú absolútnou adresou,
  takže sa do nich píše cez ukazovateľ a kto ich plní, zatiaľ nevieme.
  Ak je to počítadlo udalostí klávesnice, je to druhá cesta von zo
  slučky a možný kandidát na zaseknutie.

### 6.10 Tempo hudby — uzavreté

**Uzavreté 20. 9. 2026, celé znenie aj s meraniami je
v `HANDOFF-archiv.md`.** Dĺžku noty odmeriava prázdna čakacia slučka
v ROM na `10E5D`, nie časovač, a dostáva len to, čo zostane z 540
T-stavov po obsluhe generátora tónov — preto sa percento v cene obsluhy
premietne do ôsmich percent v tempe. Emulátor hral najprv o 14,5 %
pomalšie; časovanie Z180 s jedným T-stavom navyše na cyklus M1 to
12. 9. 2026 zmenilo na 3,9 % rýchlejšie a tri čakacie stavy `TMDR0L`
(`hw::kTmdr0lWaits`) na **0,2 %**, overené druhou nezávislou nahrávkou
skutočného stroja a vypočuté majiteľom.

Dve veci odtiaľ, ktoré platia ďalej a inde sa nedozvedia:

- **Tabuľky cyklov sa menia len spolu s čakacími stavmi.** Samotné
  hodnoty Z180 by minuli skutočný stroj o 100 %, takže výmena tabuliek
  bez modelu čakania emulátor **zhorší**.
- **Reč z toho nevyplýva.** Beží z časovača, takže zmena časovania
  inštrukcií ju nehýbe: pri zásahu, ktorý stlačil tempo hudby o 3,9 %,
  sa dĺžka štartovej hlášky zmenila o 0,03 %. Kto siahne na cykly,
  meria oboje zvlášť.
- **Odkiaľ je ten jeden T-stav na M1, už vieme aspoň po funkcii
  (25. 10. 2026, 6.59):** doska ho pridáva na `/M1` a bit M1E v `OMCR`
  ho vypína — `OUT 62,1` je presne to. Pri predvolenom stave sa nezmenilo
  nič, tempo znelky zostalo 97 850 / 37 343.

### 6.11 Funkčné klávesy hladujú: emulátor odreže ROM od jej vlastnej fronty

**Uzavreté, celé znenie aj s meraniami je v `HANDOFF-archiv.md`.** Funkčný
kláves nedoručuje kód, ale natlačí text do **vlastnej fronty ROM**
(`fk_table` `$C622`); emulátor zachytával BIOS console input a parkoval
procesor, takže sa ROM k vlastnému textu nikdy nedostala. Zachytávanie aj
parkovanie sú preč, s nimi zanikol režim `default` (dnes sú dva režimy,
prepína `Ctrl+K`) a `QueueText` píše scancodmi cez tabuľku obrátenú z ROM.
Stav drží sekcia 5 (Dva režimy písania, Braillovská klávesnica) a kód
v `machine.cpp` a `emulator_thread.cpp`. Otvorené z tejto témy zostáva
toto:

#### Nedoriešené vedľa toho

**Sonda už formátovanie stíha** — token `?text`. Kým sa čakalo len tichom,
`RunUntilPrompt` sa vracal pol sekundy po stíchnutí konzoly, formát je dlhé
ticho a `seq 15000000 kD7 Y Y` skončil po necelých štyroch miliónoch
inštrukcií, ešte pred jeho koncom. Chýbal spôsob, ako povedať „a teraz už
len bež"; `?text` je presne on. **Odmerané 29. 8. 2026:**
`seq 300000000 kD7 Y Y ?skonceno` prejde celý formát a stroj povie
„formatovani skonceno". Pozor, `tests/README.md` o tom hovoril ešte starým
znením a je opravený v tom istom kroku.

**Meno súboru pri `SAVE` sa do jednoriadkového editora nedostane.** Pôvodné
vysvetlenie sa odvolávalo na parkovanie a procesor stojaci na `D874`;
parkovanie už neexistuje, takže dôvod treba nájsť znovu. **Odmerané
29. 8. 2026** na priečinkovej diskete: `kC5 . "10 PRINT 1~" kC4 . "TESTX~"`
skončí hláškou „syntakticka chyba" a `stav` hlási `suborov=0`, teda sa
neuložilo nič. Stroj pritom **nestojí** — `spin:2000000` ho nájde v hlavnom
rozdeľovači udalostí (`19B4B`, `19B4D`, `19B65`–`19B68`, po ~93 000
priechodov na adresu), teda čaká na vstup ako na kremíku. Makro `save"` sa
teda do riadku nedostane skôr, než sonda dopíše meno. Môže to byť aj
artefakt sondy — tá podáva klávesy bez pustenia a bez ľudského tempa, na
rozdiel od okna; majiteľ mal ukladanie v exterke ručne funkčné (viď archív).

**Doplnené 7. 9. 2026: „dôvod treba nájsť znovu" už neplatí — dôvod je
známy a je to artefakt sondy.** Majiteľ potvrdil, že pri používaní
emulátora ukladanie funguje. `tests/diag_probe.cpp` pritom volá
`machine->QueueKey` a `machine->QueueText` **priamo** (riadky 320, 331,
354), teda nejde ani cez `emulator_thread`, ani cez spracovanie klávesov
v okne — je to iný producent klávesov než tá cesta, ktorou chodia pri
používaní. Zostáva z toho **diera v pokrytí**, nie chyba: ukladanie
v BASICu nemá automatický test. A zostáva jedno pozorovanie, ktoré sa
nemá zamiesť — že rýchly vstup ten scenár zhodí; pri používaní sa to
neprejaví, ale keby sa to raz ozvalo pri rýchlom písaní, toto je prvé
miesto, kam sa pozrieť.

### 6.12 Kapacita diskety je z manuálu, nie z odhadu

**Uzavreté, celé znenie aj s meraniami je v `HANDOFF-archiv.md`.** DPB, ktorý
firmvér vydáva na BDOS 31 (`BDOS.8`), dáva blok 2 KiB, 400 blokov, z toho
štyri drží adresár — teda **396 voľných blokov = 792 KiB a 256 položiek**.
Konštanty vo `virtual_disk.cpp` tomu odpovedali presne; chyby boli v tichých
stratách okolo tej kontroly (nečitateľný súbor, nezhoda kontroly a importu,
useknuté prehľadávanie priečinka) a všetky sú opravené. Drží to `disk_test`
a pravidlo stojí aj v `CLAUDE.md`. Otvorené z tejto témy zostáva jedno:

**Číslovanie logických sektorov.** `BIOS.9` v úvode kapitoly píše, že logické
sektory sú číslované **1 až 40**, kým `VirtualDisk::ReadRecord` berie
0 až 39. Pre BDOS je nula správne — inak by test `com` nemohol prejsť —
ale program, ktorý si volá `bios_setsec` sám, by mal u nás všetko
posunuté o jeden záznam a sektor 40 by skončil chybou.

**Rozhodnuté 3. 10. 2026 (6.54, krok 4a), `ea4-ary` zavretý.** Vlastný
ovládač z ROM berie sektory **od nuly**: s vypnutou skratkou BIOS-u dostal
od BDOS-u `bios_setsec` 0 až 39 a záznam 0 čítal zo začiatku stopy (logický
512-bajtový sektor 0). „1 až 40“ v `BIOS.9` je len spôsob, akým kapitola
počíta v texte; model nemá chybu o jeden.

### 6.13 Časové funkcie — vyriešené

**Uzavreté 26. 8. 2026, celé znenie v `HANDOFF-archiv.md`.** Budík,
odbíjanie hodín, diár aj automatické vypnutie fungujú; RTC procesor
neprerušuje a udalosti dopočítava `UpdateRtcEvents()`. Drží to
`integration_test ROM DISK rtc` a odkazuje sem `hardware-map.md`.
V archíve sú aj vedľajšie zistenia o českej QWERTZ a o parseri času —
dvojbodka ako oddeľovač neprejde.

### 6.14 Uzavreté otázky

| bývalá otázka | výsledok |
|---|---|
| „slabá baterie" blokuje formátovanie | vyriešené, viď sekcia 5 |
| periféria na CSI/O | je to klávesnica IBM PC (`FFh` = reset, `AAh` = BAT passed) |
| nedotknuté bity latchov | pomenované z `IOPORT.LIB`, tri pôvodné výklady boli chybné |
| zápis `ADh` na port `88h` | prah komparátora pre stráženie batérie počas diskovej operácie |
| RTC — mapovanie registrov | emulátor bol **správne**; navrhovaná oprava by hodiny rozbila |
| adresný priestor | maska zmenená na `0x7ffff`, 19 bitov HD64180 |
| ktorý akord je Insert a ktorý Delete | `KB.LIB` mal pravdu: `8Dh` a `8Eh`. Rozhodla vlastná tabuľka ROM pre klávesnicu PC (`DF05`, scancode `52h` → `8Dh`, `53h` → `8Eh`). Emulátor držal variant z `KB.H` a bol opravený. |

### 6.15 Zachovanie RAM medzi behmi — rozhodnuté, nespravené

**Rozhodnuté 26. 8. 2026:** obsah RAM sa bude ukladať do súboru
(pracovne `RAM.dat`) a ďalšie spustenie emulátora nebude tvrdý reset, ale
zapnutie. Tvrdý reset zostane, ale ako **voľba**, nie ako jediná cesta.

Je to model hardvéru, nie pohodlie. Skutočná Eureka RAM ani hodiny nikdy
neodpájala od napájania (`GLOSSARY.TXT`), takže vypnutie bolo pohotovostný
stav a stroj sa po zapnutí vrátil tam, kde používateľ skončil.

Čo pre to už je hotové a čo bude treba:

- Vypnutie je modelované a `EurekaMachine::PowerDown()` je jediné miesto,
  kde stroj zastane — tam patrí uloženie.
- Firmvér má na to **vlastnú značku**: `C45Ah` je pri vypnutí `FFh`
  a boot ju číta na 180CB. Sprístupňuje ju `power_down_marker()`.
  Ak sa RAM obnoví aj s tou hodnotou, ROM sa sama rozhodne pokračovať;
  ak sa RAM vynuluje, urobí plnú inicializáciu. **Nič sa nemusí
  obchádzať.**
- `Reset()` dnes RAM vymaže, a preto je to tvrdý reset. Zapnutie
  s obnovenou RAM bude iná cesta než `Reset()`, nie jeho parameter —
  `Reset()` totiž vracia aj MMU, časovače a periférie do stavu po zapnutí,
  čo treba oboje.
- Otvorené: čo s obsahom, ktorý vznikol pri inej ROM alebo inom
  priečinku disku. Uložená RAM je plná ukazovateľov do FCB a do
  adresára, takže obnoviť ju nad iným diskom nie je bezpečné; súbor by
  si mal niesť aspoň MD5 ROM a identitu disku a pri nezhode ponúknuť
  tvrdý štart.

**Doplnené 6. 9. 2026.** Štyri veci, a prvá z nich opravuje odsek vyššie.

#### Značka `C45Ah` neznamená „pokračuj", ale „nezobúdzaj sa"

Vyššie stojí, že ROM sa podľa nej „sama rozhodne pokračovať". **To
neplatí.** Je to tá istá zámena susednosti za príčinnosť, pred ktorou
varuje `CLAUDE.md` — značka pri vypnutí naozaj vzniká, ale boot ju
používa na niečo iné. Rozobratá celá cesta:

- `18000` nastaví `CBAR=D0h` a `BBR=70h`, takže logická `0000`–`CFFF` je
  RAM od `70000h`. Na `18011` prečíta `IN A,(C)` s `BC=0290h`, teda
  `rtc_status`, a odloží ho na logickú `0040h` (fyz. `70040h`).
- `180C2` z toho bajtu testuje cez `RRCA` bit 0. To je `kRtcEventAlarm`
  (`eureka_io.h`, príloha H): **zobudil ma budík?**
- Bit 0 = 0 → `180D2`, teda `CFC4h` → `1D379` = `schedule_alarm_addr`
  (`D031h` v `SYSEQU.LIB`); potom sa značka na `180D6` zmaže a beh ide do
  hlavného menu. To je normálne zapnutie rukou.
- Bit 0 = 1 → `180C8` `CFEBh` → `1D365` = `service_alarm_addr` (`D02Bh`),
  teda obsluha budíka — a **až potom** `180CF` `JP NZ,CFD9h`. `CFD9h` je
  slot SYSJUMPS na `1D3D9` so skokom na `CD32h`, čo je fyz. `1D132`:
  **rutina vypnutia**, tá istá, ktorá tam značku napísala.

Mapovanie `CC00h` ↔ `1D000h` je isté z dvoch strán: prenos RAMCODE na
`18025` (`D000h`/banka 01 → `CC00h`/banka 07, 400h bajtov) a `1D2B8`,
ktorá je `.skssp` (`POP HL` / `CALL CEC4h` / `PUSH HL`) a cez `CEC4h` =
`1D2C4` prechádza nulou ukončený reťazec.

Zmysel je teda opačný: hodiny bežia aj vo vypnutom stroji, budík ho
zobudí, firmvér ho obslúži a podľa `C45Ah` zistí, že sa má **zase
vypnúť**. Že sa Eureka vrátila tam, kde používateľ skončil, nie je
zásluha tejto značky — je to tým, že RAM sa nemazala a `magic` na
`C45Bh` sedel.

Pre uchovanie RAM je to dobrá správa, lebo je to ešte jednoduchšie:
**stačí obnoviť RAM a naštartovať od nuly.** Boot prebehne celý, `magic`
bude sedieť, trvalé dáta na `C43Ch`–`C508h` sa nevymažú a stroj sa ohlási
bez „inicializace eureky". Značku netreba ošetrovať — ale treba vedieť,
čo robí: keby sa RAM obnovila v okamihu, keď `rtc_status` hlási budík,
stroj by sa po nej hneď vypol.

**Doplnené 11. 9. 2026 (6.32):** výklad „obslúži a zase vypne“ platí len
pre budík, na ktorý nikto neodpovie. `JP NZ,CFD9h` na `180CF` číta `C45Ah`
až **po** obsluhe, a kláves, ktorý budík odklikne, značku vynuluje — stroj
potom zostane v hlavnom menu. Zmerané sondou aj ručne.

Odtiaľ je aj samotná veta: `18132` volá `CFDCh` (`.skssp`) s reťazcom
`inicializace eureky` na `18135`. Spúšťa ju jediná podmienka — `18126`
porovná `(C45Bh)` s `55AAh`. Pri nezhode navyše `1805E` vymaže
`C43Ch`–`C508h`, `LDIR` s `BC=00CDh`, čo je presne blok, ktorý `MEMORY.5`
volá „Permanent data storage".

#### Osem bajtov je mimo tých 64 kB

`rtcRam_` (`machine.h`) je RAM v obvode hodín, porty `190h`–`197h`: čas
a dátum najbližšieho budíka. Nie je v `memory_`, takže uloženie RAM ho
nezachytí a `Reset()` ho vymaže. Patrí do toho istého súboru — je to
malé a preto sa na to ľahko zabudne, a strata budíkov by bola tichá.

#### Zmeškané budíky treba odmerať

Hodiny berú čas z hostiteľa (`CurrentRtcRegisters` volá `localtime_s`),
takže medzi dvoma behmi môže ubehnúť ľubovoľne veľa času. `SYSJUMPS.11`
popisuje `schedule_alarm` slovami „process past due alarms". Čo urobí
s budíkom starým týždeň, **nevieme a treba to odmerať sondou**, nie
odhadnúť.

**Odmerané 10. 9. 2026 — „nevieme" už neplatí.** Zmeškaný budík sa ani
nezahodí, ani nezazvoní sedemkrát: pri zapnutí sa **prepíše na najbližší
budúci výskyt**. Čas, mesiac a rok zostávajú, mení sa deň, a mení sa aj
mesiac, keď treba. Stroj sa pritom nevypne — `C45Ah` je po štarte `00`, teda
boot išiel vetvou „zapnuté rukou" (`180D2` → `schedule_alarm_addr`), presne
ako hovorí podsekcia o značke vyššie.

**Neozve sa ani nič, a to je merané reproduktorom, nie prepisom reči.** Po
`zapni` príde 24 000 vzoriek s rozkmitom `0..0`, teda úplné ticho; pre
porovnanie samotné vypnutie povie „konec" a dá rozkmit `−27789..29542`.
Prepisom reči by sa to tvrdiť nedalo: ten berie len bajt, ktorý dostane
rečový stroj na `0103h`, a oznámenie času tadiaľ nejde (bead ea4-l16), takže
prázdny prepis nie je dôkaz ticha.

**Doplnené v ten istý deň:** oznámenie času už v prepise je, záznam berie aj
`.spconv` (sekcia 3). Reproduktor tým neprestáva byť správne meradlo: kliky
cez `.spchar` do prepisu zámerne nejdú, takže prázdny prepis dôkaz ticha nie
je ani teraz.

Tri behy, budík vždy nastavený rukou cez F2 → Shift+F3, potom `vypni`,
posun hodín a `zapni`:

- hodiny o týždeň dopredu, denná doba **ešte len príde** (budík 09:04,
  hodiny 17. 9. 09:01): `den` `0A` → `11`, teda **dnes** 17. 9.
- hodiny o týždeň a dve hodiny (budík 09:05, hodiny 17. 9. 11:01):
  `den` `0A` → `12`, teda **zajtra** 18. 9.
- hodiny o štyridsať dní (budík 09:06, hodiny 20. 10. 11:03): `mes`
  `09` → `0A` a `den` `0A` → `15`, teda **21. 10.** Prechod cez mesiac
  firmvér zvláda sám.

Maska `rtc_mask` zostáva vo všetkých troch `01`, `rtc_status` `00`.
Pre uchovanie RAM z toho plynie, že snímka stará týždeň je v tejto veci
verná: budík z nej ožije nastavený na najbližší termín, nie na dávny.

**Pri tom meraní sa opravila aj jedna vec o pár riadkov vyššie.** Slot
`CFEBh` nie je `.service_alarm`, ale **`.service_alarm1`** — „service alarm
disregarding RTC status" (`SYSJUMPS.11`). Cieľ `1D365` platí ďalej, mení sa
meno. Doložené odčítaním celej tabuľky SYSJUMPS z ROM: `SYSEQU.LIB` má
`njumps = 32` a `jump_table = system_addr − 96`, teda základ `CFA0h`
(fyz. `1D3A0`), a poradie slotov sedí s `SYSJUMPS.LIB` na troch kotvách —
`CFC4` → `CF79` je `.schedule_alarm`, `CFD9` → `CD32` je `.go_to_sleep`
a `CFDC` → `CEB8` je `.skssp`. `.service_alarm` je `CFD3h` → `CF54h`.
Zmysel odseku sa nemení, skôr sa dopĺňa: boot si stav hodín prečítal už na
`18011`, takže volá práve tú verziu, ktorá sa naň druhý raz nepýta.

Merať sa to dá len sondou a len s dvoma vecami, ktoré predtým nemala:
`cas:+7d` posunie hodiny, ktoré RTC hlási (skutočný týždeň sa vyčkať
nedá), a `budik` vypíše hodiny vedľa alarmových registrov. Obe pribudli
týmto meraním; podrobnosti sú v `tests/README.md`.

#### Disketa je krytá — odsek vyššie je prísnejší, než treba

Veta o ukazovateľoch do FCB a adresára je z 26. 8., teda spred uzavretia
6.17. EurekaDOS sa k disku prihlasuje sám a robí to **dátovo**: 64
kontrolných súčtov adresára (`CKS = 256/4` v `BDOS.8`, „so that disk
changes can be detected"). Obnovená RAM s cudzími súčtami je pre firmvér
ten istý vstup ako disketa vymenená za behu, a tá je odmeraná. Zostáva
teda **MD5 ROM**; identitu disku súbor niesť nemusí. Ostrá zostáva jedna
trhlina, tá istá ako v 6.17: relogovanie je overené ručne a raz, a na
ceste „za behu", nie „cez vypnutie a zapnutie".

#### Kedy sa neukladá

`PowerDown()` je riadené vypnutie a stroj v ňom stojí. Zatvorenie okna
krížikom uprostred zápisu na disketu je na skutočnom stroji odpojenie
batérie — a po ňom prišla presne „inicializace eureky". Neuložiť snímku
v tom prípade teda nie je diera, je to vernosť hardvéru.

**Opravené 9. 9. 2026:** tu stálo „vybratie batérie“. Eureka má **jednu**
batériu a nevyberá sa — je to zaliaty olovený gél, ktorý sa dá odpojiť
vypínačom v dierke na ľavej hrane (`HARDWARE.1`, `INSTALL.2`). Zmysel
odseku sa nemení, len meno úkonu.

#### Čo tým prestalo platiť inde

Tú istú nesprávnu vetu o `C45Ah` nesú ešte tri miesta, a **nie sú
opravené**: `hardware-map.md` (odsek o rutine `1D132`), komentár pri
`EurekaMachine::power_down_marker()` v `machine.h` a komentár pri
`WM_EMU_POWERED_OFF` v `main_window.cpp`. Text `MessageBox`-u pre
používateľa je v poriadku — hovorí o RAM a hodinách pod napätím, nie
o značke.

**Doplnené 7. 9. 2026: „nie sú opravené" už neplatí, opravené sú všetky
tri.** Spravili to commity `067cb19` (mapa hardvéru) a `fab9c38` (HANDOFF)
zo 6. 9. 2026. `hardware-map.md` nesie pri rutine `1D132` výslovné
„Neplatí, čo tu stálo do 6. 9. 2026", `machine.h` pri
`power_down_marker()` aj `main_window.cpp` pri `WM_EMU_POWERED_OFF`
hovoria, že návrat tam, kde používateľ skončil, robí prežitá RAM
s `magic` `55AAh` na `C45Bh`, a nie tá značka. Odsek vyššie zostáva, lebo
popisuje stav, v akom to bolo 6. 9. ráno; sám o sebe sa však čítal ako
zoznam nespravenej práce a raz už takmer poslal agenta opraviť hotové.

**Doplnené 9. 9. 2026:** odrážka „`Reset()` dnes RAM vymaže… zapnutie
s obnovenou RAM bude iná cesta než `Reset()`“ je **spravená** —
`EurekaMachine::PowerOn()` existuje a je odmeraný, viď dodatok k 6.31.
Zvyšok tejto sekcie platí ďalej: snímka do súboru, MD5 ROM ani osem bajtov
`rtcRam_` v nej zatiaľ nie sú.

**Doplnené 10. 9. 2026: „zatiaľ nie sú" už neplatí — snímka do súboru je
hotová (beady `ea4-aip.2`, `ea4-te9`, `ea4-9fq`).**

- `EurekaMachine::SaveSnapshot` / `LoadSnapshot` (`machine.cpp`) serializujú
  64 KiB RAM od `kRamBase`, osem bajtov `rtcRam_` a v hlavičke **MD5 ROM**
  (`src/md5.*`, RFC 1321, overené proti trom štandardným vektorom). Formát
  nesie verziu v magicu `EA4RAM01`; staršia alebo poškodená snímka sa číta
  ako `kCorrupt`, snímka spod inej ROM ako `kRomMismatch` a v oboch
  prípadoch sa **nič neobnoví**.
- `LoadSnapshot` pri `kOk` naplní `memory_` aj `rtcRam_`; volajúci potom
  volá `PowerOn()`, nie `Reset()`. Presne cesta z tejto sekcie: boot
  prebehne celý, `magic` `55AAh` na `C45Bh` sedí, `1805E` sa preskočí,
  stroj sa ohlási bez „inicializace eureky".
- Hostiteľ (`main.cpp`): pri štarte skúsi `Settings::SnapshotFile()`
  (`config/` vedľa EXE, inak `%APPDATA%\EurekaA4\pamat.bin`) a súbor
  **skonzumuje** — prečíta a zmaže. Preto holé zavretie okna (na stroji
  odpojenie batérie) nabehne na tvrdo a čerstvá snímka vzniká len ďalším
  skutočným vypnutím. Zápis je pri ukončení, `iff machine->powered_off()`;
  pri nezhode MD5 sa `main.cpp` pýta `MessageBox`-om (Áno = tvrdý štart,
  Nie = koniec), lebo je to rozhodnutie používateľa a konzola nemusí byť.
- Drží to `integration_test … snimka`: round-trip RAM aj `rtcRam_` (cez
  bajtové porovnanie znovuuloženej snímky, teda nezávisle od MMU), že
  `PowerOn` na obnovenej RAM nepovie „inicializace" a studený `Reset`
  áno, a všetky tri odmietnutia (`kMissing`, `kCorrupt`, `kRomMismatch`).

**Doplnené v ten istý deň: prepínač je tiež hotový (`ea4-dh1`).** `Settings`
nesie `keep_ram()` (kľúč `zachovat-ram` v `nastavenia.txt`, predvolene
zapnuté; chýbajúci kľúč = zapnuté, aby starší súbor ticho neprestal
uchovávať RAM). V dialógu Nastavenia je skupina „Pamäť" s jedným
zaškrtávacím políčkom. `main.cpp` gejtuje načítanie aj zápis snímky týmto
prepínačom; keď sa vypne — v dialógu alebo ručnou úpravou súboru —
`main_window.cpp` aj `main.cpp` zmažú `pamat.bin`, aby zapnutie o mesiac
neobnovilo dávny stav. Bez potvrdzovacieho dialógu: prepínač je dosť
výslovný úkon (rozhodnuté 10. 9. 2026). Drží to `settings_test`
(`KeepRamSwitchRoundTrips`).

**Tým je 6.15 celá spravená.** Zostáva len doloženie: relogovanie disku po
ceste „vypnutie a zapnutie" je overené len ručne (`ea4-rwe`).

**Doplnené (majiteľ): zavretie okna sa pýta, keď by stav zahodilo.** Keď je
`keep_ram()` zapnuté a stroj beží, `WM_CLOSE` sa najprv spýta
(`MainWindow::ConfirmClosingWithoutPowerDown`, `MB_YESNO`, predvolene Nie) —
zavretie bez vypnutia je odpojenie batérie a snímka sa nezapíše. Vypnutý
stroj sa nepýta (snímku zapíše ukončenie) ani vypnutý prepínač (niet čo
strážiť). Cesta chyby disku ho obchádza cez `forceClose_`: worker už stojí,
niet ako vypínať. Vypnutie prepínača v Nastaveniach potvrdenie **nemá** —
je to dosť výslovný úkon (rozhodnuté s majiteľom). Tým prestala platiť veta
v `CLAUDE.md`, že cesta `F12` → Súbor → Skončiť je „bezpodmienečná"; upravená
je na to, že tú cestu Eureke nikdy neberie, ale otázku môže položiť.

### 6.16 Lupanie: chýbal väzobný kondenzátor — opravené

**Uzavreté 26. 8. 2026, celé znenie v `HANDOFF-archiv.md`.** Držaná
hodnota DAC, ktorú aplikácia nechá za sebou, sa už na výstup nedostane;
filter je v `machine.cpp` a drží ho `integration_test ROM DISK dc`.

### 6.17 Výmena diskety za behu — EurekaDOS sa preloguje sám

**Uzavreté 26. a 28. 8. 2026, celé znenie v `HANDOFF-archiv.md`.** Výmena
za behu nepotrebuje reset ani žiadny signál od hardvéru — doložené
manuálom aj meraním na bežiacom emulátore. Odkazuje sem `machine.cpp`,
`main_window.cpp` a `disk_test.cpp`. Ostáva jedna trhlina: overené je to
ručne a raz, testom tá cesta krytá nie je.

### 6.18 GUI — okno, klávesnica a NVDA

**Uzavreté, celé znenie aj s meraniami je v `HANDOFF-archiv.md`.** Emulátor
má vlastné okno Win32; `src/win/` je tenká obálka, ktorá o emulátore nevie
nič, stroj a zvuk bežia na vlastnom vlákne (`src/emulator_thread.*`),
dialógy sú skutočné dialógy zo šablón v `.rc` a konzola prestala byť
povrchom — je to diagnostická plocha. Skratky sú dvojhmatové: `F11`
a potom `Ctrl+písmeno`, takže okno berie Eureke len `F12`, `F11`
a `Shift+F11`. Nad oknom stroja spí NVDA vďaka doplnku v `nvda-addon/`,
a nespí nad ponukou ani dialógmi. Pravidlá z toho stoja v `CLAUDE.md`
(rozvrstvenie GUI, klávesnica a kto ju vlastní, čítačka obrazovky ako
tretí hráč, konzola je diagnostika) a v README. Otvorené z tejto témy
zostáva toto:

#### Čo zostáva

- **Ktoré nastavenia majú beh prežiť.** Súbor `nastavenia.txt` už existuje
  a drží poslednú disketu, sloty a zámky (6.22), ale dva prepínače
  samotného dialógu `Nastavenia` — režim klávesnice a diagnostika — sa
  neukladajú. Čo z nich má beh prežiť, je tá istá otázka ako uchovanie RAM
  (6.15) a rozhodne sa s ňou.

  **Hotové 16. 9. 2026 (ea4-0vw).** Odsek vyššie už v prvej časti neplatí:
  režim klávesnice sa ukladá, diagnostika zámerne nie. V súbore je ako
  `klavesnica=braillovska` alebo `klavesnica=externa`; `main.cpp` ho po
  `settings.Load()` podáva do `emulator.Start` a prepínače `--braille`
  a `--pc` ho prebijú, lebo výslovná odpoveď tohto spustenia má prednosť
  pred odpoveďou minulého. Zapisuje ho `MainWindow::RememberMode`
  z `WM_EMU_STATE` — to je jediné miesto, kam dôjdu **všetky štyri** cesty
  zmeny (dve položky ponuky Klávesnica, `Ctrl+K` a dialóg `Nastavenia`),
  a vlákno tú správu posiela až po skutočnej zmene; režim, v ktorom už je,
  zahodí skôr. Zápis je strážený porovnaním, lebo tá istá správa nesie aj
  zmenu diagnostiky — bez stráže by každé `Ctrl+D` prepísalo súbor.
  Diagnostika sa neukladá preto, že zapamätaná by pri štarte otvorila
  konzolu, ktorú si nikto nevyžiadal, a tá vezme fokus.
  Štart **nič nepípne** (rozhodnuté majiteľom): tón patrí zmene a štart
  zmena nie je, režim nesie titulok a `NVDA+T` naň odpovie kedykoľvek.
  Drží to `KeyboardModeRoundTrips` v `settings_test`, vrátane toho, že
  chýbajúci kľúč **aj neznáma hodnota** znamenajú externú klávesnicu:
  prečítané ako braillovská by to podalo klávesnicu, ktorá píše len
  akordmi, a nikde by nestálo prečo.

**`PressMembraneKey` zahadzuje bit Altu pri funkčných klávesoch.**
Tretia z troch vecí, ktoré našla kontrola dokumentácie 27. 8. 2026 —
prvé dve sú uzavreté a v archíve, táto nie. Pre `kind == 0xc0`
nastavuje len `row1` a `row2`, `row0` nie,
takže medzerník sa na drôt nedostane. Odmerané: `kE3` (Alt+F4) sa správa
presne ako `kC3` — **vojde do komunikácie namiesto toho, aby ju pomenovala**,
a Escape za tým povie „ukoncit?“. V braillovskom režime je teda celá rada
`Alt+F1`–`Alt+F8` nedostupná a mlčky robí niečo iné, než sa žiada. Na
skutočnom stroji je medzerník + F1 stlačiteľný a dekodér na `1D4F3` z neho
bit 5 (`k_alt`) poskladá, takže model je tu chudobnejší než hardvér.
Oprava je asi na jeden riadok (`frame.row0 = alt ? 0x80 : 0` aj pre funkčné
klávesy) plus otázka, či treba predsadiť ten istý rámec so samotným
medzerníkom, aký sa dnes predsadzuje kurzorom (`kModifierMs`). **Neopravené
— treba to odmerať, nie odhadnúť.**

**Opravené 11. 9. 2026, ale nie tým jednoriadkovým patchom (ea4-v1j,
ea4-cb4).** `PressMembraneKey` ostal presne taký, aký je opísaný vyššie —
namiesto záplaty na ňom dostal medzerník (a celých devätnásť ostatných
klávesov) živú vrstvu `HoldMembrane`, ktorá sa ORuje do portov nezávisle
od frontu rámcov, presne ako dnes `membraneShift_`. Odmerané:
`medzerník+F4` cez `HoldMembrane` povie „komunikace" a **nevojde** —
nasledujúci samostatný F1 dá „zaznamnik" (hlavné menu), kým po samotnom
F4 dá F1 „vloz telefonni cislo" (vnútri komunikácie). Rada `Alt+F1`–`Alt+F8`
je tak dostupná cez živú vrstvu; `PressMembraneKey`/`kE3` (jeden hotový
akord poslaný naraz) má bug ďalej — nie je dôvod ho opravovať, lebo
interaktívna cesta ním už nejde.

Pri hľadaní alternatív sa našlo aj toto, a môže sa hodiť: tabuľka
rozšírených klávesov na `1DFD6` je zoznam dvojíc ukončený `00 00`
(kurzory, Home, End, PgUp, PgDn, Insert, Delete, pravý Ctrl, pravý Alt,
PrtSc, Enter z numerickej časti). **Nie je v nej `5Dh`**, teda kláves
Aplikácie, ani `5Bh`/`5Ch` — v roku 1992 neexistovali. Kláves Aplikácie
je jediný naozaj voľný kláves, aký sa našiel; nepoužil sa preto, že na
mnohých klávesniciach chýba, ale ak by raz bolo treba tretiu skratku,
toto je miesto, kde ju hľadať.

Ostáva otvorené a **neodložené len preto, že sa naň zabudlo**:

- **Medzerníkové akordy na ovládanie emulátora** — nápad používateľa,
  27. 8. 2026, a fyzikálne sedí: na dvadsaťklávesovej klávesnici niet Ctrl,
  takže medzerník je prirodzený modifikátor, a hardvér ho tak aj vidí
  (`IOPORT.H`: medzerník je bit 7 portu `bkb_row0`, teda ten istý port ako
  šesť bodov; `BrailleBit` mu už dáva `0x80`).

  **Pozor, priestor nie je prázdny.** `C-DEVEL.G:39` hovorí: „Control D
  (Dots 4,5,6 held down with the Space Bar, then type a D)" — Space+body456
  je Eurekin **vlastný prefix Ctrl** a potom sa čaká celé písmeno, čiže je
  to dvojkrokový stavový automat. A shift s holým medzerníkom je Escape
  (`1D52F`). Voľnú množinu treba **odmerať, nie odhadnúť**.

  Obava z chŕlenia medzier neplatí: hostiteľ držaný medzerník do stroja
  neposiela vôbec. Akord sa skladá, kým sú prsty dole, a `PressBraille`
  vloží jeden stlačovací a jeden púšťací rámec bez akéhokoľvek stavu.
  Rozhodovací bod pre „je to náš akord?" už teda existuje — pri pustení
  posledného prsta, bez časovača a bez prahu. Cena je tá, čo platí už dnes:
  holý medzerník sa doručí až pri pustení.

  Návrh: **len v braillovskom režime.** V externom režime sa prsty pri písaní
  prekrývajú a medzerník ešte dole pri ďalšom písmene by robil falošné
  akordy; navyše tam Ctrl je. A každý emulátorový akord sa musí ozvať inak
  než Eurekiným hlasom, inak sa „akord nefunguje" nedá odlíšiť od „akord
  zožral stroj" — oboje je ticho.
- **Sonda na to, čo Eureka z klávesnice zje** — dvojica krátkych `.COM`
  programov, ktoré ohlásia prijatý kód a skončia na Escape. Cesta je
  v manuáli celá:

  - surový kód: `ld b,2` (`dev_kb`, `DEVICE.LIB:24`) a BIOS volanie **18**
    (`BIOS_DEV_INPUT`, `BIOS.H`); `ld hl,(0001h)` dá WBOOT, teda položku 1,
    takže položka 18 je `HL+51`. Kód klávesy príde v `A` — hodnoty z `KB.H`.
  - čo z toho pustila konzola: `BIOS_DEV_CONTROL` = 22, `B` = 11
    (`dev_console`), `C` = 7 (`con_ctl_getkey`).

  Cenná je až **odlišnosť** oboch: čo ovládač vyrobí a konzola nedoručí,
  to zjedla konzola. Výpis cez BDOS 2 ide na `cono_list`, takže stroj to aj
  povie a náš stub BIOS funkcie 4 to zapíše na hostiteľskú konzolu — jeden
  program pre skutočný stroj aj pre nás. Assembler netreba, stačí Python
  v `tools/`, a výsledok sa dá overiť disassemblovaním cez `z180dis.py`.

  **Obmedzenie, ktoré treba povedať vopred:** takto sa zmeria len to, čo je
  voľné, kým beží program. Hlavné menu je tretia vrstva nad oboma sondami
  a môže zjesť aj to, čo obe videli. Druhú polovicu musí rozhodnúť
  `diag_probe` a počúvanie priamo v menu.

**Neodskúšané v ostrej relácii s NVDA zostáva:** `NVDA+T` počas spánku, dialógy
(Nastavenia, Pomocník) a prechod cez `Shift+F11` tam a späť. Zo zdrojákov aj
z merania to vychádza, ale povedané to nie je.

**Doplnené 7. 9. 2026: toto už neplatí.** Majiteľ potvrdil, že doplnok sa
od začiatku používa aj ladí v ostrých reláciách s NVDA a funguje, ako má.
Odsek vyššie zostáva ako záznam toho, čo bolo overené len zo zdrojákov
v čase, keď vznikol; ako zoznam nedokončenej práce sa čítať nemá.

### 6.19 Podpriečinky sa ignorujú — rozhodnuté

**Uzavreté 28. 8. 2026, celé znenie v `HANDOFF-archiv.md`.** CP/M adresáre
nemá, podpriečinky sa preskakujú a nehlási sa to nijako; dôvod je
v `CLAUDE.md` v sekcii o konzole.

### 6.20 Ctrl+D vyzeral pokazene, keď bol len vypnutý — opravené

**Uzavreté 28. 8. 2026, celé znenie v `HANDOFF-archiv.md`.** O hlásení
rozhoduje okno a ide do `MessageBox`, nie do konzoly, ktorá v tej chvíli
ešte neexistuje; pravidlo je v `CLAUDE.md`.

### 6.21 clangd hlásil chyby v kóde, ktorý sa prekladá čisto

**Uzavreté 28. 8. 2026, celé znenie v `HANDOFF-archiv.md`.** Rieši to
`.clangd` v koreni repozitára a hovorí o ňom `CLAUDE.md` v Zostavení.

### 6.22 Správa diskiet — celá spravená

**Uzavreté 9. 9. 2026, celé znenie v `HANDOFF-archiv.md`.** Hotové je
všetko: perzistencia a výmena diskety za behu, ponuka `Disketa`, sloty
rýchlej voľby, dialóg `Nová disketa`, zámok proti zápisu aj rozdeľovač
kolekcie so sprievodcom. Vrstvy stoja v `src/disk_stash.*`,
`src/disk_layout.*`, `src/disk_split.*` a `src/settings.*`, pravidlá
o nich v `CLAUDE.md` a držia ich `disk_test`, `settings_test`
a `integration_test`.

V archíve má sekcia nadpis „návrh, sčasti spravené“ — taká vznikla a text
sa pri sťahovaní neupravuje. Že je celá spravená, hovorí jej vlastná
posledná veta.

### 6.23 Export orezával programy BASICu na prvom 1Ah — opravené

**Uzavreté 29. 8. 2026, celé znenie v `HANDOFF-archiv.md`.** Textové typy
sú allowlist v `VirtualDisk::IsTextType`, `BAS` v ňom nie je a drží to
`disk_test` kontrolou `klasifikacia_typov_je_pribita`. Pravidlo je
v `CLAUDE.md`, podrobnosti aj v `tests/README.md`.

### 6.24 Disketa je objekt, nie recept — hromadné kopírovanie to odhalilo

**Uzavreté, celé znenie aj s meraniami je v `HANDOFF-archiv.md`.** Slot
rýchlej voľby s `*pamat` vyrobil pri každom vložení novú prázdnu disketu,
takže Eurekine hromadné kopírovanie prišlo pri druhej výmene o to, čo samo
zapísalo — tichá strata dát. Sloty 1 až 9 sú odvtedy miesta, kde diskety
**sú** (`src/disk_stash.*`), priečinková disketa sa neodkladá, polička na
disketu bez slotu neexistuje a na disketu v pamäti bez slotu sa pýta
`MainWindow::ConfirmLosingDiskette`. Pravidlo stojí v `CLAUDE.md`
(rozvrstvenie GUI) a drží ho `disk_test`. Otvorené z tejto témy zostáva
toto:

**Druhý dôsledok toho istého pravidla, doplnený 30. 8. 2026: 6.26,
uzavretý 31. 8. 2026 spolu s 6.28.** Ak je disketa objekt, musí sa dať
zamknúť bez ohľadu na médium. Dialóg slotov to popieral zošedeným
políčkom; teraz to políčko platí pre disketu v ktoromkoľvek slote a šedé
je len tam, kde ešte žiadna disketa nie je.

**Čo zostalo nedokončené:** režim `kopia` v `integration_test`, ktorý mal
ten scenár prehrať sám. Zápasil som so synchronizáciou reči — hlášky
chodia oneskorene, kláves reč preruší a „ano“ + „kopíruji“ dá reťazec,
v ktorom sa dá nájsť „okop“ — a nedotiahol som ho, tak som ho zahodil,
aby v sade nezostal zlyhávajúci test. Zásobník drží `disk_test`, ale
**celá cesta cez ROM zatiaľ testom krytá nie je**; kto sa k tomu vráti,
pozor na tie tri pasce a na `diag_probe`, ktorý na to má tokeny (`?text`,
`slot1`/`slot2`, `stav`, `spin:`).

### 6.25 Ponuka `Disketa` mala jeden úkon pod tromi menami — zjednotené

**Nahlásil majiteľ 30. 8. 2026** vetou, ktorá je presnou diagnózou: „na
začiatku sme mali vložiť disketu, potom pribudlo *nová disketa*, akoby to
isté, potom *správa diskiet*“. Nebol to zmätok používateľa, bol to zmätok
ponuky.

**Príčina.** V ponuke sú vecne len štyri úkony — vložiť, vysunúť,
zamknúť, uložiť kópiu — a k tomu upratovanie slotov. Vkladanie ale malo
**tri vchody s tromi menami** (`Vložiť z priečinka…`, `Nová disketa…`,
sloty), hoci sa líšili iba tým, **odkiaľ disketa príde**. „Nová disketa“
je zdroj, nie úkon, a keďže bola pomenovaná slovesom, čítala sa ako
samostatná schopnosť programu.

Doložené to bolo tým, že sa obe cesty stretávali na tom istom riadku:
`ID_DISK_INSERT` aj `NewDiskDialog::Kind::kFolder` volali
`PostMountDisk(folder, settings_.disk_locked(folder))` a obe najprv
`ConfirmLosingDiskette()`. Nie podobné — **identické**. A prepínač, ktorý
to robil, sa volal „Z existujúceho priečinka“ v dialógu s titulkom **Nová
disketa**, teda dialóg si protirečil s vlastným menom.

Druhá polovica bola inflácia podstatných mien: **disketa, priečinok,
pamäť, slot, rýchla voľba** — päť slov na dve veci. „Priečinok“ je
mechanizmus, ktorý presiakol do reči; pre používateľa je priečinok
disketa. A „slot“ so „rýchlou voľbou“ boli dve mená na jedno miesto, čo
je v ponuke, po ktorej sa chodí sluchom, o jedno meno viac.

**Čo sa spravilo (rozhodol majiteľ, obe otázky):**

- Ponuka pomenúva úkon, nie zdroj: `Vložiť disketu z priečinka…`
  (`Ctrl+I`) a `Vložiť novú disketu…` (`Ctrl+M`). Rozdiel v mene je
  presne ten, čo je v skutočnosti.
- `Kind::kFolder` zrušený aj s prepínačom, s vetvou v `ID_DISK_NEW`
  a s druhým `win::PickFolder` v `NewDiskDialog::OnCommand`.
  `IDC_NEW_FOLDER` (1030) sa **nepriraďuje znovu**, aby stará `.res` nemohla
  padnúť na to číslo.
- Zvyšné tri prepínače menujú to, na čom záleží — či sa disketa uchová
  sama: `Trvalá`, `Dočasná v pamäti`, `Dočasná v pamäti,
  nenaformátovaná`. Predtým menovali mechanizmus („nový prázdny
  priečinok“).

  **Opravené v ten istý deň po pripomienke majiteľa:** prvé znenie toho
  prostredného bolo „Dočasná v pamäti — **zanikne s emulátorom**“, a to
  je nepravda. Disketa v pamäti zanikať nemusí: `Ctrl+U` ju uloží
  kedykoľvek a `main.cpp` sa pri ukončení pýta sám. Vyhlásiť stratu za
  hotovú vec je varovanie pred niečím, čomu program práve bráni. Znie to
  preto `prežije, len keď ju uložíte do priečinka` — povie aj podmienku,
  aj to, že cesta existuje. Poučenie je všeobecné: **popiska, ktorá raz
  prestrelí, je popiska, ktorej sa nabudúce neverí** — a v programe, kde
  je zvuk a text celé rozhranie, je to draho zaplatené.
- „Rýchla voľba“ zrušená ako druhé meno slotu: `Spravovať sloty…`,
  titulok `Sloty s disketami`, a rovnaké slovo v hláškach o prázdnom
  a stratenom slote.

  **Tlačidlo `Priradiť priečinok…` sa najprv premenovalo na `Priradiť
  disketu…` a majiteľ to ešte v ten deň zamietol — právom.** Volá
  `win::PickFolder`, takže vie do slotu dať len cestu; značka `*pamat` sa
  doň dostala jedine tlačidlom `Sem vloženú disketu`, a to len keď
  disketa v pamäti zrovna bola v mechanike. Meno teda sľubovalo obe veci
  a robilo jednu — tá istá chyba ako „zanikne s emulátorom“ o pár riadkov
  vyššie, len ju tentoraz spravil agent pri „zjednocovaní slovníka“.
  **Zjednocovanie mien je zmena významu, nie kozmetika**; nové meno treba
  overiť proti tomu, čo funkcia naozaj robí.

- **Slot má odvtedy štyri tlačidlá**, pribudlo `Sem novú v pamäti`
  (`IDC_SLOT_NEWRAM`), ktoré slotu dá `kSlotRam`. Nič nevyrába — disketu
  v pamäti robí worker pri prvom vložení slotu, ktorý ešte nič odložené
  nemá.

  Majiteľ navrhol použiť na to rovno dialóg `Nová disketa`. Zamietnuté
  z vecného dôvodu, nie z vkusu: **slot unesie práve dve veci** (cesta
  alebo `*pamat`), kým ten dialóg ponúka tri druhy, z ktorých
  nenaformátovaná do slotu nesmie (`RefreshEnabled` jej výber slotu
  zošedí) a „trvalá — nový priečinok“ si slot priradí vlastným
  comboboxom. Zdieľaný dialóg by pred dvojznačnú otázku postavil štyri
  voľby, z toho dve slepé.

  Pri tom sa opravila aj **kolízia mnemoník**, ktorá tam bola predtým:
  `&Vyprázdniť slot` a `Sem &vloženú disketu` majú pre Windows to isté
  písmeno, takže `Alt+V` medzi nimi prepínal namiesto stlačenia. Teraz
  `Vyprázdniť s&lot`.

**Čo to stálo.** Priečinkovej diskete sa už nedá priradiť slot v tom
kroku, v ktorom sa vkladá — combobox v dialóge zostal, ale ten dialóg
priečinkové diskety už nevkladá. Náhrada je `Spravovať sloty → Sem
vloženú disketu`. Pozor, netýka sa to diskety v pamäti: tá sa do slotu
priraďuje pri vytvorení ďalej, a to je vec, ktorú si majiteľ vypýtal
28. 8. 2026 (viď 6.22, „Slot unesie aj disketu v pamäti“).

**Vedľajší nález, opravený v `SlotsDialog::SetSlotAndRefresh`.** Slot,
ktorému sa v jednom sedení dialógu najprv dalo `Sem vloženú disketu`
a potom sa prepísal (`Priradiť priečinok…`), si nechal `assignedCurrent_`.
Okno preto po OK zapísalo do nastavení priečinok a **zároveň** poslalo
`PostAssignSlot` na to isté číslo, takže worker pod ním zaparkoval disketu
z pamäte. A keďže `kInsertSlot` berie zo zásobníka **skôr**, než sa pozrie
na cestu (`emulator_thread.cpp`, vetva `stash.Take(command.slot)`), `Ctrl+3`
by podal disketu z pamäte, kým ponuka menuje priečinok. Tichý rozpor medzi
nastaveniami a zásobníkom, nie strata dát. Sľub sa teraz ruší pri každom
prepísaní slotu; `Vyprázdniť slot` už na to nepotrebuje vlastnú vetvu.
Nebolo to zadanie — je to chyba, ktorá tam bola predtým, a opravená je
preto, že nové tlačidlo by ju zdedilo. Testom krytá nie je.

**Čo sa nemenilo, hoci to tak vyzerá.** Zámok je aj v ponuke (`Ctrl+Z`,
médium v mechanike), aj políčkom v dialógu slotov (vybraný slot). Nie sú
to dve mená na jednu vec, sú to dve rôzne otázky o tej istej vlastnosti
a `Settings::SameDisk` ich drží v zhode.

Overené: `build.bat` bez varovania, dvanásť `PASS`, a všetky nové
reťazce nájdené v hotovom EXE v UTF-16 vrátane diakritiky (`Trvalá — nový
priečinok`, `Sloty s disketami`, `Vložiť disketu z priečinka`), staré
(`Z &existujúceho priečinka`, `Rýchla voľba`) v ňom už nie sú.
Kontrolovaná bola aj negatívna vzorka, aby test naozaj meral.

### 6.26 Zámok diskety v pamäti — model to vie, dialóg to popiera — opravené

**Nahlásil majiteľ 30. 8. 2026** vetou, ktorá je pravidlo, nie pripomienka:
*„Ak disketa je objekt, MUSÍ sa dať zamknúť. A je jedno či je/nie je
v pamäti.“* Je to priamy dôsledok 6.24 a treba ho brať tak.

**Model to už tak robí a je to odmerané.** Zámok je člen `VirtualDisk`
(`write_protected_`), `DiskStash::Put` odkladá celý objekt kópiou
a `Machine::InsertDisk` je `disk_ = disk`, takže notch cestuje s diskettou.
Odmerané sondou na bežiacej ROM:

```
diag_probe ROM DISK seq 12000000 slot2 +wp stav slot1 stav slot2 stav
slot2  -> [vlozeny slot 2: v pamati]
+wp    -> [zamok proti zapisu zapnuty]
stav   -> [v pamati, suborov=0, zamknuta]
slot1  -> [vlozeny slot 1: priecinok]
slot2  -> [vlozeny slot 2: v pamati]
stav   -> [v pamati, suborov=0, zamknuta]
```

Disketa v pamäti odišla do slotu zamknutá a vrátila sa zamknutá. (Riadok
`slot1` hovorí „zamknuta“ z iného dôvodu — sonda si slot 1 zamyká sama
v svojej vetve — takže dôkazom je prvý a posledný `stav`, nie ten
prostredný.)

**Chybný je hostiteľský dialóg.** V `Sloty s disketami` je políčko
`Zamknúť túto disketu proti zápisu` pri pamäťovom slote **zošedené**, lebo
`SlotLockIsRemembered` (kedysi `SlotCanLock` — to meno bolo časť problému)
sa pýta na to, či sa zámok dá **zapamätať**, a odpoveď použije na to, či sa
dá **nastaviť**. Sú to dve rôzne veci:

- **zámok diskety** — vlastnosť objektu, funguje na akomkoľvek médiu, trvá
  presne tak dlho ako disketa,
- **zapamätaný zámok** — riadok `zamok1=` v `nastavenia.txt`, vedený podľa
  cesty; `Settings::SetDiskLocked` pamäťový zahodí (`settings.cpp:244`),
  a správne, lebo by ukazoval na nič.

Zošedené políčko teda tvrdí „táto disketa sa nedá zamknúť“, čo je nepravda.
Pravda je „tento zámok neprežije ukončenie emulátora“. Je to ten istý druh
prestrelenej popisky ako „zanikne s emulátorom“ v 6.25 — a všimnime si, že
to už je tretíkrát v jednom dni: **keď sa niečo nedá uložiť, neznamená to,
že sa to nedá nastaviť.** Stojí za to hľadať ďalšie miesta, kde je
perzistencia zamenená za schopnosť.

**Rozhodnuté a spravené 31. 8. 2026 (majiteľ zadal „všetko" spolu
s 6.28).** Z troch možností, ktoré tu stáli — disketa v slote, slot ako
predpis, disketa, čo ešte neexistuje — platí **prvá**: políčko sa vzťahuje
na **disketu, ktorá je v tom slote**. Dôvod nie je vkus. Pri priečinkovom
slote to už tak bolo: zoznam `zamok1=` je vedený **podľa cesty**, nie podľa
čísla slotu, takže cesta je len *meno diskety*. Pri neuloženej diskete je
tým menom sám objekt v zásobníku. Je to tá istá vec bez mena, ktoré by sa
dalo zapísať do súboru — nie druhý druh zámku.

Tretia možnosť **zanikla**, a zabila ju veta majiteľa. Skúsil som dôvod
zošedenia napísať do zoznamu (`Neuložená disketa (vznikne pri vložení)`)
a on to zamietol dvakrát: každé slovo v tom riadku sa číta nahlas pri každej
šípke, a hlavne — **disketa vzniká pri vytvorení, nie pri vkladaní**. To, že
ju worker vyrábal až pri prvom vložení, je naše účtovníctvo, nie jeho úkon.

Keď to bolo raz vyslovené, ukázalo sa, že chyba nebola v texte, ale
o poschodie nižšie: **tlačidlo `Sem novú neuloženú` sa volá po vytvorení
a nič nevytváralo.** Zapísalo len značku `*pamat`. Preto som ten text vôbec
musel písať — vysvetľoval som popisku, ktorá mala byť pravdivá sama. Odvtedy:

- `DiskStash::CreateEmptyIfMissing` a príkaz `kEnsureSlotDisk`. Tlačidlo
  disketu naozaj vyrobí (pri OK, cez frontu — zásobník je workerov).
- `main.cpp` po `Start()` pošle ten istý príkaz za každý slot, ktorý majú
  nastavenia označený `*pamat`. Značka reštart prežije, polička nie, takže bez
  toho by slot po reštarte znovu nemal disketu. Deväť prázdnych stojí najviac
  ~7 MB haldy a nesú nula súborov, takže otázka pri ukončení sa na ne nepýta.
- Políčko zámku je odteraz zošedené **len pri naozaj prázdnom slote**. Žiadna
  výnimka, žiadny text.

**Pri tom vypadla latentná chyba z rodiny 6.25.** `kInsertSlot` bral
z poličky **skôr**, než sa pozrel na to, čo slot menuje. Keď sa použitý
pamäťový slot prepísal na priečinok, `Ctrl+3` naďalej podával disketu
z poličky, kým ponuka menovala priečinok — tiché a nesprávne. Poradie je teraz
opačné: rozhoduje značka slotu, polička až potom. Odložená disketa sa pritom
**nezahadzuje** — môže na nej niečo byť a `main.cpp` sa na ňu pri ukončení
spýta. Nedosiahnuteľná do konca relácie je rozhodnutie používateľa; zmazaná
bez opýtania by nebola.

Drží to `SlotGetsItsDisketteWhenItIsSetUp` v `disk_test`, a jeho podstatná
polovica je druhé volanie: „vyrobiť“, ktoré by pri ďalšom OK bežalo znovu, by
vrátilo prázdnu disketu namiesto tej popísanej — tá istá tichá strata ako
6.24, len dosiahnutá z dialógu namiesto z klávesu.

Druhá možnosť (slot ako predpis) je zamietnutá: bola by to nová vlastnosť
slotu a spor s 6.24.

**Ako je to spravené.**

- `DiskStash::SetWriteProtected` a `WriteProtected` — zámok sa dá hýbať aj
  na diskete, ktorá leží na poličke.
- `EmulatorThread::PostSetSlotWriteProtect` → `kSetSlotWriteProtect`.
  Worker rozhodne, kde tá disketa je: keď je slot ten, čo je práve
  v mechanike, ide zámok na `machine`, a okno o tom dostane
  `WM_EMU_DISK_CHANGED` (titulok, tón); inak na zásobník a nehlási sa nič,
  lebo sa nič viditeľné nezmenilo.
- Worker publikuje dve atomické bitové masky, `stash_holds()`
  a `stash_locked()`. Bez nich sa okno nemá ako spýtať — zásobník je jeho.
- `SlotsDialog` dostáva navyše `Present` a `currentLocked`. **Prestal si
  odpoveď odvodzovať z reťazca slotu**, a to je jadro opravy: z `*pamat`
  sa dá odvodiť „zámok sa nezapamätá", ale nie „disketa neexistuje", a stará
  `SlotLockIsRemembered` odpovedala prvým na druhé.
- `SlotLockIsRemembered` → `SlotLockPersists`, a používa sa už len na to,
  ako sa riadok pomenuje: `— zamknutá` proti `— zamknutá dočasne`.

**Druhá vec, ktorá z toho vypadla.** Keď políčko ukazuje **skutočný** zámok
diskety v mechanike (a musí, inak by hovorilo o niečom inom než riadok nad
ním), musí ho vedieť aj zmeniť — inak by dialóg ukázal pravdu a po OK ju
nechal tak. Okno preto posiela `PostSetSlotWriteProtect` aj pre slot, ktorý
je práve v mechanike. So strážou: keď ten slot v tom istom sedení dialógu
prepíšeš inam, políčko je už o inej diskete, a worker porovnáva len čísla
slotov — zámok by sadol na tú, čo v mechanike zostala. Je to ten istý druh
tichého rozporu ako `assignedCurrent_` v 6.25.

**Pasca, ktorá pri tom vyšla najavo.** Pôvodná slučka v `IDC_SLOT_LOCK`
zaškrtávala každý slot, pre ktorý `Settings::SameDisk` povedala „tá istá
disketa". Dva neuložené sloty majú oba hodnotu `*pamat`, takže `SameDisk`
ich vyhlási za jednu disketu — a sú to dve rôzne diskety na dvoch rôznych
poličkách. Značka nie je meno, je to **neprítomnosť mena**. Slučka preto
beží len nad slotmi, ktoré menujú priečinok.

**Testom kryté.** `disk_test` má `StashKeepsTheLock`: zámok prežije
`Put`/`Take`, sloty sa nemiešajú, zámok sa dá nastaviť aj zrušiť na
poličke, a prázdny slot ani slot 0 sa zamknúť nedajú. `settings_test`
naďalej drží, že sa taký zámok **nezapamätá** — a komentár tam teraz
hovorí, že to nie je to isté ako „nedá sa nastaviť".

### 6.27 Šípky nekrúžili po prepínačoch v Nastaveniach — opravené

**Nahlásil majiteľ 31. 8. 2026:** v `Nastavenia` sa šípkami nedalo prejsť
medzi `Braillovská` a `Externá`, hoci v `Nová disketa` to ide.

Príčina nie je v kóde, je v `eureka.rc`. Skupina, po ktorej šípky krúžia,
začína prvkom s `WS_GROUP` a končí až **ďalším** prvkom s `WS_GROUP` — čo
je medzi tým, patrí dnu, aj keď to fokus prijať nevie. Za prepínačmi
v `IDD_SETTINGS` stál `GROUPBOX "Diagnostika"` bez `WS_GROUP`, takže bol
tretím členom skupiny, a krúženie o neho zakoplo.

Odmerané na hotovom EXE — dialógová šablóna sa vytiahne z resource,
`CreateDialogIndirectParamW` ju vyrobí skrytú a `IsDialogMessageW` dostane
ručne poskladaný `WM_KEYDOWN`. Nie je na to potrebná obrazovka ani myš.
Pred opravou: šípka dole z `Braillovskej` prišla na `Externú` a **tam
zostala stáť pri každom ďalšom stlačení**, šípka hore neurobila nič.
Po oprave sa fokus točí medzi oboma a `BM_GETCHECK` potvrdzuje, že sa
mení aj samotný výber, nie iba fokus.

`IDD_NEWDISK` bol v poriadku len náhodou: za jeho tromi prepínačmi
nasleduje `LTEXT` a **windres dáva `LTEXT` `WS_GROUP` implicitne**.
To je zdroj mýlky — rovnaká štruktúra v dvoch dialógoch, iné správanie,
a rozdiel nie je v `.rc` vidieť. Preto je `WS_GROUP` v `IDD_SETTINGS`
napísané výslovne aj s dôvodom.

Pri tej príležitosti aj `IDD_SLOTS`: zoznam, štyri tlačidlá a políčko
zámku boli **jedna skupina**, takže šípka z tlačidla prešla cez ostatné
tlačidlá, potom cez zámok a nakoniec do zoznamu, kde ešte aj prepla
vybraný slot. Teraz krúžia tlačidlá medzi sebou a zámok stojí sám.
`Tab` sa nemenilo — `WS_GROUP` naň nemá vplyv.

Nekryté testom, a zámerne: `run-tests.bat` drží dvanásť procesov a nič
z toho nie je GUI. Meranie je jednorazový skript typu sondy. Kto siahne
na skupiny v `.rc`, nech si ho spraví znovu — postup je hore v odseku.

### 6.28 Disketa nie je „v pamäti“, je **neuložená** — pomenované, a Ctrl+U je Uložiť ako

**Nahlásil majiteľ 31. 8. 2026** vetou, ktorá zrušila dvojročný slovník:
*„takže vlastne každá disketa je v pamäti. To je ešte zamotanejšie.“*
A hneď aj model, ktorý ho nahrádza: **disketa = dokument v editore.**
Dokument môže, ale nemusí mať meno; či je chránený proti zápisu, je
vlastnosť **jeho**, nie karty, na ktorej je otvorený.

**Mal pravdu, a doslova.** `Mount` prečíta priečinok **raz** a poskladá
z neho obraz 800 KiB (`BuildImage`); hosť potom celý čas píše len do toho
obrazu a späť to ide až vo `Flush`, keď radič dopísal. Priečinková disketa
teda s priečinkom **rovno neinteraguje** — je v pamäti presne tak ako tá
druhá. Rozdiel bol vždy len v dvoch veciach: má kam zapisovať, a má meno,
podľa ktorého sa dá zapamätať jej zámok. Slovo „RAM“ nepomenúvalo ani
jednu z nich, a práve preto sa dalo prečítať ako „nedá sa zamknúť“ (6.26).

**Kde analógia praská, a je to poctivé priznať.** Formátovanie: `FormatTrack`
na diskete s priečinkom nespraví nič (6.5). To je jediné miesto, kde meno
mení sémantiku samotného dokumentu, nie len to, kam sa ukladá — preto má
**vlastný predikát s vlastným dôvodom**, `formatting_erases()`, a nie
`!has_home()`. Druhá vec: `dirty_` nikdy neznamenalo „zmenené“, ale „dlhuje
niečo svojmu priečinku“, a disketa bez priečinka ten dlh nikdy nesplatí.
Otázka pri ukončení sa preto pýta na `StoredFiles() > 0`, teda „je neprázdna“.
Hlavička to teraz hovorí a zakazuje čítať `dirty_` ako používateľský stav.

**Čo sa premenovalo.** `Media` a `media()` zanikli. Zostalo `present()`
a pribudlo **`has_home()`** — priečinok, z ktorého sa disketa načíta a do
ktorého sa sama zapisuje. `folder_`/`folder()` → `home_`/`home()`,
`CreateRamDisk` → `CreateEmpty`, `DiskState::inMemory` → `unsaved`,
`DiskState::folder` → `home`, `SlotIsRam` → `SlotIsUnsaved`, `kSlotRam` →
`kSlotUnsaved`, `NewDiskDialog::Kind` na `kNewFolder`/`kUnsaved`/
`kUnformatted`, `IDC_NEW_RAM` → `IDC_NEW_UNSAVED`, `IDC_SLOT_NEWRAM` →
`IDC_SLOT_NEWUNSAVED` (čísla zostali).

**Značka v súbore s nastaveniami zostala `*pamat`** a musí zostať: je
zapísaná v súboroch, ktoré už existujú, a jej zmena by pri najbližšom štarte
vyprázdnila každý pamäťový slot — a ticho. Meno konštanty je pojem, hodnota
je jeho pravopis na disku.

**V reči pre používateľa: „v pamäti“ → „neuložená“.** Titulok, ponuka,
prepínače v `Nová disketa`, tlačidlo v slotoch, otázky pri výmene aj pri
ukončení, `--help` aj README. „Neuložená“ nie je len presnejšie, je to
**podmienené** slovo: hovorí, že cesta preč z toho stavu existuje. Presne
to, čo 6.25 žiadalo od popisky, ktorá raz prestrelila.

**A to slovo si vynútilo tretiu zmenu: `Ctrl+U` je odteraz Uložiť ako.**
Kým „uložiť do priečinka“ znamenalo len kópiu, titulok by hneď po uložení
stále hlásil „neuložená“ — teda by klamal v okamihu, keď používateľ práve
uložil. `VirtualDisk::SaveAs` preto priečinok **prevezme**: disketa doň
odvtedy zapisuje sama, dostane meno do titulku a `RememberDisk` ju zapíše
ako disketu na budúci štart. Jedno pravidlo pre obe diskety — disketa, čo
priečinok už mala, sa presťahuje, starý si ponechá svoje — lebo dve pravidlá
by od používateľa žiadali vedieť, v ktorom z nich práve je.

**Toto miesto v kóde už raz v editorových pojmoch myslelo a nikto si toho
nevšimol.** `main.cpp` pri ukončení ponúka `PickFolderToCreate`
s komentárom *„A name that does not exist yet is the point here“* — to je
doslova Uložiť ako nad nepomenovaným dokumentom. Bolo to jediné také miesto
v programe; teraz je to posledná šanca, nie jediná.

**Dve pasce v `SaveAs`, obe tiché.**

- **`imported_` treba prestavať.** Ten zoznam viaže obraz na priečinok
  a `ExportImage(writeBack=true)` podľa neho presúva zmazané súbory do
  `.eureka-trash`. Keby `SaveAs` priečinok prevzal a zoznam nechal prázdny,
  v deň uloženia by bolo všetko v poriadku — a disketa by odvtedy prestala
  rešpektovať mazanie, lebo write-back zahadzuje len súbory, o ktorých vie.
  `ExportImage` má preto parameter `adopted` a `SaveAs` ním `imported_`
  nahradí. Drží to `SavingAdoptsTheFolder`.
- **Formát.** Priečinok je filesystem, takže po prevzatí `formatted_.set()`.
  Nenaformátovaná disketa uložená do priečinka je odvtedy naformátovaná —
  je to jediná vec, ktorú ukladanie na médiu naozaj mení, a je napísaná
  v hlavičke aj krytá testom (`SavingAnUnsavedDisketteGivesItAHome`).

**Premenovanie zrazilo dve mnemoniky, a nahlásil to majiteľ.** `&Trvalá`
a `&Dočasná v pamäti` niesli `T` a `D`; ako `&Uložená` a `&Neuložená` si
vzali `U` a `N` — lenže `U` už mal `&Uložiť do slotu:` a `N` mal
`ne&naformátovaná`. V `IDD_NEWDISK` teda vznikli **dva** konflikty naraz
a `Alt+U` pritom sadol rovno na výber slotu, teda na popisku, ktorá sa
nemenila. Teraz je to `Ul&ožená` (O), `&Neuložená` (N),
`nena&formátovaná` (F) a `Alt+U` zostáva slotu.

**A ešte jedna vec, ktorú nahlásil majiteľ v ten istý deň: popiska zoznamu.**
Stálo v nej `Sloty — vkladá ich F11 a číslo s Ctrl:` a je to návod na klávesy
v mieste, ktoré má povedať, čo ten zoznam je. Tie skratky sú v ponuke Disketa,
v Pomocníkovi aj v README; tu sa len čítali nahlas pri každom otvorení dialógu.
Teraz je to `Sloty:`. Nebolo to z tejto zmeny — stálo to tam predtým — ale
pravidlo je odteraz v `CLAUDE.md` a platí pre celé GUI.

**Poučenie je metodické, nie o písmenách: premenovanie tlačidla je zmena
mnemoniky.** V `.rc` to vidieť nie je — ampersandy sú roztrúsené po
reťazcoch, ktoré sa lámu cez viac riadkov — a windres na kolíziu
neupozorní. Meria sa to tak ako `WS_GROUP` v 6.27, na **hotovom EXE**:
`FindResourceW(RT_DIALOG)` → `CreateDialogIndirectParamW` (vyrobí ho
skrytý, netreba obrazovku) → `EnumChildWindows` + `GetWindowTextW`,
a písmená za `&` sa zoskupia. Odmerané po oprave: `IDD_SETTINGS` 0,
`IDD_SLOTS` 0 (L, N, P, S, V, Z), `IDD_NEWDISK` 0 (F, N, O, P, R, U).
Skript je jednorazový, v scratchpade; do `run-tests.bat` nejde z toho
istého dôvodu ako meranie skupín — tých dvanásť procesov je bez GUI.

**Čo sa nezmenilo:** prepínač `--ram-disk` (je v skriptoch používateľov),
značka `*pamat` a číslovanie `IDC_*`.

Overené: `build.bat` bez varovania, dvanásť `PASS` (`disk_test` má
144 kontrol namiesto pôvodných 63), a všetky nové reťazce nájdené
v hotovom EXE v UTF-16 vrátane diakritiky — `neuložená`,
`Neuložená disketa`, `Sem &novú neuloženú`, `— zamknutá dočasne`,
`Odteraz je to jej priečinok a zapisuje sa doň sama.`
Staré (`disketa v pamäti`, `Disketa v pamäti`, `&Dočasná v pamäti`,
`Sem &novú v pamäti`, `&Trvalá — nový priečinok`) v ňom už nie sú.
Kontrolovaná bola aj negatívna vzorka, aby test naozaj meral.

**Čo z toho zostáva otvorené.** Nič z tejto témy, ale jedno pozorovanie
platí ďalej a je zovšeobecnením 6.26: **keď sa niečo nedá uložiť,
neznamená to, že sa to nedá nastaviť.** Oplatí sa hľadať ďalšie miesta,
kde je perzistencia zamenená za schopnosť.

### 6.29 Porty a masky majú mená z manuálu — `src/eureka_io.h`

Emulátor mal 302 šestnástkových literálov v `machine.cpp` a 36
v `emulator_thread.cpp`. Číslo portu, bit latchu, príkaz radiča a kód klávesu
vyzerali v kóde rovnako, a jediné, čo ich rozlišovalo, bol komentár nad nimi.
Teraz je z nich 27 a 4; zvyšok sú adresy v ROM, zmerané prahy a posuny masiek,
teda veci, ktoré meno z prameňa nemajú.

**Pravidlo, podľa ktorého sú mená vybrané.** Meno je to, ktoré používa jeho
prameň, prepísané do `kPascalCase` projektu — `vmsel_mask` → `hw::kVmselMask`,
`pol_disk` → `hw::kPolDisk`, `K_KEYPAD` → `hw::kKeyKeypad`. Nie krajšie
meno, ktoré by som vymyslel: meno z prameňa sa dá grepnúť v `eurekatech/`
a spor o to, čo bit robí, rozhodne Robotron, nie ten, kto písal kód. Vymyslené
meno nesie môj úsudok, a to je presne to, na čom sa tento projekt už dvakrát
popálil.

Prameň je pri každej konštante v komentári. Sú štyri:

- `IOREG.LIB` — interné registre HD64180 (`00h`–`3Fh`). Ich **bity** v ňom nie
  sú — príloha H výslovne odkazuje na Hitachi — takže mená bitov sú
  z datasheetu a v hlavičke sú tak označené.
- `IOPORT.LIB` — externé porty `80h`–`BFh` aj s maskami.
- `KB.H` — kódy klávesov Eureky.
- datasheet WD177x — príkazy a stavové bity radiča. V `eurekatech/` nie je,
  takže tie mená nesú odkaz na miesto v ROM, ktoré ich potvrdzuje.

**Jedna výnimka z toho pravidla: porty membránovej klávesnice.** Manuál si
v ich číslovaní protirečí — `IOPORT.LIB` počíta `bkb_row0 = 89h`,
`bkb_row2 = 8Ch`, kým text prílohy H tlačí tie isté popisy proti `$8C` a `$89`,
teda **row0 a row2 prehodené**. Rozpor **nie je nový**: `hardware-map.md` ho
už drží aj s dôkazom, ktorý ho rozhoduje v prospech `IOPORT.LIB` — ROM na
1D41F maskuje `89h` hodnotou `3Fh`, aby dostala šesť bodov, a na 1D206
maskuje `8Ch` hodnotou `0Fh`, aby ignorovala shift.

Preto sa tie tri porty **nevolajú** `kBkbRow0/1/2`, ale `hw::kBkbDots`,
`hw::kBkbFunction` a `hw::kBkbCursor` — pomenované podľa toho, čo nesú. Číslo
riadku by čitateľa poslalo do tej polovice manuálu, ktorá sa mýli. Je to jediné
miesto, kde hlavička meno z prameňa nepreberá, a hovorí prečo.

**Dve miesta, kde sa hodnoty zhodujú náhodou.** `kFdcStatusIndex` a
`kFdcStatusDrq` sú obe `02h`, `kFdcStatusTrack00` a `kFdcStatusLostData` obe
`04h`, `kFdcStatusSeekError` a `kFdcStatusNotFound` obe `10h` — WD177x
znamená tými bitmi niečo iné po príkaze typu I než po prenose dát. A
v dekodéri scancodov je `kCtrlFlag` = `04h` tá istá hodnota ako
`kFirstCharacter`, pričom jedno je príznak v tabuľke a druhé hranica znakov.
Obe dvojice majú dve mená zámerne. **Nezlučuj ich** — je to tá istá vec ako
`formatting_erases()` vedľa `has_home()` (6.28).

**`run-tests.bat` tento zásah nedrží a držať nemôže** — je mechanický, takže
dvanásť `PASS` by prišlo aj s prehodenou maskou. Drží ho
`tools/check_io_names.py`: prečíta hlavičku, pre každú konštantu s komentárom
menujúcim symbol z prameňa ho nájde v `IOPORT.LIB`, `IOREG.LIB` alebo `KB.H`
a porovná hodnoty. **107 overených, nula nezhôd**, 21 bez protajšku (WD177x
a vlastné konštanty). Odskúšané mutáciou: `kVmselMask` `0x40` → `0x20` zhodí
kontrolu a vráti nenulový návratový kód.

Overené aj: `build.bat` bez jediného varovania a dvanásť `PASS`.

**Doplnené 1. 9. 2026:** kontrola číta aj `SYSEQU.LIB` (kvôli `fdc_verify`,
6.30). So `IOPORT.LIB` a `IOREG.LIB` nemá ani jednu kolíziu, overené
porovnaním; teraz **108 overených, nula nezhôd**, 21 bez protajšku.
Odskúšané mutáciou aj na novom symbole: `kFdcVerify` `0x04` → `0x08` zhodí
kontrolu.

### 6.30 Mechanika mala na tri stavy jednu vetu — „vadný disk“

Majiteľ ohlásil z pamäti skutočného stroja, že nenaformátovaná disketa sa
ohlási otázkou, či ju naformátovať, prázdna mechanika slovami „disk není
založen“, a že **„vadný disk“ znel len na naozaj nečitateľnej diskete**.
Emulátor hovoril „vadný disk“ na všetko troje. Mal pravdu a ROM to dokladá
do posledného bitu.

**Kde v ROM tie tri vety vznikajú.**

- **„vadný disk“ je BDOS.** Na `1BB3D` volá BIOS READ (`C127`) alebo WRITE
  (`C12A`) a vetví sa na návratovom kóde: `0` je v poriadku, `2` → „disk je
  chráněn proti zápisu“, `3` → „disk není založen“, `4` → „slabá baterie“,
  a `JP DEB6h` na `1BB56` posiela **všetko ostatné** na „vadný disk“. Sú to
  presne kódy, ktoré `DEVICES.10` uvádza pri `fdc_ctl_read_track`
  (0 OK, 1 Disk faulty, 2 Write Protected, 3 No disk inserted, 4 Low battery).
- **„disk není naformátován. Chceš jej naformátovat?“ je `fdc_ctl_disk_test`.**
  Rutina na `197FB` (`DEVICE.H`: `FDC_CTL_DISK_TEST`, teda `BC=0900h` cez
  `C142`) vydá **jediný verify v celom firmvéri** — Seek s V, `14h` na
  `1980A` — a číta jeho stav troma spôsobmi: bity 3 a 4 (`AND 18h` na
  `19821`) znamenajú nečitateľnú stopu a stanú sa bitom 2, ktorý diskové
  funkcie na `149E7` prečítajú a položia tú otázku; bit 7 znamená, že radič
  príkaz vôbec nedokončil, a stane sa bitom 0, teda „no disk“.
- **„v jednotce není disk“ je `fdc_ctl_disk_in`** (`19828`): Seek a potom
  polling INDEX na porte `98h` s časovým limitom `5208h`. Túto cestu model
  mal správne už predtým.
- **Bit 7 je časový limit, nie stav radiča.** `EA00` (`19A00`) vydá príkaz
  a čaká 2000 pokusov na uvoľnenie BUSY (`19A16`); keď nepríde, vráti `80h`
  (`19A52`). Inak stav maskuje `5Dh`, takže bity 1 a 7 z radiča neprejdú —
  sú vyhradené pre batériu a pre tento časový limit.

**Čo bolo zlé v modeli.** Dve nezávislé veci, každá stačila sama:

1. `TypeOneStatus()` nevidel príkaz, takže vracal ten istý stav po Restore,
   Seeku aj po Seeku s verify. Verify teda vždy uspel a `fdc_ctl_disk_test`
   vrátil „všetko v poriadku“ pre prázdnu mechaniku aj pre nenaformátovanú
   disketu. Teraz dostane príkaz a na verify sa pýta média: naformátovaná
   stopa odpovie, nenaformátovaná dá **Seek Error**, prázdna mechanika
   **zostane BUSY** — bez dier v médiu nemá radič čo počítať, takže príkaz
   nedokončí a firmvér ho vytimeoutuje. `fdc_verify` (`100b`) je meno
   zo `SYSEQU.LIB`.
2. `InterceptBios` vracal pri každom zlyhaní `1`. Teraz vracia `3` bez
   diskety, `2` pri zápise na zamknutú a `1` inak (`DiskFailure`).

**Že to nie je podvrh, je odmerané.** S vypnutým obídením BIOS-u a s radičom,
ktorý bez média zostáva BUSY aj pri Read Sector, dôjde **pôvodný ovládač
v ROM** k „disk není založen“ sám. Obídenie teda hovorí to, čo by povedal
firmvér, len bez tých niekoľkých tisíc pollingov.

**Prečo napriek tomu Read Sector bez média RNF vracia ďalej.** Čakanie na
BUSY po Read Sector je na `19EF3` a **nemá časový limit** — je to `JR NZ` na
seba. Skutočný stroj sa tam nedostane (firmvér sa najprv pýta), ale cesta,
ktorá by sa tam dostala, by emulátor zavesila natvrdo. Nepresný stav, z
ktorého sa firmvér spamätá, je lacnejší než zaseknutý stroj. Rozdiel, ktorý
používateľ počuje, robí `DiskFailure`. **Verify je iné** a BUSY tam zostáva:
vydáva sa jediným miestom, a to cez `EA00`, ktorý limit má.

**Odsek vyššie už neplatí (3. 10. 2026, 6.54 krok 4a).** Read Sector aj
Write Sector bez média teraz zostávajú BUSY ako na 1772. S vypnutou skratkou
BIOS-u ide každé čítanie cez ovládač z ROM a RNF z neho robilo „vadný disk“
na všetkých piatich prázdnych mechanikách režimu `hlaseni`; s BUSY ich
`EA00` vytimeoutuje a firmvér povie „disk není založen“ sám. Čakanie na
`19EF3` patrí overovaciemu čítaniu formátovania, ku ktorému sa prázdna
mechanika nedostane — formátovanie ju odmietne skôr. Vysunutie diskety
uprostred formátovania by hosťa nechalo čakať, ako na hardvéri; okno aj
reset idú ďalej. `DiskFailure` ostáva pre cestu so skratkou.

**Čo drží zásah.** Nový režim `hlaseni` v `integration_test`: tri prípady,
každý s vlastným bootom, a v každom sa okrem očakávanej vety kontroluje aj to,
že **nezaznelo „vadný disk“**. Odskúšané mutáciou — vypnutie verify zhodí dva
prípady, vrátenie kódu `3` na `1` zhodí tretí, takže obe opravy sú kryté
každá zvlášť. Sonda dostala tokeny `nova` a `vysun`; bez nich sa tie dve
médiá nedali vyrobiť.

**Čo zostáva otvorené.** `F8` (adresár) na nenaformátovanej diskete povie
„vadný disk“ ďalej, a je to zrejme správne: tá cesta sa nepýta
`fdc_ctl_disk_test`, ide rovno na BIOS, a nenaformátovaná stopa je z pohľadu
čítania nečitateľná stopa. Neoverené na skutočnom stroji — ak si to majiteľ
pamätá inak, je to prvé miesto, kam sa pozrieť. Neoverené je aj to, čo model
robí pri **zápise** na prázdnu mechaniku: `DiskFailure` vráti `3`, ale
kadiaľ tam firmvér ide a či to počuť, zmerané nie je.

#### Odmerané na skutočnom stroji 7. 9. 2026

Majiteľ s kamarátom prešli oba stavy média naprieč vstupnými bodmi. Toto
je odpoveď, proti ktorej sa model porovnáva — **odsek vyššie tým prestal
byť otvorený v prvej polovici**: `F8` na nenaformátovanej diskete naozaj
povie „vadný disk“ aj na kremíku, takže model je verný. Druhá polovica
(zápis na prázdnu mechaniku) otvorená zostáva, ale už proti známej
odpovedi, nie naslepo.

**Prázdna mechanika:**

- adresár disku (`F8`) — „disk není založen“
- diskové funkcie — „v jednotce není disk“
- textový procesor, čítanie — „disk není založen, žádný soubor nebyl načten“
- textový procesor, ukladanie — „disk není založen“ + „nebyl uložen“
- BASIC, načítanie — „disk není založen, chyba 21“
- BASIC, ukladanie — „disk není založen, chyba 21“
- formátovanie — najprv „mám formátovat disk ano nebo ne?“ a **až po
  odpovedi** „v jednotce není disk“

**Nenaformátovaná disketa** (skúšané DOSovou disketou; pre stroj je to to
isté, lebo formát nepozná):

- adresár disku (`F8`) — „vadný disk“
- diskové funkcie — otázka, či ju má naformátovať

Tri veci z toho, ktoré sa dajú ľahko urobiť zle a v modeli sa neoveria
samy: jeden stav média hovorí **rôzne vety podľa vstupného bodu**
(prázdna mechanika je raz „disk není založen“ a raz „v jednotce není
disk“); **formátovanie sa pýta skôr, než sa pozrie**, takže poradie je
otázka a až potom zistenie; a nenaformátovaná disketa má tiež dve rôzne
odpovede podľa toho, odkiaľ sa na ňu siahne.

**Neisté zostáva zamknutá disketa** — či „disk je chráněn proti zápisu“
znie rovnako zo všetkých vstupných bodov, alebo sa tiež líši. Majiteľ si
tým nie je istý (7. 9. 2026), takže sa to nesmie predpokladať.

#### Porovnané s modelom 17. 9. 2026 (ea4-2ll)

Model sedí so všetkými deviatimi riadkami tabuľky vyššie, vrátane poradia
pri formátovaní. Odmerané sondou a pribité režimom `hlaseni`, ktorý sa
rozšíril z troch prípadov na deväť. Nový režim nepribudol, testov je
naďalej trinásť. Tým je uzavretá aj **druhá polovica otvoreného odseku
vyššie**: zápis na prázdnu mechaniku z textového procesora aj z BASIC-u
povie „disk není založen“, ako na kremíku.

- **Ako sa na to siaha.** V textovom procesore otvorí `Shift+F1` výzvu
  „vlož souborový příkaz“, `r` číta a `s` ukladá, za tým meno a Enter.
  Stojí to v nápovede v ROM (`73752`). V BASIC-u `LOAD "X"` a `SAVE "X"`;
  na SAVE netreba program, prázdny dopadne rovnako.
- **Formátovanie sa naozaj pýta skôr, než sa pozrie.** Sonda s `trace`
  ukázala pred odpoveďou nula prístupov na porty radiča `98h`–`9Bh` a po
  `Y` 392. Test počúva 30 M inštrukcií pred odpoveďou a „v jednotce není
  disk“ v nich zaznieť nesmie; po `Y` ho model povie do 2 M.
- **Dve vety znejú inak, než si ich pamätá majiteľ, a ROM dáva za pravdu
  modelu.** Textový procesor pri ukladaní povie „X není uložen“, nie „nebyl
  uložen“: „nebyl“ je v celom dumpe len dvakrát, v „záznam nebyl přijat“
  (`62873`) a „žádný soubor nebyl přečten“ (`75821`), a pri čítaní teda
  zaznie „přečten“, nie „načten“. Test sa drží ROM.
- **Dve mutácie, každá zhodí iné prípady.** BIOS, ktorý na prázdnu
  mechaniku vráti `1` namiesto `3`, zhodí päť prípadov, ktoré idú cez neho
  (`F8`, oba prípady textového procesora aj BASIC-u). Verify, ktorý vždy
  uspeje, zhodí oba prípady diskových funkcií. Formátovanie nezhodí ani
  jedna, lebo prázdnu mechaniku zisťuje cez `fdc_ctl_disk_in`. Že kontrola
  poradia vie zazvoniť, je overené na teste. Model, ktorý sa pozrie pred
  otázkou, vyrobiť nevieme.
- Každá očakávaná veta zaznie do 5 M inštrukcií od klávesu, aj pri
  prázdnej mechanike. Test preto počúva, kým ju nepočuje, a potom ešte
  10 M. Režim tak trvá 21 s namiesto pôvodných 27 s, hoci prípadov je
  trikrát viac.

Otvorená zostáva len zamknutá disketa z predošlého odseku. Model to
zmerať vie (`+wp`), ale bez odpovede zo skutočného stroja nie je s čím
porovnávať. Eviduje to bead `ea4-4gw`.

### 6.31 Vypnutá Eureka zostáva v okne — celá spravená

**Uzavreté 9. 9. 2026, celé znenie v `HANDOFF-archiv.md`.** Vypnutie je
stav, nie koniec: okno zostáva otvorené, vlákno stroja beží ďalej a späť
ho zapne `Stroj` → `Zapnúť Eureku` (`Ctrl+P`) **teplo**, čiže s RAM,
hodinami aj ôsmimi bajtmi budíka, alebo `Reset` (`Ctrl+R`) studeno.
Deliaca čiara je v `EurekaMachine::Reset()` a `PowerOn()`, cesta cez
vlákno v `EmulatorThread` (`kPowerOn`), stav v ponuke a v titulku
v `main_window.cpp`. Drží to `integration_test … power` a odmerať sa dá
sondou tokenmi `vypni`, `zapni` a `studeno`. Hovoria o tom README aj
Pomocník.

V archíve má sekcia nadpis „dialóg preč, studený štart otvorený“ — taká
vznikla a text sa pri sťahovaní neupravuje. Že je studený štart zavretý,
hovoria jej dva vlastné dodatky z toho istého dňa.

Otvorené zostáva len prežitie **procesu**, a to nikdy do 6.31 nepatrilo:
je to 6.15 a epic `ea4-aip`.

**Doplnené 16. 9. 2026 (`ea4-6kz`): položka `Zapnúť Eureku` už
neexistuje, volá sa `Teplý reset` a platí v oboch stavoch.** Kým stroj
bežal, bola zošedená, a zošedenej položke akcelerátor `WM_COMMAND`
nepošle, takže `Ctrl+P` za behu nerobilo nič. Majiteľ ho chcel ako
východisko zo zamrznutia: na stroji to bol akord bod 3 + `F1` + šípka
hore, podržaný asi sekundu. Tie isté ID (`ID_MACHINE_POWERON`, `kPowerOn`)
teraz na bežiacom stroji volajú `PowerOn()` a navyše zahodia rozhovorenú
reč vo zvukovom zariadení (zatvorí a znovu otvorí sa ako pri `Reset`),
lebo z behu, na rozdiel od vypnutia, nie je dohraté. Zmerané sondou:

- `zapni` na bežiacom stroji povie len úvodné tóny `!%t154/50*5!%t230`,
  nie „inicializace eureky“, a skončí v hlavnom menu — z menu, z hodín,
  z editora aj 0,4 s po začatí čítania riadku. Text v editore prežije
  (`kA1 -> Ahoj Svete.`). Slová „A4 reset“ z `DEVICES.10` v tejto ROM nie
  sú; reťazec `reset` v nej chýba.
- **Akord ROM nečíta.** Bod 3 + `F1` + šípka hore držaný 3, 5 aj 10 s
  v menu nič nespraví, v hodinách tiež, v editore sa číta ako obyčajné
  klávesy. Žiadne čítanie `89h`/`8Ah`/`8Ch` naň netestuje a na `0066h` je
  text copyrightu, teda NMI sa nepoužíva. Záver, ktorý je **odvodený, nie
  zmeraný na hardvéri**: reset robil hardvér linkou RESET procesora, čiže
  presne `PowerOn()`.
- Pri tom sa odmerali dve veci o štarte: na `18042` sa firmvér pýta na
  akord **bez bodov, `F1`–`F4` a štyri šípky** (`8Ah=0Fh`, `8Ch=0Fh`)
  a pri ňom zmaže RAM (`1805E`), a **bod držaný počas štartu stroj vypne**
  (`180BB` → `18181`, točí sa na `18187`). Keby sa akord niekedy emuloval,
  reset musí prísť až po pustení klávesov.

### 6.32 Vypnutá Eureka sa budí sama — spravené

**11. 9. 2026, bead `ea4-b41`.** Kým beží emulátor, vypnutá Eureka sa zobudí na budík a diár
presne tak, ako to robil stroj. Majiteľ to odskúšal ručne na budíku aj na
diári.

#### Prečo je to model hardvéru, nie pohodlie

- `GLOSSARY.TXT`: „Turning the Eureka off doesn't turn off power to the RAM
  or the Real Time Clock.“
- `HARDWARE.1.txt` o hodinách: „triggers all chimes, alarms and diary
  functions. It is capable of turning the Eureka on at any arbitrary
  time/date.“
- `SYSJUMPS.11`, `.go_to_sleep`: „The Real Time Clock is programmed to wake
  up the Eureka when the next chime/alarm/diary message is due.“
- Prerušovacia linka RTC nejde na procesor, ale na spínač napájania (6.13
  v archíve, `hardware-map.md` pri budíku). Za behu sa budík hľadá
  pollovaním v heartbeate, čo potvrdzuje `PROG-A4.12`.

Emulátor túto polovicu nemal: `Step()` vypnutého stroja vráti `false`, takže
sa nevolalo ani `UpdateRtcEvents()` a hrana budíka vo vypnutom stroji nikdy
nevznikla.

#### Čo sa zmenilo

- `EurekaMachine::WakeOnAlarm()` — keď je stroj vypnutý, `rtc_mask` má
  bit 0 (a od 31. 12. 2026 `rtc_command` bit 4, 6.63), porovná hodiny
  s alarmovými registrami tou istou hranou ako `UpdateRtcEvents()`. Pri zhode zavolá `PowerOn()` a potom nastaví
  `rtc_status` na `81h`, lebo `PowerOn()` ho nuluje.
- Vlákno ho volá v hlavnej slučke raz za prechod, sonda pri každom tokene
  a hlási ho pri `cas:`.
- **`PowerOn()` už nenuluje `rtc_mask` ani `rtc_command`.** Sú v obvode
  hodín na nepretínanom napájaní, rovnako ako `rtcRam_`. Kým ich nuloval,
  budík odkliknutý klávesom zostal natrvalo vypnutý (`rtc_mask` = `00`,
  dátum sa neposunul). Zmerané sondou, majiteľ potvrdil, že po oprave budík
  prežije.
- Hostiteľské tóny napájania pri neodkliknutom budíku nezaznejú ani pri
  zobudení, ani pri uspatí — ohlasuje sa sama Eureka. Tichý režim zruší prvý
  kláves a každý príkaz napájania z ponuky.

#### Čo boot robí, zmerané

Cesta je `180C2`–`180D6` (disassemblované):

```
180C2  LD A,(0040h)   ; rtc_status odložený na 18011
180C5  RRCA
180C6  JR NC,180D2h   ; nie budík -> zapnutie rukou
180C8  CALL CFEBh     ; .service_alarm1
180CB  LD A,(C45Ah)
180CE  OR A
180CF  JP NZ,CFD9h    ; .go_to_sleep
180D2  CALL CFC4h     ; .schedule_alarm
180D5  XOR A
180D6  LD (C45Ah),A
```

Obsluha budíka teda skončí dvoma spôsobmi a rozhoduje značka `C45Ah`:

- **Nikto neodpovie.** Stroj zvoní, budík si sám presunie na ďalší výskyt
  (`den` `0B` → `0C`), značka zostane `FFh` a stroj **zase zaspí**. Zmerané
  sondou (`spin:`) a drží to `integration_test … budik`.
- **Kláves odpovie.** Značka sa vynuluje (`FFh` → `00h`), boot pokračuje na
  `180D2` a stroj **zostane v hlavnom menu**, ako po teplom zapnutí. Neskoršie
  vypnutie je potom obyčajné — akord alebo päť minút nečinnosti. Majiteľ to
  odskúšal na budíku aj na diári.

#### Pasce pri meraní

- Značky `?text` v sonde rozlišujú veľké a malé písmená a prepis je veľkými.
  `?dobr` sa nechytí nikdy, `?DOBR` áno. Kým sa to nevedelo, sonda bežala
  celý rozpočet a výsledky vyzerali ako „kláves budík vypne“; to vypnutie
  urobilo až päťminútové odpočítavadlo.
- `.` sa zastaví na tichu medzi zvoneniami, takže neodkliknutý budík sa ním
  dočkať nedá. Treba `spin:`.
- Vypínací akord funguje len z hlavného menu. Po nastavení budíka treba
  najprv `s01`.
- `Grind()` v integračnom teste zahadzuje zvuk v každom kroku. Rozkmit sa
  musí zbierať počas behu.

#### Otvorené

- **Odbíjanie hodín nie je zmerané** (`ea4-itd`). Ide rovnakými registrami
  a rovnakou cestou bootu, takže by sa malo správať ako neodkliknutý budík,
  ale nikto to neskúšal.
- Hostiteľ uspatý Windows preskočí čas medzi dvoma pollami a hrana sa
  nezachytí. Rovnakú vlastnosť má `UpdateRtcEvents()` za behu, takže to nie
  je nová trhlina; budík potom preplánuje firmvér pri najbližšom zapnutí
  (6.15).

### 6.33 Jadro proti manuálu Z180 — prerušenie po inštrukcii opravené, zvyšok otvorený

Prameň: Zilog **UM005004-0918** (tabuľky 38–47 a 50 čítané priamo v PDF)
a Hitachi **HD64180Z Hardware Manual**, oba mimo repozitára
v `C:\b\z180-docs`. Porovnané 12. 9. 2026.

#### Čo sedí

- **T-stavy všetkých zdokumentovaných inštrukcií** (tabuľky 38–47) sa
  zhodujú s `cyc_00`, `cyc_ddfd`, CB, DDCB aj `cyc_ed` na každom riadku.
  `SRL (HL)` = 3 v tabuľke 39 je preklep; Hitachi má v súhrne 13.
- **IN0, OUT0, TST, MLT:** operácia, príznaky aj horný bajt adresy `00h`.
  `IN`/`OUT (C)` dávajú na horný bajt B, `IN A,(m)` a `OUT (m),A` dávajú A.
- **Prerušenia:** `EI` aj `DI` odložia prijatie o inštrukciu, `RETN` obnoví
  IEF1, `LD A,I` a `LD A,R` dávajú IEF2 do P/V a vnútorné prerušenia idú cez
  I a IL bez ohľadu na IM.

#### Opravené: žiadosť o prerušenie sa rozhodovala pred inštrukciou

`Step` volal `ScheduleInterrupt()` **pred** `z80_step`. Žiadosť zostala
nastavená a jadro ju prijalo na konci inštrukcie, aj keď práve tá inštrukcia
zdroj zakázala. Z180 vzorkuje na **konci** inštrukcie (tabuľka 47,
poznámka 7).

Zmerané dočasným počítadlom v kópii sondy mimo repozitára, `sweep 4000000`:
zo 542 824 prerušení boli **3 falošné**, všetky od časovača 0 za
`OUT0 (TCR),A` na `0027C`. Rutina na `00277` ním časovač 0 zastavuje
a zakazuje jeho prerušenie, takže po zastavení prišla ešte jedna obsluha.

Teraz je `z80_step` rozdelený na `z80_execute` a `z80_process_interrupts`.
`Step` vykoná inštrukciu, posunie čas (`Advance`), rozhodne žiadosť nanovo
ako úroveň, nie západku, a až potom ju dá jadru. Časovač, ktorý dobehol
počas inštrukcie, sa tak prijme na jej konci, nie o inštrukciu neskôr.

Zmerané po oprave:

- To isté počítadlo: 546 081 prerušení, za `0027C` **žiadne**. Situácia, že
  by `0027C` bežala s čakajúcim a povoleným časovačom 0, nenastala ani raz:
  žiadosť sa prijme už na konci `AND EEh` na `0027A`, kde je prerušenie ešte
  povolené, tak ako na Z180.
- Tempo znelky, `seq 20000000 kC6 spin:2000000`: pred opravou 100 994 obehov
  `10E5D` na 37 012 prerušení (2,729), po nej 100 971 na 37 012 (2,728).
  Závery 6.10 platia ďalej.
  **Doplnené 24. 9. 2026:** tieto čísla platia pre stav **pred** čakacími
  stavmi `TMDR0L` (`4b43c76`, 20. 9. 2026, 6.10). Od nich je to **97 850 na
  37 343 (2,620)** a to je súčasné meradlo; zmerané pri `4b43c76^` aj pri
  `4b43c76` (viď dodatok k 6.43).

**Od 22. 9. 2026 to drží test** (`ea4-q6x`, viď 6.42). Dovtedy platilo, že
opravu nedrží nič a že by sa vrátenie chyby nepoznalo — to už neplatí. Platí
však naďalej, že **sledovať `0027C` za behu nestačí**: taký test prešiel aj
s vrátenou chybou, lebo tá kolízia potrebuje, aby časovač dobehol práve počas
`AND EEh`, a pri hraní znelky sa to nestane ani raz.
- Testy 16 zo 16 pred opravou aj po nej.

Test, ktorý by opravu držal, zatiaľ nie je (`ea4-q6x`).

#### Otvorené

V tejto ROM sa neprejaví nič z toho okrem TRAP pri cudzích programoch.

1. **TSTIO dáva na horný bajt adresy B namiesto `00h`** (`ea4-6dx`;
   `exec_opcode_ed`, `0x74`). Manuál to hovorí výslovne. V ROM je TSTIO dvakrát (`185FC`,
   `1E0A2`), vždy na `STAT0`/`STAT1`, kde `ReadPortInner` horný bajt
   nerozlišuje.
   **Opravené 22. 9. 2026, viď 6.40.** Posledná veta odvtedy neplatí z druhej
   strany: `ReadPortInner` horný bajt **rozlišuje** (6.39), takže `STAT0`
   s nenulovým `B` by už nevrátil stav registra, ale `FFh`. Chyba tým prestala
   byť neškodná ešte predtým, než sa opravila.
2. **Príznaky OTIM, OTDM, OTIMR a OTDMR sú neúplné** (`ea4-jp1`). Jadro nastaví len Z
   a N=1. Podľa tabuľky 46 nastavujú OTIM a OTDM aj S, H, P a C, opakovacie
   varianty dávajú S=0, H=0, P/V=1 a C=0, a N je vo všetkých štyroch
   najvyšší bit vyslaného bajtu. ROM má OTIMR šesťkrát a za žiadnym príznaky
   nečíta.
   **Sčasti spravené 22. 9. 2026, viď 6.41:** N aj pevné príznaky OTIMR
   a OTDMR sú doložené a zavedené. Otvorené zostáva **len** S, H, P/V a C pri
   OTIM a OTDM — tabuľka pri nich nehovorí, z čoho sa počítajú, takže to nie
   je práca, ktorá by čakala na čas, ale na prameň.
3. **N pri INI, IND, OUTI, OUTD a ich opakovacích variantoch** má byť
   najvyšší bit dát, jadro dáva 1 (`ea4-jp1`). **Spravené 22. 9. 2026, 6.41.**
4. **SLP sa správa ako HALT** (`ea4-ya6`). Pri IEF1=0 by Z180 povolený zdroj zobudil
   a pokračoval za SLP; jadro by spalo naveky. ROM SLP nemá.
5. **TRAP nie je emulovaný** (`ea4-cyq`). Z180 pri nedefinovanom kóde nastaví TRAP
   (pri treťom bajte aj UFO) v `ITC`, uloží PC a skočí na logickú `0000h`.
   Jadro kód vykoná ako Z80 alebo ho preskočí s hláškou na stderr. Firmvér
   s tým počíta: WBOOT BIOSu na `E6B3h` (fyzická `196B3`, druhá položka
   tabuľky na `1966B`) testuje `ITC`, bit zhodí a povie **„chybný operační
   kód“**.

   Zmerané s TRAP doplneným v kópii jadra a programom `TRAP.COM`, ktorý povie
   „pred“, vykoná `ED 77` a povie „po“ (33 bajtov: `11 15 01 0E 09 CD 05 00
   ED 77 11 1C 01 0E 09 CD 05 00 C3 00 00`, za nimi `pred\r\n$` a `po\r\n$`):

   - Bez TRAP stroj povie „pred po ahoj“. Majiteľ to potvrdil aj ručne.
   - S TRAP povie „pred ahoj“. Cesta `0000h` → `C103h` → `CF25h` je bežný
     koniec programu, `E6B3h` sa nedosiahne a bit TRAP zostane nastavený.
     Ani `RESET.COM` (BDOS 0) spustený potom k `E6B3h` nevedie.
   - `sweep` nevykoná ani jeden nedefinovaný kód, takže sa to týka len
     cudzích programov.

   Rozhodne test na skutočnom stroji (`ea4-r1c`).

   Rozhodnuté 18. 9. 2026: skutočná Eureka povedala **„pred“, potom „ahoj“**
   a vrátila sa do hlavného menu, „po“ nezaznelo a „chybný operační kód“
   tiež nie. HD64180 v Eureke kód `ED 77` teda zachytí a stroj ide tou
   istou cestou ako model v kópii jadra (`0000h` → `C103h` → `CF25h`).
   Dnešný emulátor („pred po ahoj“) sa od stroja líši a TRAP patrí
   doplniť tak, ako bol odskúšaný (`ea4-cyq`). Či na stroji zostane bit
   TRAP v `ITC` nastavený, tento test nerozhodol — počuť sa to nedá.

   Spravené 18. 9. 2026 (`ea4-cyq`): TRAP z kópie je prenesený do jadra bez
   dočasných počítadiel. Jadro ho robí len so zapnutým `z180_traps`, ktorý
   zapína stroj; holé jadro v `zex_test` ho má vypnuté, lebo ZEXDOC skúša
   aj tvary IXH/IXL, ktoré by Z180 zachytil (bod 8). Stroj prenesie TRAP
   a UFO do `ITC` hneď po inštrukcii, zápis do `ITC` TRAP len zhadzuje
   a UFO nemení (HD64180Z Hardware Manual, `ITC`). Sonda s `TRAP.COM`
   (`seq 15000000 kD6 TRAP~ . .`) teraz dáva „pred..ahoj“ ako stroj.
   Drží to režim `trap` v `integration_test`; s vypnutým `z180_traps`
   zlyhá na „pred..po..ahoj“ (overené mutáciou).
6. **CCF a príznak H** (`ea4-aze`). Oba manuály uvádzajú H=0, jadro kopíruje predošlé C
   ako Z80. Bez stroja sa to rozhodnúť nedá; prejaví sa to len pri DAA hneď
   po CCF.

   Už neplatí (30. 12. 2026): skutočná Eureka dáva H=0 ako manuály, stroj
   tiež. Viď 6.64.
7. **Vzorkovanie po `LD A,I` a `LD A,R`** (`ea4-1qi`). Podľa poznámky k tabuľke 41 masky
   R1 a Z po nich prerušenie nevzorkujú, jadro áno. ROM má `LD A,R` dvakrát
   (`0BB1E`, `183E7`), `LD A,I` ani raz.
8. **Bežné inštrukcie Z80 nie sú overené ZEXDOC** (`ea4-z8y`); na disku
   nie je.

   Už neplatí, 17. 9. 2026: overené. ZEXDOC (8 704 B, MD5
   `be3691b6b910d2c2e05e194cd529e45c`, z `anotherlin/z80emu`) leží mimo
   repozitára v `C:\b\z80-tests`. Púšťa ho `bin\zex_test.exe`
   (`tests/zex_test.cpp`) na holom jadre bez stroja: **všetkých 67 skupín
   OK**, „Tests complete“, 5 764 169 610 inštrukcií, 113 s. Prechádzajú
   aj skupiny s IXH/IXL/IYH/IYL, ktoré by Z180 zachytil ako TRAP (bod 5),
   a `<daa,cpl,scf,ccf>` — jadro tam počíta ako Z80, teda H po CCF podľa
   Z80 (bod 6 to nerozhoduje). Obal chybu chytí: s NEG pokazeným v kópii
   jadra (`subb(z, 0, z->a, z->cf)`) vypísal
   `neg ... ERROR **** crc expected:6a3c3bbd found:5330202b` a `FAIL`
   s kódom 1. V `run-tests.bat` nie je, lebo program nie je v repozitári.

   Doplnenie (30. 12. 2026): ZEXDOC porovnáva so Z80, a v štyroch
   inštrukciách sa Z180 v Eureke od neho líši (6.64). Holé jadro ich preto
   počíta ako Z80 ďalej; to, čo robí stroj, drží režim `dc`, nie ZEXDOC.
9. `tools/z180dis.py` nepozná OTIM, OTDM, OTIMR ani OTDMR a vypisuje ich ako
   `db ED,93` (`ea4-6lc`).

### 6.34 Posuvníky hlasitosti a rýchlosti reči — spravené (`ea4-06x`)

Eureka mala dva posuvníky: ľavý menil rýchlosť reči, pravý hlasitosť.
Emulátor držal rýchlosť na pevných `80h` (`kRatePotLevel` v `machine.cpp`,
s poznámkou, že hodnota nie je nikde doložená) a hlasitosť nemal.

Manuál k tomu hovorí málo. `IOPORT.H` (príloha H) pomenúva „speech rate pot
(the left hand slider control)“ na komparátore `vm1` pri `vmsel` v jednotke
a nič viac. Hlasitosť v manuáli nie je vôbec — je to analógový potenciometer
za DAC a firmvér o ňom nevie.

#### Ako firmvér číta posuvník rýchlosti

Odčítané z kódu 14. 9. 2026 a na troch miestach (`004EB`, `001BB`, `00258`)
skontrolované priamo v bajtoch ROM.

- **Binárnym vyhľadávaním nie.** Vyhľadávanie OS na `192B5` sa volá len pre
  kanály 0, 1 a 3 (teplomer, voltmeter, batéria; `19C6D`, `1878B`).
- `004EB` nastaví `vmsel` (`C438h` bit 6, port `B0h`) na začiatku každej
  dávky reči (rutina `04C5`, volaná z `00337`, `004B0`, `0095F`).
- Obsluha prerušenia reči na `1D015` pošle vzorku na DAC a uloží ju do
  `C43Bh`. **Každú ôsmu vzorku** alofónu (`01A5`) aj pauzy (`0243`) porovná
  `001BB`–`001EE` bit `vm1` s touto vzorkou a odhad v `F833h` k nej posunie:
  keď je posuvník nad odhadom a odhad pod vzorkou, odhad sa zdvihne na
  vzorku, a naopak. Pri inicializácii je odhad `80h` (`00290`).
- Z odhadu skladá `01F0` → `0258` reload časovača:
  **`RLDR0L` = výška (`F802h`) − `F833h`/8**, `RLDR0H` = 0 (`00261`).
  Výška je predvolene `38h` = 56 (`C43Eh`), mení ju `!%P` (`03FF9`)
  a intonácia o ±2 (`03407`).
- Vzorkovacia frekvencia reči je teda 307 200 / (RLDR0 + 1) Hz a posuvník ju
  mení **ako rýchlosť pásky: reč je rýchlejšia a zároveň vyššia**. Výšku
  firmvér nekompenzuje. Pauzy (`!%W` aj medzi slovami) sa počítajú vo
  vzorkách, takže sa skracujú s rečou.
- Firmvér rozlišuje **32 polôh**. Pri výške 56 je to teoreticky 5 389 až
  11 815 Hz.
- Odhad nadobúda len hodnoty vzoriek, ktoré naozaj zazneli, takže krajné
  polohy obmedzuje rozkmit reči: pri `FFh` sa zastavil na `E0h`–`E7h`
  (`RLDR0` = `1Ch`), nie na `19h`. Na hardvéri je to tak isto.
- **Kliky** cez `.spchar` (`04010` → `03B03`) majú polovičnú váhu:
  `RLDR0` = výška/2 − `F833h`/16. **Tóny `!%T`** (`005DD`–`00676`),
  **melódie** (`0FB12`, `RLDR0` = `1Ah`) ani `19136` (`RLDR0` = `28h`) na
  posuvníku nezávisia.

Polarita komparátora (nastavený bit = DAC nad vstupom) sedí s binárnym
vyhľadávaním OS (`192BC`, `SUB D`) aj s meraním nižšie; na hardvéri
overená nie je.

#### Zmerané v emulátore

Veta „hlavní menu“ (F10), vždy 9 416 vzoriek na DAC, pred zavedením
posuvníka, podľa pevnej úrovne:

- `00h`: `RLDR0` = `38h`, 5 390 Hz, 1 747 ms
- `40h`: `RLDR0` = `31h`, 6 145 Hz, 1 532 ms
- `80h`: `RLDR0` = `28h`, 7 480 Hz, 1 259 ms
- `C0h`: `RLDR0` = `21h`, 9 036 Hz, 1 042 ms
- `FFh`: `RLDR0` = `1Ch`, 10 594 Hz, 889 ms

Po zavedení tokenom sondy: poloha 0 dáva zápisy `RLDR0L` `2Fh`–`33h`,
poloha 31 `1Ch`. Hlasitosť 0 dala 48 000 vzoriek s rozkmitom 0 až 0.

#### Dve vedľajšie zistenia

- **`80h` je presne úroveň ticha.** Pri rovnosti firmvér volá `01F0`
  a reštartuje časovač 0 každú ôsmu vzorku pauzy: 114 zápisov `RLDR0` na
  jednu vetu, pri iných úrovniach jeden. Odtiaľ je pravdepodobne väčšina
  z 13 041 prepisov v sekcii 3 — dohad, znova sa to nemeralo.
- **Úvodná veta môže byť pomalá.** `C43Bh` je po štarte `00h`, kým DAC už
  stojí inde, takže pri polohe pod `C0h` odhad spadne na `00h` (`RLDR0` =
  `38h`, `00264`). Je to správanie firmvéru, emulátor ho neopravuje.

#### Čo sa spravilo

- **`src/sliders.h`** je jediné miesto s rozsahmi. Rýchlosť má 32 polôh na
  úrovni poloha × 8 + 4, teda v strede kroku firmvéru; predvolená je 16
  (`84h`), ktorá dáva ten istý reload ako doterajších `80h`, ale nesedí na
  úrovni ticha. Hlasitosť má 21 polôh: vrch je doterajší plný výstup
  (špičky okolo 27 900 z 32 767, nad tým by sa orezávalo), predvolený stred
  je o 10 dB nižšie, nad stredom kroky po 1 dB, pod ním po 2 dB a poloha 0
  je ticho. Stred hlasitosti chcel majiteľ, aby sa dalo ísť oboma smermi.
- **Stroj:** `SetRatePot` (úroveň na stupnici DAC, ide do `ReadInputBuffer`)
  a `SetVolume` (zosilnenie na konci `RenderAudio`). `Reset` ani `PowerOn`
  ich nemenia.
- **Nastavenia:** `rychlost-reci=` a `hlasitost=`. Chýbajúci kľúč je stred,
  slovo sa preskočí, číslo mimo rozsahu sa pritiahne na koniec.
- **Okno:** ponuka `S&troj` (dovtedy `&Stroj`, bila sa so `&Súbor`) s
  položkami Rýchlejšia reč, Pomalšia reč, Hlasnejšie, Tichšie a Nastaviť
  posuvníky; hostiteľské skratky `Ctrl+šípka` vľavo a vpravo pre rýchlosť
  a `Alt+šípka` pre hlasitosť; dialóg `IDD_SLIDERS` s dvoma posuvníkmi
  Windows; každý krok sa hneď uloží. Na konci posuvníka krátky tón 1600 Hz.
- **`Alt` v hostiteľskej tabuľke je pre jednorazovku bezpečný** rovnako ako
  `Ctrl`: samotné stlačenie `Alt` príde do okna ako `WM_SYSKEYDOWN`
  a `HostKeepsKey` nastaví `passOnceUsed_`. Majiteľ vyskúšal, že pustenie
  `Alt` po `Shift+F11` a `Alt+šípke` ponuku neotvorí.
- **Doplnok NVDA 1.1.0** ohlási novú polohu („hlasitosť 12 z 20“, „rýchlosť
  17 z 32“ — rýchlosť od jednotky podľa želania majiteľa). Emulátor
  zverejňuje polohy vo vlastnostiach okna `EurekaA4.SpeechRate`
  a `EurekaA4.Volume`. Doplnok sleduje klávesy cez
  `inputCore.decide_executeGesture`, ktorý NVDA volá pred kontrolou spánku,
  a nie skriptom, lebo skript aplikačného modulu by v dialógoch vzal
  editačným poliam `Ctrl+šípku`. Po klávese sa pozrie o 30, 100 a 250 ms.
  Podrobne v `nvda-addon/README.md`.
- **Sonda:** tokeny `rychlost:N` a `hlasitost:N`. **`settings_test`:**
  13 nových kontrol.

#### Otvorené

1. **Kam siahal skutočný posuvník rýchlosti.** Celý rozsah `00h`–`FFh`
   a „vyššie napätie je rýchlejšie“ je dohad. Majiteľ si nepamätá, či
   najvyššia rýchlosť znela tak ako teraz. Rozhodne to nahrávka jednej vety
   pri oboch krajných polohách: z dĺžky vety sa dopočíta `RLDR0` a z neho
   úroveň. Mení sa len `sliders::RatePotLevel`.
2. **Hlásenie v NVDA** je v čase zápisu overené prekladom a kontrolou
   modulu, nie ešte naživo.
   **Uzavreté 14. 9. 2026:** majiteľ vyskúšal naživo, doplnok funguje, ako
   má.
3. **Test cez ROM** na to, že posuvník dôjde do firmvéru, neexistuje; je to
   overené len sondou.

### 6.35 Ťuknutie na Ctrl zastaví reč aj skladbu — spravené (`ea4-ooy`)

Používateľ NVDA ťukne na Ctrl, aby umlčal reč, a robí to bez rozmýšľania.
Nad oknom stroja NVDA spí, takže gesto bolo mŕtve. Na externej klávesnici
navyše chýba kláves, ktorý by reč zastavil a nič iné neurobil: shift ani
Ctrl nič nedoručia, a preto nič nezastavia (`hardware-map.md`, „Aj externá
klávesnica zastaví reč“). Membrána taký kláves má — shift — a je pripojená
aj vtedy, keď sa píše na externej klávesnici. Ťuknutie na Ctrl ho preto
v oboch režimoch krátko stlačí. Na hosťovi sa nič neberie, samotné Ctrl
na Eureke nerobí nič (zmerané, tá istá tabuľka).

#### Čo sa spravilo

- **Stroj:** `TapShift()` stlačí shift membrány (riadok `8Ch`, bit 6)
  a po `kShiftTapMs` = 40 ms hosťovského času ho sám pustí. Pulz sa ráta
  v cykloch od jedného okamihu, takže ho neskráti ani to, že vlákno púšťa
  hosťa po dávkach. `HoldShift` rozpracované ťuknutie ukončí.
- **Vlákno:** ťuknutie rozpoznáva `applyKey` v oboch režimoch. Ctrl musí ísť
  dole bez Shiftu a Altu, medzitým nesmie prísť žiadna iná udalosť klávesu
  a pustenie musí prísť do 350 ms (`kCtrlTapMs`). Pulz sa pošle až po
  preklade pustenia, lebo braillovský režim pri každej udalosti zosúlaďuje
  shift so skutočne drženým. V režime externej klávesnice každá iná udalosť
  klávesu pulz skráti, aby kláves napísaný hneď po ťuknutí nevyšiel
  s membránovým shiftom vedľa seba.
- **Vo vlákne, nie v okne, ako navrhoval bead.** Vlákno dostane presne tie
  klávesy, ktoré idú Eureke. Po `Shift+F11` a pri nachystanej jednorazovke
  okno Ctrl nepošle a hostiteľské skratky zje akcelerátorová tabuľka, takže
  podmienka `!released_ && !passOnce_` platí sama a netreba nový príkaz.
  AltGr je ľavý Ctrl s pravým Altom a Alt, ktorý príde medzi ne, ťuknutie
  zruší. Uvoľnenie klávesnice ide cez `kFocusLost`, ktorý ho zruší tiež.
- Hostiteľský tón nie je žiadny, spätná väzba je zastavená reč. Keď nič
  nehrá, ťuknutie nerobí nič, tak ako shift na stroji.

#### Zmerané 15. 9. 2026

- **Prehrávač melódií** číta `8Ch` na `10F13` každých 13,7 až 20,0 ms
  hosťovského času, typicky 13,8 ms (352 čítaní počas celej znelky). Tieň
  `B0F5h` nastaví pri štarte (`10ECC`–`10ECF`) a obnoví pri každom čítaní
  (`10F19`–`10F1B`), takže zastaví len **nový** bit — shift držaný od
  začiatku znelku nezastaví. Riadok `89h` na `10F1C` zastaví akýkoľvek bit.
- Pulz 20, 50, 80, 120, 200 aj 300 ms, každý v desiatich časoch medzi 1,0
  a 1,6 s po F7, zastavil znelku 10 z 10 (RMS 0); bez pulzu hrala (RMS
  5 252). Zvolených 40 ms sú dve čítania prehrávača a zároveň tri takty
  heartbeatu, rovnako ako `kMinPressMs`. Vzorková slučka reči číta riadky
  rýchlosťou DAC, tá pulz nemôže minúť.
  *Od 26. 10. 2026 neplatí „rovnako ako `kMinPressMs`“:* to je teraz
  55 ms, štyri takty, lebo skenovanie klávesnice berie stav až po nich
  (`ea4-rwq`, HANDOFF 6.57). `kShiftTapMs` zostáva 40 ms — prehrávač
  a slučka reči porovnávajú riadky s tieňom samy, bez toho počítania.

#### Testy

- `kbd`, `CheckShiftTap`: ťuknutie zastaví vetu „kde som“ spustenú
  z membrány aj scancodom `44h` z externej klávesnice, a pol sekundy po ňom
  holý medzerník nevyjde ako Escape. Holý medzerník tam necháva `C638h` na
  `00h`, preto sa kontrola pýta len na `1Bh`. Overené mutáciou: pulz dlhý
  2 s ju zhodí.
- `hudba`: tretí beh s ťuknutím namiesto medzerníka.
- Druhá mutácia, pulz 0 ms, zhodí všetky tri: reč z membrány (786 910
  krokov s ťuknutím aj bez neho), reč z externej klávesnice (787 715) aj
  znelku (RMS 5 252). Tým je doložené aj to, že F10 zo scancodu `44h` reč
  naozaj spustí, takže kontrola externej klávesnice nie je prázdna.

#### Otvorené

- **Rozpoznanie ťuknutia test nekryje.** `applyKey` beží vo vlákne, ktoré
  testy nepoháňajú; ručné overenie v oboch režimoch je na majiteľovi.
  **Overené naživo 15. 9. 2026:** majiteľ ťuknutie vyskúšal v oboch
  režimoch a funguje.
  Reaguje subjektívne „lenivejšie“ ako shift, a to je očakávané: shift
  zastaví reč pri stlačení, ťuknutie až pri pustení Ctrl, lebo dovtedy sa
  nevie, či nejde o Ctrl s ďalším klávesom. Oneskorenie je teda dĺžka
  stlačenia, nie hranica 350 ms.

### 6.36 Externé porty sa dekódujú po blokoch — DAC aj na 8Ch

Spätná väzba od používateľov 16. 9. 2026: demo EUŠOU (HEMRNA Software,
1994, disketa `C:\b\diskety\eusou`) v emulátore nehrá a `OUT` z BASICu
„nereaguje“. Autor správy to pripisoval chýbajúcemu „podtaktovaniu“
procesora. Tá príčina to nie je, emulátor počíta čas po taktoch Z180 (6.10).

#### Príčina

`AUTOEXEC.COM` z dema posiela vzorky na **port `8Ch`**: slučka načíta bajt,
pripočíta `80h`, zapíše ho cez `OUT (8Ch),A` a počká cez `DJNZ`. Tá istá
adresa slúži aj na nastavenie pokojovej úrovne (`OR 8`, `OUT (8Ch),A`).
`IOPORT.LIB` delí priestor `80h`–`BFh` na bloky po ôsmich adresách
(„88-8F Digital to analog converter“) a `hardware-map.md` to tvrdila od
začiatku. `WritePort` však poznal len presnú adresu `88h`, takže zápis na
`8Ch` ticho zahodil. ROM používa vždy len prvú adresu bloku, preto sa to
dovtedy neprejavilo.

#### Čo sa zmenilo

- `hw::DecodedPort(port, write)` v `src/eureka_io.h` vráti pre bloky
  s jediným registrom (modemový, napájací a výstupný latch, vstupný buffer
  a vypínač) prvú adresu bloku. Pre `88h`–`8Fh` to robí len pri zápise,
  lebo čítanie vyberá riadky klávesnice jednotlivými bitmi. Hodiny
  (`90h`–`97h`) a radič (`98h`–`9Fh`) sú bez zmeny.
- `ReadPortInner` aj `WritePort` sa naň pýtajú. `io_` teda drží hodnotu
  pod prvou adresou bloku, a preto `debug_io(0x88)` v režime `dc` platí
  ďalej.

#### Test

`dc`, `CheckDacDecodesWholeBlock`: po sekunde ticha dostane každá adresa
`88h`–`8Fh` skok na plný rozsah a skok musí byť počuť. Overené mutáciou:
keď `DecodedPort` pre DAC vráti holý port, zlyhá všetkých sedem aliasov,
`88h` prejde. Stále je 16 riadkov `PASS`.

#### Otvorené

- Demo v sonde ešte **nebežalo**. Pred spustením kontroluje bajt `CFh`
  na logickej `CA00h` („Nepovolená manipulace“), čo je nejaká ochrana
  a nie je jasné, či ju model splní.
  **Overené naživo 16. 9. 2026:** majiteľ demo s opravou spustil a hrá.
  Kontrolu na `CA00h` teda model splní; čo presne ten bajt znamená,
  zostáva nezistené.
  **Neplatí (16. 9. 2026):** model ju sám nesplní. Na čistej kópii
  diskety demo v sonde povie „Nepovolená manipulace“; hralo len po cracku
  `EUSPATH.COM`, ktorý majiteľ v každom behu spúšťa. `CFh` je „O“
  s ôsmym bitom, viď ďalšiu podsekciu.
- Či sa `9Ch`–`9Fh` zrkadlí na `98h`–`9Bh` (WD177x má dve adresné
  linky), manuál nehovorí. Nechané bez zmeny.
- Príkaz `OUT` z BASICu: nevedno, na ktorý port ho autor správy skúšal.
- Druhá časť tej istej správy („zápis ôsmeho bitu kvôli ochranám“) sa
  pravdepodobne týka atribútov CP/M v ôsmom bite mena. `Trim`
  v `virtual_disk.cpp` ich pri zápise do priečinka zahadzuje. Zatiaľ
  neodmerané.
  **Odmerané 16. 9. 2026**, viď ďalšiu podsekciu (`ea4-iwb`).

#### Ochrana v mene súboru — EUŠOU a Sokoban (`ea4-iwb`)

Obe hry HEMRNA Software chránia disketu menom súboru v adresári, nie
obsahom. Cracky `EUSPATH.COM` a `SOKPATH.COM`
(`C:\b\diskety\cracks`, Turbo Pascal) meno len prepíšu. Ich účinok
vydrží do konca behu emulátora, lebo pri ďalšom načítaní priečinka sa
meno zostaví znovu z mena súboru na hostiteľovi.

Doložené disassemblom:

- `AUTOEXEC.COM` dema na `0320h`: `LD A,(CA00h)`, `CP CFh`, pri nezhode
  „Nepovolená manipulace“ a `JP 0000h`. `CFh` je „O“ (`4Fh`) s ôsmym
  bitom, teda druhý znak prípony `COM` s atribútom t2 (v CP/M SYS). Že
  `CA00h` je bajt t2 v kópii mena spúšťaného programu, je odhad podľa
  hodnoty; miesto v ROM, ktoré ho tam zapisuje, nie je vystopované.
- `EUSPATH.COM` na `21F3h` pripraví meno `41 55 54 4F 45 58 45 43 2E 43
  CF 4D` a súbor `AUTOEXEC.COM` naň premenuje.
- `SOKPATH.COM` na `21A9h` pripraví meno `37 E8 45 4D 52 4E 41 2E D5`
  („7“, malé „h“ s ôsmym bitom, „EMRNA“, „U“ s ôsmym bitom) a súbor
  vytvorí. Sokoban si to isté meno skladá za behu na `2100h` a otvára ho
  cez BDOS 15 z `1450h`; zo súboru nečíta nič (má 0 bajtov).

Odmerané v sonde s dočasným tokenom, ktorý po vložení diskety prepíše
bajty mena v adresári obrazu (každý beh na čerstvej kópii diskety):

- EUŠOU, bez úpravy: „Nepovolená manipulace“. S t2 = `CFh` v mene
  `AUTOEXEC.COM`: „Firma HEMRNA Software uvádí fantastické demo“, demo
  dohralo až po záverečnú melódiu, reproduktor dostal vzorky s rozkmitom
  −28 755 až 30 151. Ôsmy bit je celá ochrana dema.
- Sokoban, bez úpravy (meno `7HEMRNA.U`, ako ho dnes zostaví import):
  „Pozor, toto není originální disk“. Varianty mena:
  `37 E8 … D5` (presne ako crack) prijal, `37 C8 … D5` (veľké „H“
  s bitmi) odmietol, `37 68 … 55` (malé „h“ bez bitov) prijal.
- Z toho: **ROM pri hľadaní súboru rozlišuje veľké a malé písmená
  a ôsmy bit ignoruje.** Sokoban teda chráni malé písmeno, nie atribút.

Kde to emulátor stráca, dve nezávislé miesta:

- `Trim` v `src/virtual_disk.cpp` maskuje `7Fh`, takže meno zapísané do
  priečinka atribúty nemá (EUŠOU).
- `NamePart` v `src/cpm_disk.cpp` pri načítaní priečinka prevedie
  písmená na veľké (Sokoban). To zrušiť nejde: bežné súbory z Windows
  majú malé písmená a na diskete musia byť veľkými.

Otvorené — návrh riešenia, ešte nezačaté: postranný súbor `.disk`
v priečinku diskety s presnými jedenástimi bajtmi mena pre súbory,
ktorých meno sa do mena na hostiteľovi nezmestí (ôsmy bit alebo malé
písmeno). Vznikne len vtedy, keď taký súbor existuje. Celý 8 KB adresár
sa neukladá, lebo čísla blokov sa pri každom načítaní rátajú nanovo
a súbory v priečinku sa medzi behmi menia. Najcitlivejšie miesto je
kľúč `imported_` (dnes meno bez ôsmych bitov), na ktorom visí presun
zmazaných súborov do `.eureka-trash`. Sokoban z dnešného priečinka
(`7hEMRNA.U` sa načíta ako `7HEMRNA.U`) to samo neopraví, kým raz
neprejde crackom a disketa sa neuloží.
**Už neplatí „nezačaté“ (16. 9. 2026)** — urobené, viď nasledujúcu časť.
Súbor sa podľa rozhodnutia majiteľa volá `.eureka`, nie `.eureka-mena`.

#### Súbor `.eureka` — presné mená v priečinku diskety

- `src/virtual_disk.cpp`: riadok `meno súboru v priečinku`, tabulátor,
  22 šestnástkových znakov (bajty 1–11 položky adresára), UTF-8, LF.
  Zapisuje ho `ExportImage` (pri `Flush` aj `SaveAs`) pre každý súbor,
  ktorého meno má ôsmy bit alebo malé písmeno, **ešte pred skratkou pre
  nezmenený obsah** — EUSPATH mení len atribút. Zapisuje sa cez
  `.eureka-novy` a premenovanie, prepisuje sa len pri zmene a zmaže sa,
  keď ho netreba. Bajty sa berú z položky s najnižším extentom.
- `BuildImage` riadok použije podľa mena súboru v priečinku, len ak jeho
  meno ešte nedrží iný súbor; inak súbor dostane obyčajné meno. Riadok,
  ktorý sa nedá prečítať, sa preskočí; nečitateľný `.eureka` je chyba
  pripojenia. `ScanFolder` preskakuje všetko, čo začína `.eureka`.
- Kľúč `imported_` sa nezmenil: `DirectoryName` už predtým malé písmená
  zachovávala a ôsmy bit zahadzovala, čo je presne porovnanie ROM.
- Nová tichá chyba, ktorú to odkrylo: dve mená líšiace sa len veľkosťou
  písmen (po SOKPATH `7HEMRNA.U` a `7hEMRNA.U`) sa predtým zapísali do
  jedného súboru vo Windows. Teraz nový súbor dostane voľné meno s `~N`
  (`FreeLeaf`); rezervované sú vopred mená všetkých súborov, ktoré
  priečinok mal.
- Test: `ExactNamesSurviveTheFolder` a `ExactNamesFileIsForgiving`
  v `disk_test`. Overené mutáciou: bez zápisu riadku padne šesť kontrol,
  bez `FreeLeaf` päť. Stále 16 riadkov `PASS`.
- Naživo v sonde, na kópiách diskiet: EUŠOU → EUSPATH → uloženie → nový
  štart emulátora bez cracku → „Firma HEMRNA Software uvádí fantastické
  demo“; tá istá kópia bez `.eureka` → „Nepovolená manipulace“. Sokoban
  pred crackom „Pozor, toto není originální disk“, po SOKPATH, uložení a
  novom štarte „Logická hra Sokoban“; v priečinku pribudol `7hEMRNA~1.U`
  a `.eureka` s `37E8454D524E4120D52020`. Rovnaký výsledok vznikol aj
  v `C:\b\diskety` behom v okne.
- Pasca v sonde, na ktorú sa pri tom narazilo: token `mount:` disketu pred
  výmenou **neuloží** (`MountDisk` bez `FlushDisk`), hoci CLAUDE.md hovorí
  opak; ukladajú `folder`, `ram` a `slot1`/`slot2`. Meranie uloženia preto
  išlo cez `folder`. Stratu pred touto zmenou teda dokladá kód (`Trim`,
  `NamePart`), nie beh so zápisom.

### 6.37 Stopky si pamätajú čas štartu, nie uplynulý čas

Otázka majiteľa 18. 9. 2026: stopky spustené v emulátore bežia ďalej aj po
jeho zatvorení a novom spustení (každú sekundu „píp“). Ako to firmvér drží?
Manuál hovorí len toľko, že stopky merajú cez RTC (`HARDWARE.1`, riadok 68;
`SERVICE.3`, riadok 61). Premennú ani volanie pre ne neuvádza.

Ovládanie podľa majiteľa: F2 z hlavného menu, ďalšie F2 štart, ďalšie
zastaví a povie čas a „stop“, ďalšie „vynulováno“. F3 povie medzičas,
pri stojacich stopkách „0 vteřin“.

#### Zmerané

Stav je päť bajtov na `7C44E`–`7C452` (logicky `C44E`–`C452`), v bloku
trvalých dát `C43Ch`–`C508h`. Význam bajtov, adresy zápisov a pravidlo
o dátume sú v `hardware-map.md`, sekcia Stopky. Pri štarte sa ukladá
**absolútny čas z RTC bez dátumu**, pri hlásení sa odčíta.

Teplé vypnutie so štartom stopiek, Escape do menu, `vypni`, posunom
hodín, `zapni`, F2, F3, F2, F2 (stav zostal `FEh`):

- `cas:+2h`: „2 HODINY0 VTERIN27 SETIN.“, potom „STOP.“ a „VYNULOVANO.“.
  Čas vo vypnutom stroji sa **započíta**, rovnako ako na skutočnom stroji,
  kde RTC beží z batérie.
- `cas:+5h` cez polnoc (20:47 → 01:47): „5 HODIN0 VTERIN35 SETIN.“.
- `cas:+1d`: „0 VTERIN35 SETIN.“. Celý deň sa stratil. Je to vlastnosť
  firmvéru, emulátor ju nemá čo opravovať.

Príkazy sondy (F2 = `s3C`, F3 = `s3D`, Escape = `s01`):

```
diag_probe ROM DISK seq 15000000 . . s3C . . . s3C . . s01 . . vypni cas:+2h zapni . s3C . . . . s3D . . . . s3C . . . . s3C . . . .
```

Adresy sa hľadali dočasnými tokenmi sondy (snímka a rozdiel RAM, výpis
bajtov, sledovanie zápisov do rozsahu, záznam čítaní RTC). Tie sú len
v kópii mimo repozitára, `C:\b\eureka-a4-scratch\stopky\`.

#### Otvorené

- V prepise reči prišlo hlásenie času aj „STOP.“ o jedno F2 neskôr, než
  by zodpovedalo opisu majiteľa, a zápis nameraného času do RAM sa ukázal
  tiež až pri ďalšom F2. Či reč len mešká za klávesom, alebo kláves čaká
  vo fronte, nie je overené. Na emulátore v okne si to majiteľ nevšimol.
  Vstup do hodín to nie je: prvé F2 po zapnutí povie čas dňa („23 HODINY.“,
  „1 MINUTA.“), F3 medzičas, ďalšie F2 „2 HODINY0 VTERIN34 SETINY.“ a potom
  štyri čakania `.` ticho. „STOP.“ a hneď za ním „VYNULOVANO.“ prišli až po
  ďalšom F2. Zopakované 18. 9. 2026 s rovnakým výsledkom.
  **Uzavreté 18. 9. 2026:** v okne firmvér povie čas aj „stop“ pri tom
  istom F2, potvrdil majiteľ. Posun je len časovanie sondy a na stav
  stopiek ani na adresy vplyv nemá.

### 6.38 Praskanie pri hudbe — DAC sa čítal v okamihu, nie cez interval (`ea4-wr1`)

Majiteľ ohlásil 22. 9. 2026 praskanie pri prehrávaní melódií. Meralo sa na
`BACH.MEL` (896 B, mimo repozitára v `C:\b\xx`), načítanej do hudobného
editora z diskety a prehranej na mieste.

Cesta k nej je v sonde jeden riadok a stojí za to si ju zapísať, lebo ju
nikto neuhádne: `kC6` (F7, hudobný editor), `kD4` (Shift+F5, „nahrání
skladby z disku“), `bach~`, `kC2` (F3, prehrať). Firmvér odpovie „nahrávám
skladbu z disku“ a „oukej“.

#### Čo sa ukázalo nepravdivé

Prvá hypotéza bola podtečenie zvukovej fronty — vlákno emulátora spí 2 ms
na normálnej priorite, kým cieľ je 22 ms, a jedno oneskorenie plánovača by
stačilo. **Zmerané a nepravda.** Počas hudby: fronta najnižšie 16,4–16,9 ms,
nikdy pod 3 ms, najdlhší krok slučky 3,2–3,7 ms, zahodených blokov nula.
To, čo emulátor odovzdáva zvukovke, bolo porovnané so sondou a nemá oproti
nej žiadne diskontinuity navyše (`|diff|` p999 k rozkmitu 0,189 naživo proti
0,156–0,179 zo sondy). Real-time cesta je čistá a nič sa v nej neopravovalo.

Pozor na pascu v tom meraní: bežali v ňom chvíľu **dva emulátory naraz** a
písali do toho istého záznamu, takže prvé čísla ukazovali šestnásťnásobok
reálneho času. Kto to opakuje, nech si najprv overí, že proces je jeden.

#### Príčina

`RenderAudio` bral hodnotu DAC **v okamihu** výstupnej vzorky. Pri melódii
DAC kročí každých 540 cyklov (`RLDR0` = 26, 6.10), čo je pri 48 kHz **4,22
výstupnej vzorky** — nie celé číslo. Bodovým čítaním vyšiel jeden schod
štyri vzorky široký a ďalší päť, takže hrana schodu kmitala až o celú
vzorkovaciu periódu. Ten jitter nie je v stroji, je v spôsobe, akým sa
stroj odčítava, a prejaví sa ako šum položený pod signál — teda najhlasnejší
tam, kde je signál najhlasnejší. Preto sa počul ako praskanie hudby a nie
ako sykot.

Zmerané na syntetickom tóne 440 Hz cez ten istý 11 378 Hz hold, šum
v pásme 100 Hz – 8 kHz mimo harmonických:

| čítanie DAC | odstup šumu |
|---|---|
| bodové (pôvodné) | **43,3 dB** |
| integrované cez interval vzorky | **63,5 dB** |

Reč to trápilo menej iba náhodou: pri 7,5 kHz takte DAC je schod 6,4 vzorky,
takže tá istá chyba je menšia časť jedného kroku.

#### Oprava

Výstupná vzorka je úroveň DAC vážená počtom cyklov, počas ktorých na
výstupe naozaj bola (`audioAcc_`). **Nie je to aproximácia integrálu, je to
integrál**: medzi zápismi je signál konštantný, takže váženie cyklami
rekonštruuje presne tú vzorku, akú by hardvér podal ideálnemu 48 kHz
rekordéru. Stojí to jedno násobenie na inštrukciu.

Na skladbe, úsek 10.–20. sekunda: `|diff|` p99 klesol z 2816 na 2464, p999
z 4541 na 3953, teda o 13 % menej strmých prechodov pri rovnakom rozkmite.
Majiteľ aj druhý posluchač potvrdili, že je to **oveľa čistejšie**.

#### Čo sa pritom vylúčilo

Nové tokeny sondy (`wav:SUBOR`, `dac:N`) dali tri odpovede, ktoré by sa inak
hádali:

- **Prerušenie PRT0 sa nikdy nestratí.** 360 080 zápisov DAC a rozostup
  medzi nimi je vždy presne 540 cyklov, ani raz dvojnásobok. Pozor: merať sa
  musia **zápisy, nie zmeny hodnoty** — generátor tónov podá vzorku pri
  každom prerušení aj keď sa hodnota nepohla, takže sledovanie zmien ukáže
  falošné medzery (najprv ich takto ukázalo 15 311).
- **Bajt DAC nepretečie.** Najväčší skok hodnoty je 78; wrap by bol okolo
  250. Firmvér sčítava štyri hlasy po −32..+31, čo sa do bajtu práve vojde.
- **Rekonštrukčný filter sa počas hudby neprepína.** `filtersel` (`B0h`
  bit 4) hýbe len rečový modul (`0174h`/`0187h`); počas melódie stojí
  `B0h` na `6Ch`, teda na **otvorenom** filtre. Prepnutie by skokom zmenilo
  `b0` z 0,48 na 0,81 a lupnutie by z toho bolo, ale nedeje sa.

#### Test

`integration_test ROM DISK zvuk` (`CheckDacReconstruction`). Nepúšťa
firmvér vôbec: podá DAC 440 Hz sínus cez `debug_feed_dac` v takte melódie
a Goertzelom zmeria odstup šumu mimo harmonických. Prah je 55 dB, teda
desať decibelov rezervy na obe strany. **Overené mutáciou:** vrátenie
bodového vzorkovania dá 43,42 dB a test padne — pričom režim `hudba`
prejde aj tak, takže je to jediné, čo túto vlastnosť drží.
`ALL_MODES` má odvtedy pätnásť režimov a `run-tests.bat` dáva **osemnásť**
riadkov `PASS`, bez manuálu šestnásť.

#### Otvorené

Zostalo „sem tam malé lupnutie“ na hlasitých miestach, ktoré obaja
posluchači počujú aj po oprave. Zmerané o ňom je zatiaľ len to, čo je
vyššie — teda že to **nie je** vynechané prerušenie, pretečenie bajtu ani
prepnutý filter. Najpravdepodobnejšie sú to vrcholy pílového priebehu:
skok DAC o 78 je 30 % plného rozsahu naraz a hardvér ho urobí tiež.
Rozhodnúť to môže nahrávka skutočného stroja, nie ďalšia úvaha.

Druhá vec, ktorá je tesná a nie je dokázaná ako príčina: pri plnej
hlasitosti dosahuje `BACH.MEL` **30 073 z 32 767**, teda 0,76 dB pod
orezaním v `std::clamp`. Táto skladba neoreže ani raz, ale hlasnejšia
melódia by narazila a znelo by to presne ako praskanie. Majiteľ má
posuvník prakticky na maxime (rozkmit jeho živého behu sedí s rozkmitom
sondy pri zisku 1,0).

### 6.39 Vstavaný BASIC adresuje porty šestnásťbitovo — `OUT 50,240` je pravda (`ea4-dfd`, `ea4-vii`)

Kolujúce tvrdenie hovorí, že `OUT 50,240` v BASICu spomalí procesor. Preverené
22. 9. 2026 a **je pravdivé**, len nejde o takt: port 50 desiatkovo je `32h`,
teda `dcntl` (`IOREG.LIB:73`, DMA/WAIT Control Register), a `240` = `F0h`
nastaví jeho bity 7–6 (MWI1, MWI0) na tri čakacie stavy do **každého
pamäťového cyklu**. Kryštál beží ďalej, pribudne čakanie.

Firmvér tam zapisuje `38h` (fyz. `00012`: `3E 38` / `ED 39 32`), teda MWI = 0
a IWI = 3; to druhé dokladá aj `SYSEQU.LIB:19` slovom — `slowio equ true ;for
4 wait states on IO`.

**Prečo to vôbec môže fungovať.** Adresa portu je šestnásťbitová a interné
registre odpovedajú len pri nulovom hornom bajte. Pri `OUT (n),A` ide do
horného bajtu akumulátor, takže s hodnotou 240 by adresa bola `F032h` a
netrafila by nič. Vstavaný BASIC to však robí druhou cestou — obsluha príkazu
`OUT` je na fyz. `0B5C1` (položka 17 v tabuľke skokov na `0A333`, dispečer
`0A2C8`):

```
CD 96 DA    CALL DA96h        ; číslo portu do DE
D5          PUSH DE
CD A6 D2 2C SYNCHR ','
C1          POP BC            ; celé 16-bitové DE do BC
C5          PUSH BC
CD EB E5    CALL E5EBh        ; GETBYT — hodnota do A
C1          POP BC
ED 79       OUT (C),A
```

Že je port naozaj šestnásťbitový a neoreže sa, dokladá GETBYT na `0B5EB`:
`LD A,D / OR A / JP NZ,DAB2h` — na 0–255 sa stráži **hodnota**, nie port.
`INP` je to isté (`0B5B7`: `LD B,D / LD C,E / IN A,(C)`), takže z BASICu sa
interné registre dajú aj čítať. Logická adresa = fyzická + `3000h`; doložené
tým, že `D2A6h` je doslovný MS-BASIC `SYNCHR` a `D2AEh` `CHRGET`.

Overené aj meraním, nezávisle od rozboru: s dočasnou inštrumentáciou, ktorá
horný bajt nezahadzuje, dá `OUT 50,240` v BASICu `port=0032h value=F0h` na PC
tesne za `OUT (C),A`, a `OUT 306,240` dá `port=0132h`. Do BASICu sa v sonde
vchádza scancodom `s40` (F6).

**Čo z toho bolo v emulátore zle, a je spravené.** `WritePort` aj `ReadPort`
brali z portu iba dolný bajt, takže interné registre u nás odpovedali aj na
`0132h`. Teraz o tom rozhodujú `hw::IsInternalRegister` a `hw::IsUndecodedIo`
v `src/eureka_io.h`; nedekódovaný zápis sa zahodí (ale **do trace sa zapíše**,
lebo pokus je práve preto zaujímavý) a čítanie vráti `hw::kUndecodedIoRead`.
`ChargeIoWaits` sa zosúladilo — o tom, či je cyklus interný, rozhoduje celá
adresa, takže `0132h` je externý cyklus a čakacie stavy dostane.

`kUndecodedIoRead` je `FFh` a je to **voľba, nie meranie**: nikto nezmeral, čo
na nepoháňanej zbernici skutočná Eureka vracia. V hlavičke to tak stojí
napísané a citovať to ako dôkaz sa nesmie.

Drží to `CheckInternalRegistersNeedZeroHighByte` v režime `dc`
(`integration_test`), a drží obe strany: že `0132h` neodpovie, aj že `0032h`
odpovedať musí. Overené dvoma mutáciami — vypnutý predikát zhodí prvé dve
kontroly, predikát rozšírený aj na nulový horný bajt zhodí tretiu.

**Čo zostáva otvorené.** MWI sa ďalej **nemodeluje** (`ea4-vii`), takže
`OUT 50,240` u nás nespomalí nič; tabuľky v `z80.c` nesú celkové T-stavy, nie
počet pamäťových cyklov na inštrukciu, takže poctivé domodelovanie nie je
drobnosť. Kým firmvér drží MWI na nule, nemá to dopad na časovanie ani na
zvuk. Otvorené je aj `ea4-6dx` — jadro dáva pri `TSTIO` na horný bajt `B`
namiesto `00h`, čo je tá istá minca z druhej strany, a nedotklo sa ho to.
A neoverené zostáva, čo na skutočnom stroji spôsobí, že `F0h` vynuluje bit 3
(DMS1), ktorý firmvér nastaví a ktorý sa týka snímania DREQ pre kanál 1, teda
cesty k mechanike; bitové polia `dcntl` manuál Robotronu nepopisuje.

### 6.40 TSTIO dávalo na horný bajt adresy B — opravené (`ea4-6dx`)

Pokračovanie 6.39 a uzavretie bodu 1 zo 6.33. `TSTIO` dáva na A8–A15 `00h`,
rovnako ako `IN0`, `OUT0` a blokové `OTIM`/`OTDM` (UM005004, tabuľka 46);
`B` na horný bajt dávajú len `IN`/`OUT (C)`. Jadro volalo `port_in` s celým
`BC`. Opravené v `exec_opcode_ed`, `0x74` — číta sa z `z->c`.

**Prečo to muselo prísť hneď za 6.39.** Kým `ReadPortInner` horný bajt
zahadzoval, bola to neškodná nepresnosť: oba `TSTIO` v ROM (`185FC`, `1E0A2`)
siahajú na `STAT0`/`STAT1`, a tie sú pod `40h`, takže sa trafili tak či onak.
Po 6.39 už nie — nenulové `B` by adresu poslalo tam, kde nikto neodpovedá,
a `TSTIO` by namiesto stavu ASCI dostalo `FFh`. Cena tej chyby stúpla tou
istou zmenou, ktorá opravila dekódovanie.

**Meranie, ktoré rozhodlo, že to netreba riešiť ako regresiu.** S dočasnou
inštrumentáciou na `IsUndecodedIo` prešla celá sada a nedekódovanú adresu
trafili presne dva prístupy — oba z vlastného testu 6.39, žiadny z firmvéru.
Druhá inštrumentácia, priamo na `TSTIO`, ukázala prečo: v celej sade sa
`TSTIO` **nevykoná ani raz**. Tie dve miesta v ROM testy nenavštívia.

Z toho plynie, že opravu nemôže držať ROM, a drží ju preto test na **holom
jadre**: `CheckZ180IoAddressHighByte` v režime `dc` postaví `z80` s ôsmimi
bajtmi pamäte a portom, ktorý si pamätá len adresu, nastaví `B` na `E1h`
a pustí jednu inštrukciu. Šesť prípadov — `TSTIO`, `IN0`, `OUT0` a `OTIM`
musia siahnuť na `0004h`, `IN A,(C)` a `OUT (C),A` na `E104h`. Tie dva
posledné sú kontrola, nie ozdoba: bez nich by test prešiel aj na jadre, ktoré
by horný bajt nulovalo vždy. Overené dvoma mutáciami — `TSTIO` vrátené na
`get_bc` zhodí prvý prípad, `in_r_c` prepnuté na `z->c` zhodí piaty.

`zex_test` (ZEXDOC) po zásahu do jadra prešiel: `instructions=5764169610
finished=1 errors=0`.

Zvyšok 6.33 sa nemenil — body 2 až 4 (`ea4-jp1`, `ea4-ya6`) zostávajú otvorené.

### 6.41 Príznak N blokového I/O je najvyšší bit dát, nie jednotka (`ea4-jp1`)

Uzavretie bodu 3 a väčšiny bodu 2 zo 6.33. Prameň prečítaný priamo v PDF
22. 9. 2026: **UM005004, tabuľka 46 „I/O Instructions"**, manuálové strany
231–234 (PDF 245–248), legenda symbolov je tabuľka 36 na strane 209
(PDF 223). Hitachi HD64180Z 4th Ed. (príloha A, s. 159–160) sa s ňou zhoduje
znak po znaku.

Legenda: `·` neovplyvnený, `↑` ovplyvnený, `x` **nedefinovaný**, `S` nastavený
na 1, `R` vynulovaný, `P` parita, `V` pretečenie. Dve poznámky pod tabuľkou
(s. 234) znejú doslova: **(5)** `Z = 1 : Br-1 = 0 / Z = 0 : Br-1 ≠ 0` a
**(6)** `N = 1 : MSB of Data = 1 / N = 0 : MSB of Data = 0`.

Čo z toho platí:

- `INI`, `IND`, `OUTI`, `OUTD`: S `x`, Z `↑`(5), H `x`, P/V `x`, N `↑`(6), C `x`.
- `INIR`, `INDR`, `OTIR`, `OTDR`: to isté, len Z je pevne `S` (1).
- `OTIM`, `OTDM`: S `↑`, Z `↑`(5), H `↑`, P/V `P`, N `↑`(6), C `↑`.
- `OTIMR`, `OTDMR`: S `R`, Z `S`, H `R`, P/V `S`, C `R`, a N `↑`(6).

**Zavedené.** `ini` aj `outi` berú N z najvyššieho bitu prenášaného bajtu
namiesto konštantnej jednotky; opakovacie varianty ho dedia, lebo sú nad nimi
postavené. `z180_otim` to isté, a pri `repeat` nasadí pevnú pätici
S=0, Z=1, H=0, P/V=1, C=0.

**Čo sa zámerne nezaviedlo.** Pri `OTIM` a `OTDM` je pri S, H a C len `↑`
a pri P/V `P`, ale **z čoho sa počítajú, nestojí nikde** — ani v tabuľke, ani
v texte na s. 174, a Hitachi mlčí rovnako. Zostali preto nedotknuté. To isté
z druhej strany pri `INI`/`OUTI`: tam sú S, H, P/V a C výslovne `x`, teda
nedefinované, takže doplniť im nedokumentované pravidlo Z80 by znamenalo
tvrdiť za Zilog niečo, čo Zilog netvrdí. Nepriama indícia, **nie** tvrdenie
manuálu: pevná pätica OTIMR je presne to, čo by vyšlo z `B-1 = 0`.

**Držať to nemá čo iné.** ROM má OTIMR šesťkrát a za žiadnym príznaky nečíta,
`INI` ani `OUTI` v žiadnom teste nebežia, a `zex_test` je slepý úplne —
ZEXDOC I/O inštrukcie vôbec neobsahuje. Drží to preto `CheckBlockIoFlags`
v režime `dc`, opäť na holom jadre: šesť prípadov na N a Z (`80h` proti `7Fh`,
B rovné 1 proti 2), samostatná kontrola pevnej pätice OTIMR — a tretia, ktorá
**pribíja aj to rozhodnutie nevymýšľať**: `OUTI` nesmie siahnuť na S, H, P/V
ani C. Keby ich niekto neskôr doplnil, tá kontrola ho pošle najprv prečítať
komentár v `z80.c`.

Overené tromi mutáciami, každá zazvonila na svojej vetve a inde nie:
`N = 1` v `ini`, `P/V = 0` v pevnej pätici, a dotyk na `H` v `outi`.
`zex_test` po zásahu do jadra: `errors=0`.

### 6.42 Vzorkovanie prerušenia na konci inštrukcie konečne niečo drží (`ea4-q6x`)

Oprava zo 6.33 (žiadosť o prerušenie sa rozhoduje po inštrukcii, nie pred ňou)
bola doložená len meraním dočasným počítadlom. Teraz ju drží
`CheckInterruptSampledAtEndOfInstruction` v režime `dc`.

**Prvý pokus o ten test bol zlý a stojí za to vedieť prečo.** Sledoval, či
firmvér po `OUT0 (TCR),A` na `0027C` pokračuje na `RET` na `0027F`. Cez znelku
sa tam stroj dostane trikrát a kontrola prechádzala — lenže **prechádzala aj
s vrátenou chybou**. Aby kolízia nastala, musí časovač 0 dobehnúť práve počas
`AND EEh` na `0027A`, a to sa pri hraní nestane ani raz; pôvodné meranie malo
3 prípady na 542 824 prerušení. Taká vec sa nedá vzorkovať čakaním — test
postavený na nej by chybu prestal chytať pri hocijakom posune v časovaní,
a **ticho**.

**Situácia sa preto stavia.** Do RAM sa položí jedna inštrukcia s prefixom
`ED`, časovač 0 sa nastaví ako čakajúci a povolený a do `A` sa dá `EEh` —
hodnota, ktorú tam nechá firmvérov vlastný `AND` na `0027A` a ktorá zhodí
`TDE0` aj `TIE0`. Potom jeden krok:

- `OUT0 (TCR),A` (`ED 39 10`) prerušenie dostať **nesmie** — je to práve tá
  inštrukcia, ktorá ho zakazuje.
- `IN0 A,(TCR)` (`ED 38 10`) — rovnaký stav, rovnaká dĺžka, ale nezakazuje
  nič — ho dostať **musí**.

Druhá polovica nie je ozdoba: bez nej by stroj, ktorý prerušenie neprijme
nikdy, prešiel prvou. A medzi polovicami sa `IFF1` nasadzuje späť, lebo
prijatie prerušenia ho zhadzuje a druhá kontrola by potom hlásila „scenár nie
je nabitý“ o stave, ktorý pokazila prvá.

**Prečo cez RAM a nie cez ROM.** S mapovaním, ktoré má firmvér za behu, je
logická `027Ch` fyzická `7027C` — rutina na `00277` sa v tom stave nedá
zavolať vôbec. Zmerané, nie odhadnuté; test si to overuje aj sám tým, že po
zápise prečíta bajt späť, takže ak by `8000h` prestala byť RAM, povie to
namiesto toho, aby meral nezmysel.

Pribudli kvôli tomu ladiace háčiky v `machine.h`: `debug_set_pc`,
`debug_set_a`, `debug_iff1`, `debug_set_iff1`, `debug_make_timer0_pending`
a `debug_poke`. Ten posledný píše cez MMU tak, ako by písal hosť.
`debug_make_timer0_pending` nastaví **oboje** — vlastnú evidenciu časovača aj
`TIF0` v `TCR` — lebo stav s jedným bez druhého stroj dosiahnuť nevie.

**Overené mutáciou:** vrátené poradie (`ScheduleInterrupt()` pred
`z80_execute`) zhodí presne prvú polovicu a druhú nechá prejsť —
`prerusenie prislo za OUT0 (TCR),A: PC=cc12 namiesto 8003`.

Kontrolnú polovicu mutáciou v kóde overiť **nejde** a je to vlastnosť, nie
medzera: každý zásah, ktorý vypne prerušenie časovača 0, rozbije boot, lebo je
to srdcový tep firmvéru — a zazvoní skôr poistka o RAM. Že tá polovica vie
zlyhať, je doložené inak: kým `IFF1` medzi polovicami ešte nenasadzovala,
ohlásila sa sama.

### 6.43 MWI sa modeluje — `OUT 50,240` už stroj naozaj spomalí (`ea4-vii`)

Dokončenie 6.39. Tvrdenie bolo overené a cesta k DCNTL opravená, ale samotný
účinok chýbal: `OUT 50,240` z BASICu zapísalo `F0h` a nestalo sa nič.

**Odhad, ktorý bol v beade, bol pesimistický a mýlil sa.** Hovoril, že poctivé
domodelovanie naráža na to, že tabuľky v `z80.c` nesú celkové T-stavy, nie
počet pamäťových cyklov na inštrukciu. To je pravda o tabuľkách, ale nie
o jadre: **každý** pamäťový prístup ide cez `rb` alebo `wb`, a `z->read_byte`
so `z->write_byte` sa nikde inde nevolajú. Načítanie operačného kódu tiež
(`nextb` → `rb`), čo je presne to, čo Z180 robí — MWI sa vkladá aj do cyklu M1.

Zavedené: `z80` má pole `mem_wait`, `rb` a `wb` ho pripočítajú k `cyc`,
a `WritePort` ho pri zápise do DCNTL naplní z bitov 7–6 (`hw::kDcntlMwi`).
`rw` a `ww` sa pri tej príležitosti prepísali cez `rb`/`wb`; dovtedy volali
`read_byte` priamo, a to v poradí, ktoré C nemá definované.

**Pri MWI = 0 je to nulový zásah, a to je zmerané, nie odhadnuté.** Tempo
znelky, `seq 20000000 kC6 spin:2000000`: so zavedeným účtovaním
**97 850** obehov `10E5D` na **37 343** prerušení, s dočasne vyradeným
účtovaním **97 850 na 37 343** — do posledného obehu to isté. Firmvér drží
MWI na nule, takže sa pripočítava nula.

**Toto už celkom neplatí (25. 10. 2026, 6.59).** Na cykle M1 sa MWI so
čakaním dosky neskladá, ale prekrýva: načítanie operačného kódu čaká
max(doska, MWI), nie súčet. Skutočná Eureka to vyvrátila o 18 % (6.59).
Test nižšie sa preto prepísal a „3, 6 a 6“ už nedrží — pri MWI = 3 je to
2, 5 a 5 nad predvoleným stavom.

Drží to `CheckMemoryWaitStates` v režime `dc`: `NOP`, `LD A,(HL)` a
`LD (HL),A` v RAM, každá raz s MWI = 0 a raz s MWI = 3, a rozdiel musí byť
tri T-stavy **na pamäťový prístup** — teda 3, 6 a 6. Tri rôzne počty prístupov
sú tam zámerne: implementácia, ktorá by penalizovala raz za inštrukciu, prvý
prípad prejde a na ďalších dvoch spadne. Overené dvoma mutáciami — vyradené
účtovanie zhodí všetky tri, vyradené len pri zápise zhodí presne `LD (HL),A`.

`zex_test` po zásahu do jadra: `errors=0`.

**Pozorovanie mimo rozsahu tejto zmeny,** zapísané preto, aby sa naň nezabudlo:
číslo tempa znelky vyššie (97 850 / 37 343) nesedí s tým, čo o ňom hovorí 6.33
z 12. 9. 2026 (100 971 / 37 012). Meraním vyššie je doložené, že to **nespôsobilo
účtovanie MWI** — rozdiel je rovnaký s ním aj bez neho. Prišlo teda niekedy
medzi 12. 9. a 22. 9., a kandidátmi sú zásahy 6.34 až 6.38. Testy `hudba`
aj `zvuk` prechádzajú, takže to nie je zlomené; ale 6.10 stavia na tempe znelky
ako na meradle, takže by sa to malo dohľadať.

**Vysvetlené 24. 9. 2026 (`ea4-9dt` zavretý): nie je to regresia, je to
kalibrácia tempa.** Kandidáti vyššie boli určení zle — medzi 12. 9. a 22. 9.
prišli aj tri čakacie stavy `TMDR0L` (`4b43c76`, 20. 9. 2026), ktoré podľa
6.10 posunuli znelku zo 3,9 % rýchlejšej na 0,2 % od nahrávky skutočného
stroja. Menej obehov čakacej slučky na prerušenie je presne to spomalenie,
a viac prerušení na 20 miliónov inštrukcií je ten istý dôvod z druhej strany.
Zmerané tou istou sekvenciou:

- `4b43c76^`: 100 891 na 37 014 (2,726).
- `4b43c76`: 97 850 na 37 343 (2,620) — pokles o 3,9 %.
- `c3fc9db` (HEAD 24. 9.): 97 850 na 37 343, do obehu to isté.

Zvyšných 80 obehov medzi číslom 6.33 (100 971) a `4b43c76^` je 0,08 %
a pochádza zo zásahov medzi 12. a 20. 9.; neskúmalo sa to ďalej.

### 6.44 Firmvér pamäť na 40000h–6FFFFh nepoužíva — RAM4B testuje anglické rozloženie

Podnet: `RAM4B.COM` (128 B, mimo repozitára v `C:\b\diskety\com`), poslaný
bez vysvetlenia. V emulátore povie „Konec“ a skončí do hlavného menu.
Rozobraté 23. 9. 2026: je to **test osadenia čipov RAM**, nie vypínanie.
Cez `CBR` = `35h`, `3Dh`, `45h`, `4Dh` zapíše „Dobrý večer“ na fyzické
`42000h`, `4A000h`, `52000h`, `5A000h`, teda po jednej adrese do každého
32 KB čipu, a späť ho prečíta do štyroch rutín na `8000h`–`8300h`
(`CALL F091h` + text). Potom vráti `CBR` na `FDh`, povie „Konec“, rutiny
zavolá a skončí cez `JP 0`. Podľa človeka, ktorý program poslal, povie
na plne osadenom stroji štyrikrát „Dobrý večer“ a bez „banky 4“ dvakrát.

Adresy sú rozloženie **Advanced English Eureky** z `MEMMAP.E`: `RAM 2,3`
na `40000h`, `RAM 0,1` na `50000h`, čipy po 32 KB (štandard 2 × 32 KB,
Advanced 4 × 32 KB, `HARDWARE.1`). Náš model má RAM len na `70000h`
a pod ňou zápisy zahadzuje, čítanie vráti nuly — rutiny nepovedia nič.

**Česká ROM do 40000h–6FFFFh nesiaha.** Zmerané sondou s dočasným
počítaním každého prístupu CPU aj DMA do toho pásma a každého zápisu do
BBR a CBR: boot, `sweep` všetkých F-klávesov aj so Shiftom, hudobný editor
(F7, načítanie a prehranie `BACH.MEL`, všetky F-klávesy v ňom, písanie nôt)
a `READ.COM` z diskety — nula prístupov. Staticky tomu zodpovedá, že DMA
nesie len banky 00h, 01h a 07h (hardware-map, tabuľka `.dma0_move`), BBR
pri reči siaha najvyššie po `3FFFFh` a test RAM ani príznak rozšírenej
pamäte v ROM nie je — sebakontrola na `1D9B8` je kontrolný súčet ROM.
`SYSEQU.LIB` pozná len `ram0_page 70h` a `ram1_page 78h`. Domnienka, že by
rozšírená RAM pomohla hudobnému editoru, je tým vyvrátená.

**Otvorené, a z ROM nerozhodnuteľné:** či sa `5xxxxh` na skutočnom stroji
zrkadlí na `7xxxxh` (nedekódovaný A17). Sedelo by to s tým, že `MEMMAP.E`
dáva štandardnému anglickému stroju RAM na `50000h` a `SYSEQU.LIB` mu
dáva `ram0_page 70h`. Rozhodne to RAM4B na štandardnom českom stroji:
dvakrát „Dobrý večer“ znamená zrkadlo a oplatí sa ho modelovať pre
programy písané pre anglickú Eureku; samotné „Konec“ znamená, že model
sa správa ako stroj. Neoverené je aj to, čo vráti čítanie z prázdneho
pásma — nuly v modeli sú voľba, nie meranie.

**Doplnené 26. 9. 2026: zrkadlo `5xxxxh` na `7xxxxh` je rozhodnuté a
modelované** (6.48). Nerozhodol to RAM4B, ale `MEM.COM`, ktorý na
skutočnom českom stroji číta EPROM cez DMA do banky 5 a funguje, a veta
o štandardnej Eureke v `SYSJUMPS.11`. Čítanie z `4xxxxh` a `6xxxxh` zostáva
nulové a neoverené.

### 6.45 Obnovovanie DRAM sa modeluje — `OUT 54,252` stroj spomalí (`ea4-e2m`)

Podnet v tej istej správe ako 6.44: na skutočnom stroji z BASICu
`OUT 50,240` funguje (6.43) a „ešte nejde `OUT 54,252` a `OUT 62,1`“.

Port 54 je `36h`, `rcr` (`IOREG.LIB:82`). Bity sú v manuáli HD64180 (kap.
2.8) aj v UM005004 zhodne: `REFE` (7) zapína obnovovanie, `REFW` (6) robí
obnovovací cyklus trojtaktový namiesto dvojtaktového, `CYC1–0` dávajú
interval 10, 20, 40 alebo 80 taktov. Po resete je `FCh` — zapnuté, tri
takty, interval desať. Firmvér na `00018` zapíše `00h`, šesť inštrukcií po
resete. `252` = `FCh`, takže `OUT 54,252` je presne hodnota po resete.
Pamäť Eureky je statická (`HARDWARE.1`), obnovovanie jej teda len berie čas.

**Čo je spravené.** `EurekaMachine::RefreshCycles` pripočíta ku každej
inštrukcii (aj k prijatiu prerušenia) obnovovacie takty a `Step` ich pridá
do `cpu_.cyc` skôr, než ich dostane `Advance`. `PowerOn` nastaví `rcr` na
`FCh`, ako reset — prvých šesť inštrukcií teda beží s obnovovaním.

**Voľba, ktorú manuál číslom nerozhodne.** Časovač obnovovania sa tu počíta
v skutočnom čase, obnovovacie takty **v ňom**: pri `FCh` sú to 3 z každých
10, program dostane 7 a beží na **70 %**. Druhé čítanie — 10 taktov
programu, potom 3 obnovovania — by dalo **77 %**. Za prvé hovorí to, že
manuál volá cykly „asynchronous ... independent of CPU program execution“
a že časovač beží ďalej aj pri uvoľnenej zbernici. Rozhodnúť to vie
meranie na skutočnom stroji: tá istá melódia alebo slučka v BASICu s
`OUT 54,252` a bez neho — pomer dĺžok 1,43 znamená model, 1,30 druhé čítanie.

**Rozhodnuté meraním (25. 10. 2026, 6.60): model platí.** EUTEST13 na
skutočnej Eureke odmeral tie isté tri slučky bez obnovovania a s
`OUT 54,252`: 5,52 → 7,93 s, 6,56 → 9,41 s a 6,90 → 9,90 s, pomer 1,437,
1,434 a 1,435. Druhé čítanie by dalo 1,30.

Obnovovanie sa pripočítava po inštrukciách, nie po strojových cykloch, a
nerozlišuje SLEEP; celkový čas to nemení, len posúva takty v rámci
inštrukcie. Pri vypnutom `REFE` (firmvér) je to nulový zásah — všetkých
osemnásť testov prechádza bez zmeny.

Drží to `CheckRefreshCycles` v režime `dc`: tisíc `NOP` pri `FCh`, `83h`
a `7Ch` (všetky bity okrem `REFE`), prírastok musí byť P·3/7, P·2/78 a nula.
Overené dvoma mutáciami — interval rátaný len z taktov programu zhodí `FCh`
(1200 namiesto 1714), ignorovaný `REFE` zhodí `7Ch`.

**Otvorené:** `OUT 62,1`. Port `3Eh` v `IOREG.LIB` nie je a na HD64180 tam
register nie je; na Z80180 je tam `OMCR`, ktorý o rýchlosti nerozhoduje.
Veta „tá šestka zrýchľuje“ nie je jasná — treba sa spýtať.

**Polovica rozhodnutá (25. 10. 2026, 6.58):** register na `3Eh` skutočná
Eureka má — po `OUT 62,1` číta `5Fh`, po zapnutí `FFh` — a emulátor ho odvtedy
drží aj číta. Či a ako mení rýchlosť, je otvorené ďalej v 6.58.

**Rozhodnuté celé (25. 10. 2026, 6.59):** šestka zrýchľuje — `OUT 62,1`
zhodí M1E a s ním čakací stav dosky na každom načítaní operačného kódu.
Skutočná Eureka: slučka EUTEST10 4,48 s namiesto 5,52 s.

### 6.46 CHESS.COM — rýchlosť emulátora proti spomienke na skutočný stroj

Podnet: `CHESS.COM` (34 816 B, mimo repozitára v `C:\b\diskety\com`).
Rozobraté 23. 9. 2026. Je to čistý CP/M program „MYCHESS“: bez `IN`/`OUT`,
bez priamych volaní BIOS, z BDOS volá funkcie 0, 1, 2, 5, 9, 0Bh, 0Fh a 1Ah
a ďalšie cez `855Bh` (súbory). Hardvér teda nemeria, meria len **rýchlosť
CPU**, a práve preto sa naň dá spoľahnúť.

Čo je v ňom dôležité pre meranie:

- **Knižnica otvorení** na `6630h`–`6B23h`, 316 štvorbajtových položiek
  (odkiaľ, kam, príznak, `FFh` alebo odkaz na pokračovanie; pole je
  `stĺpec·16 + riadok`). Vstup do stromu vyberá `LD A,R` na `156Ch` z piatich.
  Ťahy a2-a3 a a2-a4 v nej nie sú, takže po nich program počíta hneď.
- Konfiguračný bajt `6B27h` = 0 volí riadkový výstup (VEĽKÉ písmená,
  šachovnica s okrajom), nie obrazovkový; `6B26h` = 0 vypína zvonček.
- Otázky: `HOW MANY PLIES OF LOOK AHEAD?`, potom `DISPLAY BEST VARIATION?`
  (pri úrovni 1 nepríde), potom `DO YOU WANT WHITE?`. Na meno sa nepýta.
  Ťahy sa píšu `a2 a3`, `go` potiahne za stranu na ťahu.

**Meranie** tokenom `@TEXT` sondy (pribudol pre toto): od Enteru za ťahom
po riadok `MY MOVE`, pri 6,144 MHz, v zátvorke čas v samotnom programe.
Po tom riadku ešte asi 3 s trvá, kým stroj ťah dohovorí. Odpovede programu
boli na všetkých úrovniach rovnaké (E7-E5, G8-F6, F8-C5).

- Úroveň 1: a2 a3 5,67 s (2,28), h2 h3 5,25 s (1,98), b2 b3 5,93 s (2,96).
- Úroveň 2: 7,27 s (3,78), 5,24 s (1,98), 7,35 s (4,30).
- Úroveň 3: 22,96 s (18,43), 23,59 s (19,18), 25,14 s (20,98).
- Úroveň 4: 115,19 s (104,80), 125,70 s (114,40), 126,47 s (116,05).
- Úroveň 5: 167,48 s (153,82), len po a2 a3.

Majiteľ si zo skutočného stroja pamätá úroveň 2 „asi 8 s“ a úroveň 3 „asi
20 s“; pri 4 nemal trpezlivosť. Emulátor je teda **v správnom rádovom
pásme, na úrovni 3 skôr o trochu pomalší než stroj**, nie rýchlejší.
Ako overenie čakacích taktov (6.43, 6.45) to nestačí — je to spomienka,
pozícia nie je známa a nevie sa, či sa stopovalo po riadok alebo po
dohovorenie. Počítadlo cyklov v tomto meraní nesie štyri čakacie takty na
externý I/O (`DCNTL` = `38h`) a takt navyše na M1; pamäť je bez čakania
a obnovovanie vypnuté, ako ich nechá firmvér.

Asi 3,3 s z každého čísla nie je šach: je to ozvena riadku „01 a2 a3“,
ktorú hovorí ROM (stránky `00100h`, `00200h`), a BDOS. Na nízkych úrovniach
je to väčšina času, takže práve tam by sa prejavilo, keby stroj hovoril
ozvenu inak dlho.

**Otvorené, program sám, nie model:** po h2 h3 trvá úroveň 1 aj 2 takmer
na cyklus rovnako a úroveň 5 len 1,5-krát dlhšie než 4 (inak je krok 5- až
6-násobný). Príčina nehľadaná.

**Pre skutočný stroj** (bead `ea4-95h`): stopky na úrovni 3 po a2 a3
z úvodnej pozície, od Enteru po vypísanie ťahu. Emulátor tam dáva 22,96 s,
z toho 18,43 s v programe; sekvencia je v `tests/README.md` pri `@TEXT`.

### 6.47 Ochrana proti zápisu: ROM sa pýta stavového bitu, radič zápis nedostane (`ea4-62u`)

Pri prenose kontroly `wp` na `EurekaSession` (eureka.md, krok 3) sa ukázalo,
že vetvu modelu radiča, ktorá na chránenej diskete odmietne **Write Track**,
sa dá vypnúť a všetkých 19 režimov prejde. Otázka bola, či je to diera
v testoch, alebo vetva, na ktorú ROM nikdy nedôjde. Je to to druhé.
Zmerané 25. 9. 2026 sondou s `trace` (pracovné poznámky
`build\wsector\progress.md` a `build\wcopy\progress.md`, mimo gitu).

- **Formátovanie** (`Shift+F8`) pozrie bit 6 stavu po príkaze typu I
  a Write Track na chránenej diskete nevydá.
- **Ukladanie súboru** (BASIC `SAVE`, textový procesor `Shift+F1` `s`) ide
  cez BIOS 14 a ten obsluhuje `InterceptBios` cez `VirtualDisk::WriteRecord`
  — porty `98h`–`9Bh` sa nedotknú vôbec, s ochranou ani bez nej. Ochranu tu
  drží `WriteRecord` a `DiskFailure(true)`; či ju drží aj nejaký test, sa
  nezisťovalo.
- **Kopírovanie** — `F4` (jeden súbor) aj `Shift+F4` (hromadné, po
  `Shift+F3`) — číta aj zapisuje cez BIOS. Radič dostane len Restore, Seek
  s overením pri vstupe do diskových funkcií a Seek `10h` pri každej
  kontrole diskety, po ktorom sa číta stav (`46h` chránená, `06h` nie).
  Chránený cieľ odmietnu obe vopred: „cílový disk je chráněn proti zápisu“,
  cieľ nezmenený. Nechránený **zdroj** odmietne len `Shift+F4` („zdrojový
  disk není chráněn proti zápisu“); `F4` súbor skopíruje. **Majiteľ
  potvrdil, že tak je to aj na stroji** — jeden súbor sa o zámok nestará,
  hromadné kopírovanie áno.
- **Ovládač ROM sám vopred nekontroluje.** Keď sa zachytávanie BIOS
  dočasne vypne, ROM na chránenú disketu vydá Write Sector (`A0h`) aj po
  Seeku so stavom `46h`, prečíta odmietnutie (`40h`) a po štyroch pokusoch
  to vzdá. Vetva Write Sector v modeli teda nie je zbytočná — len na ňu pri
  zapnutom `InterceptBios` nič bežné nedôjde.

Záver: zámok, ako ho ROM pozná, je **stavový bit po Seeku**, a ten drží
režim `wp` (mutácia bitu zhodí odmietnutie formátovania). Vetvy Write Sector
a Write Track sú vernosť k 1770 pre kód, ktorý radič ovláda sám, a test
ich nemá ako dosiahnuť bez obídenia BIOS. Pri oboch to stojí v komentári
v `machine.cpp`.

Jedna tichá vec, ak by vetva Write Sector niekedy vypadla: obraz by
neutrpel, lebo `VirtualDisk::WritePhysicalSector` na chránenej diskete
vráti `false`, ale `WriteFdcData` tú hodnotu zahodí a radič ohlási úspech.
Stroj by potom povedal „hotovo“ (BASIC) alebo „Y je uložen“ (textový
procesor) a súbor by nevznikol.

Pre otvorenú otázku zo 6.30 (`ea4-4gw`, či veta o zamknutej diskete znie
zo všetkých vstupných bodov rovnako): model hovorí pri `SAVE` v BASIC-u aj
v textovom procesore „disk chráněn proti zápisu“ (textový procesor potom
„Y není uložen“), pri formátovaní „disk je chráněn proti zápisu“ a pri
kopírovaní „cílový disk je chráněn proti zápisu“. So strojom to porovnané
nie je.

Príkazy (bash, čerstvý priečinok s dvoma súbormi v `slot1`):

- `diag_probe ROM DISK seq 60000000 slot1 trace kD5 . k82 k82 kD2 . kD3 . y "?cílový disk" slot2 +wp stav kC0 "?zápisu" . stav`
  — chránený cieľ pri hromadnom kopírovaní.
- `diag_probe ROM DISK seq 60000000 slot1 -wp trace kD5 . k82 k82 kD2 . kD3 . y "?disk" . . stav`
  — nechránený zdroj.
- Výmenu diskety pri kopírovaní potvrdzuje **F1** (`kC0`); Enter, Escape
  ani `y` na výzvu nereagujú. `y` poslané počas reči sa stratí, spoľahlivé
  je `. y`. Záznamník udalostí (512 položiek) celé kopírovanie neudrží —
  zápisy rýchlosti reči do `0Eh`/`0Fh` ho prepláchnu; na meranie treba
  dočasne zväčšiť `kRingSize` v `src/diagnostics.h`.

**Doplnené v ten istý deň (`ea4-6ak`): čo drží ochranu pri ukladaní.**
Veta vyššie „či ju drží aj nejaký test, sa nezisťovalo“ je zodpovedaná
mutáciami. Ochrana má pri ukladaní dve časti:

- **Zápis do obrazu** odmieta `VirtualDisk::WriteRecord`. Drží to
  `disk_test` (`chranena_disketa_odmietne_zapis_cez_bios`); vypnutá kontrola
  zhodí práve tú.
- **Veta, ktorú stroj povie**, stojí na `DiskFailure(true)`, ktoré
  odmietnutie prevedie na stav BIOS `2`. To nedržalo **nič** — s vypnutým
  riadkom prešlo všetkých 19 režimov, hoci stroj potom pri `SAVE` na
  zamknutú disketu povedal „vadný disk. chyba 21“, teda vetu o poškodenej
  diskete (6.30). Dáta by sa nestratili, ale používateľovi by klamal.

Odteraz to drží `CheckProtectedDiskRefusesSave` v režime `wp` (výpis
`ukladanie=`): naformátovaná neuložená disketa so zámkom, BASIC, `SAVE "X"`;
musí zaznieť „chráněn proti zápisu“, nesmie „vadn“ a súbor nesmie pribudnúť.
Overené tou istou mutáciou: kontrola padne s prepisom „vadný disk.chyba 21“.
Textový procesor ide tým istým BIOS 14, preto ho kontrola neopakuje.

### 6.48 RAM odpovedá aj na 50000h — MEM.COM číta EPROM cez banku 5

Podnet 26. 9. 2026: pamäťový editor `MEM.COM` (Turbo Pascal, 20 480 B,
mimo repozitára v `D:\eureka\Diskety\comapl1`), ktorý napísal majiteľ.
Na skutočnom stroji roky funguje, v emulátore ukazoval na stránke EPROM
samé nuly. Zdroják sa stratil, rozobraté z binárky.

**Ako editor číta EPROM.** SYSJUMPS nepoužíva (`.rom_read` na `CFCAh` sa
v binárke nevolá). Má vlastnú procedúru na `21D0h`, ktorá naplní `SAR0`,
`DAR0`, `BCR0`, zapíše `DMODE` = `02h` a spustí kanál 0 bitom DE0 v DSTAT.
Pri zobrazení EPROM ju volá `2317h` s cieľom `B8DCh` v **banke 5** —
fyzická `5B8DCh` — a bajt potom číta z tej istej premennej obyčajne, teda
z fyzickej `7B8DCh`. Zdroj je v poriadku: stránka (4 KB) je v `B925h`,
banka je jej horná polovica, adresa `(stránka & 0Fh) << 12` plus posun.
Tú istú procedúru volá aj zápis reťazca do pamäte (`3951h`, zdroj aj cieľ
v banke 5) a `2BEDh` (cieľ v banke 5).

Pohľad do RAM ide priamo cez `LD L,(HL)` a volanie rutiny v ROM (`4459h`)
cez priamo nastavené `CBR` a `CBAR` = `D0h` — preto obe fungovali, aj
melódia z volania stránky 0 na posune 0.

**Čo to hovorí o stroji.** Na skutočnom českom stroji to funguje len vtedy,
ak `5xxxxh` a `7xxxxh` sú tá istá RAM. Sedí to s manuálom: `SYSJUMPS.11`
v odseku o **štandardnej** Eureke (česká je štandardná, len s 256 KB ROM
kvôli dátam reči) píše „The RAM always occupies addresses $50000 to
$5FFFF“, kým česká ROM ju používa na `70000h` (`ram0_page equ 70h`). Tú
vetu som najprv pripísal anglickej Advanced Eureke; majiteľ ma opravil —
Advanced je až nasledujúci odsek. Sedí to aj s tým, čo sa hovorí o RAM4B
(dvakrát „Dobrý večer“ na štandardnom stroji, 6.44).

**Čo je spravené.** `EurekaMachine::Fold` prepočíta `5xxxxh` na `7xxxxh`
a ide cez neho každý prístup do pamäte: čítanie procesora (`ReadPhysical`
z `ReadMemory` a `Peek`), zápis (`WritePhysical`) aj oba kanály DMA,
vrátane čítania zdroja v kanáli 0, ktoré predtým siahalo do `memory_`
priamo. `memory_` drží RAM ďalej len raz, na `kRamBase`, takže snímka RAM
sa nemení. Pásma `4xxxxh` a `6xxxxh` zostávajú prázdne — pre ne dôkaz
nemáme.

Drží to `CheckRamMirror` v režime `dc` (výpis `zrkadlo=`): bajt ROM cez
DMA do banky 5, kópia z banky 5 cez DMA, čítanie aj zápis procesora cez
`CBR` do banky 5. Referenčný bajt ide najprv do banky 7, aby porovnanie
nestálo na zrkadle, ktoré sa testuje. Overené dvoma mutáciami: bez
prepočtu pri zápise padnú všetky štyri kontroly, bez prepočtu pri čítaní
dve (DMA z banky 5 a čítanie procesora).

**Otvorené:** či editor v emulátore naozaj ukáže EPROM, overí majiteľ na
`MEM.COM`; test stavia situáciu, program nespúšťa. A či by sa niečo
zrkadlilo aj na `4xxxxh` a `6xxxxh`, sa z toho nedá povedať.

*Doplnené 28. 9. 2026:* prvá polovica toho odseku už neplatí. Podľa popisu
PR #3 autor `MEM.COM` v okne emulátora overil a EPROM číta. Program ani
tento stroj nemáme po ruke, takže sa to u nás zopakovať nedá; veta
o `4xxxxh` a `6xxxxh` platí ďalej. Vetu o štandardnej Eureke
v `SYSJUMPS.11` som skontroloval priamo v manuáli.

`4xxxxh` sa prázdne nenecháva len pre chýbajúci dôkaz. `SYSJUMPS.11`
hovorí, že stroje s EPROM 27C256 majú ROM aj na `40000h–4FFFFh`, lenže
rozloženie ROM sa rozhoduje už pri preklade firmvéru: `SYSEQU.LIB` má
prepínač `EPROM512` a podľa neho `rom4_page equ 40h` (27C256) alebo `08h`
(27C512). Stroj s 27C256 má teda inú binárku, ktorá o ROM na `40000h`
vie. Náš dump je zostava pre 27C512 — celých 256 KB na `00000h–3FFFFh`,
ako to pre 27C512 opisuje `MEMMAP.E` — a image pre 27C256 nemáme. Keby sme
ju mali, bol by to iný stroj, nie iné mapovanie tohto.

### 6.49 Vymyslená telefónna linka — `A8h` bit 5 na požiadanie

Podnet 26. 9. 2026, dva:

- **Telefónny zoznam** v emulátore vytáča, ale po asi desiatich sekundách
  povie „není oznamovací tón“ a nič nezaznie.
- **`MEM.COM`, Shift+F3 na stránke EPROM 0, posun 0** podľa majiteľa na
  skutočnom stroji (nikdy nepripojenom k linke) vydal sériu tónov ako
  z telefónu. V emulátore sa po ňom len čaká a editor pokračuje.

**Čo firmvér robí.** Vytáčanie čaká na oznamovací tón: `19095h` číta
`A8h` bit 5 (`dcd0_mask`, detekcia nosnej z AM7910, aktívne v nule) a chce
ho v nule celú sekundu (20 × 50 ms). Volajúca slučka na `19014h` to skúša
asi 160-krát s 50 ms pauzami; bez tónu zavesí (`1902Ah`). S tónom ide na
`19031h`: vynuluje `dtmf_mask` (DAC na linku), `DFDEh` s `C1h`, relé podľa
`C43Dh`, a vytáča reťazec na `(DE)` — `P`/`T` prepína pulznú a tónovú voľbu,
`+` je pauza, koniec je nula, čiarka alebo znak s bitom 7. Tónová voľba
(`19118h`) hľadá znak v tabuľke `D#0*C987B654A321` na `19108h`
a neznámy znak preskočí. Príprava pred tým (`190A5h`): napájanie modemu
a relé (`A0h` bity 1 a 2), pol sekundy čakania, `DFDEh` s `F2h` (zdvihnutie).
Model vracia bit 5 vždy v jednotke (`ReadInputBuffer`), preto zoznam vzdá.

**Ako `MEM.COM` na vytáčanie trafí.** Volanie stránky 0 nastaví `CBR` =
`F2h` a zavolá logickú `E000h`, teda fyzickú `00000h` (výpočet na `4415h`:
posun `+1000h`, `CBR` = `((stránka − 0Dh) >> 1) << 1`). Kód resetu tam
prepne `CBR` na `0Bh` **počas behu z toho istého okna**, takže ďalšia
inštrukcia sa načíta z fyzickej `19012h` — zo stredu `CALL E0A5h`. Bajty
`A5 E0` sú `AND L` / `RET PO`; s `A` = `0Bh` a `L` = `00h` je výsledok nula
s párnou paritou, `RET` sa nevykoná a beh padne na `LD E,A0h` / `CALL E095h`,
teda na čakanie na oznamovací tón. To isté na skutočnom stroji.

**Čo je spravené.** Položka **Stroj → Telefónna linka** (`ID_MACHINE_PHONELINE`)
a `EurekaMachine::SetPhoneLine`: kým je linka pripojená, bit 5 je stále
v nule. Majiteľ si výslovne vybral túto hrubšiu verziu pred verným modelom
(tón len od zdvihnutia po prvú číslicu), lebo pokrýva aj vstup z `MEM.COM`,
ktorý linku nezdvíha — vedome za cenu, že komunikačný program uvidí na
pripojenej linke nosnú. Preto je predvolene vypnutá, **neukladá sa** do
nastavení a kým je zapnutá, stojí v titulku („— telefónna linka“). Sonda má
`+linka`/`-linka`. Drží to `CheckPhoneLine` v režime `dc` (výpis `linka=`):
bit 5 v nule len s linkou, ostatné bity `A8h` sa nepohnú; overené mutáciou
(ignorovaná linka zhodí kontrolu).

**Čo sa zmeralo.** Majiteľ v okne s pripojenou linkou: Shift+F3 z `MEM.COM`
vydá **osem tónov asi po sekunde**, ako na skutočnom stroji. Sonda to
potvrdila až na druhý pokus: sekvencia `+linka kD6 mem~ ?PRIPRAVEN kC3
?FUNKC s ?STRAN 0~ ?EPROM . kD2 dac:60000000` ukáže zdvihnutie (`80h` bity
7 a 6 z `DFE3h`) a **2 626 zápisov do DAC po 540 cykloch**, teda generátor
tónov. Bez `.` pred `kD2` prišiel kláves do editora v nevhodnej chvíli,
volanie neprebehlo normálne a DAC mlčal — **tie behy nie sú meranie**.

**Vyvrátené.** Prvá verzia tejto sekcie tvrdila podľa čítania kódu, že
`POP DE` na `19040h` vyberie pri tomto vstupe `0067h` (trampolína, ktorú si
`MEM.COM` skladá na `0064h`), tam je `C9h` = `I`, ktoré nie je v tabuľke
DTMF, a že emulátor preto tóny nevydá ani s linkou. Meranie aj majiteľovo
počutie hovoria opak. Stav zásobníka pri tomto vstupe teda nie je taký, ako
sa odvodilo, a čo presne sa vytáča, sa nezisťovalo — pri potrebe to ukáže
sonda s dočasným výpisom `DE` na `19055h`, nie ďalšie čítanie.

Telefónny zoznam s linkou majiteľ vyskúšal v okne 26. 9. 2026: vytáča
a je ho počuť v **pulznej aj tónovej voľbe**.

### 6.50 Zavretie diagnostickej konzoly bolo skrytý výpadok batérie

*Pôvodne 6.47 v PR #2 z 24. 9. 2026; prečíslované pri zlúčení 28. 9. 2026,
lebo 6.47 medzitým dostala ochrana proti zápisu. Pri tom istom zlúčení sa
`MakeOwnConsoleUnclosable` premenovala na `GuardOwnConsole` — konzolu
nezavrieteľnou nerobí, ako ukazuje text nižšie.*

Podnet od majiteľa 24. 9. 2026: keď je zapnutá diagnostika, stojí vedľa
hlavného okna okno konzoly. `Alt+F4` ide tam, kde je práve fokus, takže sa
ľahko trafí do nej — a vtedy zmizne aj emulátor a ďalší štart začne
hlásením „inicializace eureky“, teda s prázdnou Eurekou.

Príčina nie je v emulátore. Konzola nie je jeho okno: jej zavretie ukončí
**každý proces, ktorý je na nej**, a ukončí ho tvrdo. Neprebehne teda nič
z ukončovacej cesty v `main.cpp` — ani otázka
`ConfirmClosingWithoutPowerDown`, ani ponuka uložiť neuloženú disketu
a diskety zo slotov, ani zápis snímky pamäte. Strata je preto väčšia než
pri obyčajnom zavretí okna: to je podľa 6.15 výpadok batérie zámerne, ale
aspoň sa pýta a aspoň ponúkne diskety.

Odmerané, lebo `host_console.cpp` nedrží ani jeden test — na `-mwindows`
stube s `AllocConsole` (zdroj bol v scratchpade, do repozitára nejde):

- `CTRL_C_EVENT` proces **zabije**. Záznam stubu končí presne na riadku,
  ktorý ten event poslal; ďalší „alive“ už nie je. S obsluhou, ktorá vráti
  `TRUE`, stub beží ďalej a dobehne do konca. Ctrl+C je tu rovnako dôležitý
  ako krížik, lebo konzola si pri otvorení vezme fokus.
- `DeleteMenu(SC_CLOSE, MF_BYCOMMAND)` vráti 1 a `GetMenuState` potom `-1`,
  položka naozaj zmizne — **a zavretiu to nezabráni**. `WM_SYSCOMMAND` so
  `SC_CLOSE` poslané tomu oknu ukončí proces rovnako s ňou ako bez nej:
  šesť riadkov „alive“ v oboch prípadoch, posledný `alive 5`. Menu
  rozhoduje o tom, čo sa dá kliknúť; `DefWindowProc` premení `Alt+F4` na
  `SC_CLOSE` bez toho, aby sa menu pýtal. Zostáva z toho zošedený krížik.
- `CTRL_CLOSE_EVENT` (typ 2) dáva pred ukončením **asi päť sekúnd**:
  odmerané 4921 ms a potom kill. Ostatné vlákna cez ten čas bežia ďalej
  („alive 29“ je v zázname až za posledným riadkom obsluhy).

**Prvý pokus o opravu bol teda polovičný a majiteľ to hneď vyskúšal:**
`MakeOwnConsoleUnclosable` v `host_console.cpp` (volaná **len** z vetvy
`OpenConsole`, ktorá volá `AllocConsole` — konzola prevzatá cez
`AttachConsole` patrí shellu a brať Close cudziemu oknu nám neprislúcha)
Ctrl+C ustojí, `Alt+F4` nie. Binárka, ktorú skúšal, bola bitovo tá istá,
akú som postavil, a konzola bola klasický conhost (`ConsoleWindowClass`,
viditeľná), takže Windows Terminal v tom nebol.

**Otvorené, a je to celé jadro témy.** `Alt+F4` na diagnostickom okne
emulátor stále ukončí a z emulátora sa to zastaviť nedá: to okno vlastí
conhost v inom procese, nedá sa mu podstrčiť procedúra a jeho zavretie
ukončí celú skupinu. Dve cesty, ktoré zostávajú:

- **Vlastné okno výpisu namiesto konzoly.** Zavretie by bolo naše, takže by
  sa dalo skryť a vrátiť fokus na hlavné okno — presne to, čo majiteľ chcel
  od začiatku. Väčšia zmena; naráža na pravidlo „konzola je diagnostika,
  nie výstup“ v `CLAUDE.md` a týka sa aj `--help` a `--diag` zo shellu.
  Pre čítač obrazovky by to bolo navyše lepšie než konzola.
- **Obmedzenie škody v `CTRL_CLOSE_EVENT`.** Zavretiu zabrániť nevieme, ale
  v tých piatich sekundách sa dá zastaviť stroj a zapísať snímku pamäte,
  takže by sa aspoň nestratila RAM. Neuložené diskety by sa tým
  nezachránili — na dialógy tam čas ani vlákno nie je.

**Spravené je to druhé** (24. 9. 2026): `host::SetCloseRescue` v
`host_console.cpp` a jeho použitie v `main.cpp`. Obsluha zavretia zastaví
vlákno stroja (`EmulatorThread::Stop`), zapíše disketu (`FlushDisk`) a pri
zapnutom `zachovat-ram` uloží snímku — teda presne to, čo robí ukončovacia
cesta, len bez dialógov. O to, aby to neurobili dvaja naraz, sa stará
`shutdownTaken` v `main.cpp`: `Stop()` joinuje vlákno a podáva stroj ďalej
a na dve súčasné volania písaný nie je.

**Jedna vec je pritom zámerne inak než na ukončovacej ceste:** snímka sa
zapíše, aj keď stroj nebol vypnutý. Holé zavretie **okna emulátora** je
podľa 6.15 vypínač batérie naschvál, lenže toto nie je to okno a jeho
zavretie nie je rozhodnutie o stroji — je to nehoda tým istým klávesom.

Odmerané na skutočnom emulátore, nie na stube (portable kópia v
`D:\temp\ea4run` s vlastným `config`, aby sa nesiahlo na ozajstné
nastavenia; spustená odpojene, aby jediná konzola v hre bola tá, ktorú si
vyrobí `--diag`):

- Emulátor beží, jeho konzola má titulok `Eureka A4 — diagnostika`
  a `GetMenuState(SC_CLOSE)` na nej je `-1`.
- Po `WM_SYSCOMMAND`/`SC_CLOSE` na to okno je proces preč — zabrániť sa
  tomu naozaj nedá — **a v `config` pribudne `pamat.bin` (65 568 B)**.
- Tá istá vec s binárkou **bez** záchrany (tou, ktorú majiteľ skúšal):
  v `config` zostane len `nastavenia.txt`. Žiadna snímka.

Neoverené mnou: že sa taká snímka pri ďalšom štarte naozaj načíta a stroj
nepovie „inicializace eureky“. Zapisuje ju tá istá `SaveSnapshot` s tou
istou cestou ako riadne ukončenie a veľkosť sedí, ale počuť to musí
majiteľ.

**Vedľajší nález, nepreskúmaný:** emulátor spustený cez `cmd /c start`
zomrie do sekundy aj bez `--diag`. Je to ten istý mechanizmus — zostane
pripojený na konzolu toho `cmd`, a keď `cmd` skončí, konzola sa zavrie
a vezme ho so sebou. Či sa to týka aj `Spustit-Eureku.bat` spusteného
dvojklikom, odmerané **nie je**; v tom prípade okno dávky ostáva otvorené,
takže sa to správať rovnako nemusí.

Neriešené je aj to, či sa má konzola zavrieť, keď sa diagnostika vypne
v Nastaveniach. Dnes zostane otvorená a prázdna. `FreeConsole` z vlákna
okna je **nebezpečný**: `host::Print` volá vlákno stroja (konzolové
zariadenie hosťa, `PostDumpDiagnostics`), takže medzi `FreeConsole`
a vynulovaním štandardných handle-ov by sa dalo zapísať do čísla handle,
ktoré medzitým dostal niekto iný — a to je poškodenie dát, nie stratený
riadok. Bezpečný tvar je až po `WM_EMU_STATE`, ktorým vlákno stroja hlási,
že diagnostiku naozaj vyplo.

**Zopakované pri zlúčení 28. 9. 2026 na Windows 11**, prenosná kópia
v `build\rescue` s vlastným `config` a `--ram-disk --diag`:

- `WM_SYSCOMMAND`/`SC_CLOSE` na okno konzoly: proces skončí do 30 ms
  a v `config` je `pamat.bin`, 65 568 B.
- Kontrola, `TerminateProcess` na ten istý emulátor: proces skončí,
  `pamat.bin` **nevznikne**. Snímku teda naozaj zapisuje záchrana, nie niečo
  iné na ceste von.

Dve pasce pri opakovaní, obe tiché. Spustený z procesu, ktorý konzolu má
(PowerShell, bash), sa emulátor k nej pripojí (`AttachToParentConsole`
v `OpenConsole`) a vlastnú nevyrobí — meralo by sa cudzie okno. Spúšťal
som ho preto cez Prieskumníka z odkazu `.lnk` s argumentmi. A `FindWindowW`
podľa titulku „Eureka A4 — diagnostika“ okno nenašiel, hoci ho
`EnumWindows` s tým titulkom vypíše; spoľahlivé je hľadať triedu
`ConsoleWindowClass` s číslom procesu emulátora.

### 6.51 Rozšírená RAM na 40000h — druhá banka z opravovne

Vznikla na vetve ako 6.50; pri prenesení na `main` 28. 9. 2026 bolo 6.50
už obsadené záchranou pri zavretí konzoly, preto 6.51.

Podnet 26. 9. 2026 od majiteľa: jeho stroj má po servise **druhý modul
RAM**, ktorý obsadí fyzické `40000h`. Firmvér o ňom nevie (6.44) a nepoužije
ho, ale programy z diskety si ho mapujú cez `CBR`/`BBR` a ukladajú do neho
dáta. Takto upravených strojov je málo — robil ich jeden človek — a ich
majitelia chcú svoje programy spúšťať aj v emulátore.

**Rozhodnuté s majiteľom**, nie zmerané:

- modul má **64 KB** na `40000h–4FFFFh` (dva čipy po 32 KB, rovnako ako
  `RAM 2,3` v rozložení Advanced English Eureky v `MEMMAP.E`);
- odpovedá aj na **`60000h–6FFFFh`**. Dôvod je ten istý ako pri 6.48: RAM
  nedekóduje A17, takže `5xxxxh` je `7xxxxh`; druhý modul na tej istej
  dekódovacej logike má byť `4xxxxh` = `6xxxxh`;
- obsah **prežije vypnutie** ako hlavná RAM, teda patrí do snímky;
- zapína sa **len v `nastavenia.txt`**, bez položky v ponuke alebo
  v dialógu — nikomu inému sa tak nič navyše nečíta nahlas.

**Krok 1, hotový: model pamäte.** `EurekaMachine::SetExtraRam` modul osadí
alebo vyberie; vybratie ho zmaže, ako by ho zmazalo vytiahnutie. `Fold`
už nie je statický: `6xxxxh` prekladá na `4xxxxh`, len keď je modul
osadený, a `WritePhysical` pustí zápis do `4xxxxh` z tej istej podmienky.
`memory_` drží modul raz, na `kExtraRamBase`. Bez modulu je stroj bajt po
bajte ten istý ako predtým — zápisy do `4xxxxh` a `6xxxxh` sa zahodia,
čítanie vráti nulu. Na tom rozdiele stojí `RAM4B.COM` (6.44), takže ho
test drží tiež.

Drží to `CheckExtraRam` v režime `dc` (výpis `banka4=`): bez modulu sa
zápis stratí, s modulom sa zápis procesora prečíta na oboch adresách,
DMA do `6xxxxh` dôjde do `4xxxxh` a späť sa dá prečítať, štandardná RAM
na `7xxxxh` sa nepohne a vybratý modul nič nenechá. Pomocné funkcie
(`PeekPhysical`, `PokePhysical`, `DmaByte`) sú vytiahnuté z
`CheckRamMirror`, ktorý ich teraz používa tiež. Overené štyrmi mutáciami,
každú zhodí `banka4=chyba`: zápis do modulu zakázaný (štyri kontroly),
zápis povolený aj bez modulu (jedna), vybratie bez mazania (jedna)
a `6xxxxh` bez prekladu (tri).

**Krok 2, hotový: snímka v samostatnom súbore.** Majiteľova podmienka:
nič staršie sa nesmie pokaziť, starší emulátor má zo snímky obnoviť aspoň
obyčajnú RAM. Starší `LoadSnapshot` berie len súbor s presnou dĺžkou
a magic `EA4RAM01` — dlhší súbor alebo nové číslice by nazval poškodeným
a po „áno“ zmazal. Preto `pamat.bin` zostáva **bajt po bajte**, aký bol,
a modul ide do `pamat-banka4.bin` (`Settings::ExtraRamSnapshotFile`,
magic `EA4RAM4B` + 64 KB, bez MD5 ROM — dáta programu znamenajú pod
každou ROM to isté). Komentár pri `kSnapshotMagic` hovorí, že ďalšie
rozšírenie má ísť rovnako cestou, nie cez nové číslice.

Pravidlá súboru modulu, a prečo práve takto:

- **Vypnutý modul súbor ignoruje, nemaže.** `Settings::Save` neznáme kľúče
  zahadzuje (je to napísané aj v hlavičke súboru), takže starší emulátor
  pri prvom uložení nastavení `rozsirena-ram=1` vyhodí. Keby vypnutý modul
  súbor mazal, obsah by sa po návrate k novej verzii stratil **potichu**.
- **Bez podmienky sa maže len pri vypnutom zachovaní RAM** (pri štarte aj
  v dialógu) — to je výslovná žiadosť používateľa, aby sa nič neuchovalo.
- **S osadeným modulom ide súbor tam, kam `pamat.bin`:** spotrebuje sa po
  úspešnom teplom štarte, zmaže sa pri „áno“ na poškodenú alebo cudziu
  snímku a pri studenom štarte — ten maže celú RAM, modul tiež. Pri „áno“
  bol najprv bez podmienky; dialóg o module nehovorí a práve stroj bez
  modulu je ten, ktorý treba chrániť, preto je podmienka aj tam.
- **Súbory nie sú zviazané** (napr. MD5 hlavnej snímky), hoci sa môžu
  rozísť: starší emulátor spotrebuje `pamat.bin`, pri vypnutí napíše nový
  a `pamat-banka4.bin` zostane z predošlej relácie. Ten starší emulátor ale
  do banky 4 zapisovať nevie, takže v súbore je stále to, čo modul naposledy
  držal. Väzba by riskovala stratu dát, jej absencia len obsah „starší“,
  než je zvyšok RAM. **Rozhodnutie, nie meranie.**
- Chýbajúci súbor pri osadenom module znamená prázdny modul bez slova;
  poškodený sa ohlási raz cez `Warn` a modul začne prázdny.

Drží to `CheckExtraRamSnapshot` v režime `snimka` (výpis `banka4=`, vedľa
`ram=` pre pôvodný `CheckSnapshot`): `pamat.bin` s osadeným modulom má
presne dĺžku hlavičky + 64 KB a začína `EA4RAM01` — to je kontrola, ktorá
drží sľub starším verziám; obsah modulu prežije uloženie a načítanie a je
vidieť aj na `6xxxxh`; bez súboru modulu sa snímka načíta a modul je
prázdny; stroj bez modulu súbor nečíta; poškodený súbor vráti `kCorrupt`.
Overené mutáciami: modul pripísaný na koniec `pamat.bin` zhodí pôvodnú aj
novú kontrolu, chýbajúca podmienka osadenia pri čítaní jednu, zápis zlej
banky dve. Pravidlá mazania žijú v `main.cpp` a test na ne nesiaha —
overiť sa dajú len ručne v okne.

Pomocníci `PeekPhysical`/`PokePhysical` si teraz sami nastavujú aj `CBAR`
(trieda `CbrWindow`): stroj len po `PowerOn` má `CBAR` z resetu a `D000h`
tam patrí pod `BBR`, nie pod `CBR`. V režime `dc` to nebolo vidieť, lebo
tam firmvér `CBAR` už nastavil.

**Krok 3, hotový: nastavenie a sonda.** Kľúč `rozsirena-ram` v
`nastavenia.txt`, chýbajúci znamená vypnuté a modul osadí **len** `1`
(opak `zachovat-ram`, kde vypína len `0`). Píše sa vždy, aj ako `0`, lebo
súbor je jediné miesto, kde sa dá nájsť. Platí od štartu — `main.cpp`
volá `SetExtraRam` pred načítaním snímky. `settings_test` drží chýbajúci
kľúč, zápis a čítanie oboch hodnôt, `0` v súbore a to, že iné slovo než
`1` modul neosadí; overené dvoma mutáciami. Sonda má tokeny `+banka4`
a `-banka4`. Odsek je v README pod „Čo si emulátor pamätá“.

**Overené programom.** Sondou z predvoleného stroja:
`seq 60000000 kD6 RAM4B~ . . .` povie „Konec“ a dvakrát „Dobrý večer“
(banka 5 cez zrkadlo 6.48); s `+banka4` pred `kD6` povie štyrikrát —
presne to, čo o plne osadenom stroji hovorí človek, ktorý RAM4B poslal
(6.44).

Preložené krížovým mingw z Linuxu bez varovaní, 19 × `PASS`; `build.bat`
a `run-tests.bat` na Windows sa nespúšťali.

**Otvorené:** program niektorého z majiteľov upravených strojov, ktorý
modul naozaj používa na dáta. RAM4B dokladá len to, že modul odpovedá;
nie to, ako ho mapujú skutočné aplikácie (cez `CBR`, `BBR` alebo DMA —
model ide pri všetkých troch cez ten istý `Fold`, test však siaha len na
`CBR` a DMA).

**Doplnené 28. 9. 2026: overené aplikáciami.** Človek, ktorý moduly do
strojov osádzal a má k nim upravené aplikácie, zostavu z tejto vetvy
vyskúšal a podľa majiteľa funkcia funguje, ako má. Ktorou cestou jeho
aplikácie modul mapujú a či skúšal aj prežitie cez vypnutie, v správe
nebolo — to zostáva nezaznamenané, nie overené naopak.

**Doplnené v ten istý deň, pri prenesení na `main`:** záchrana pri
zavretí diagnostickej konzoly (6.50) prišla na `main` medzitým a ukladala
len `pamat.bin`. S osadeným modulom by ďalší štart obnovil stroj s
prázdnym modulom a nič by nepovedal. `SetCloseRescue` v `main.cpp` preto
zapisuje aj `pamat-banka4.bin`, rovnako ako riadne ukončenie. Test na to
nesiaha, rovnako ako na pravidlá mazania.

### 6.52 Vydania na GitHube a aktualizácie

29. 9. 2026, epic `ea4-hg9`. Pravidlá, ktoré z toho plynú, stoja v
CLAUDE.md (odsek o verzii v Zostavení, „Aktualizácie sú dve vrstvy“ v
Rozvrstvení GUI, „Vydanie navrhni, keď je to vhodné“ v Gite), pre
používateľa v README (Stiahnutie, Aktualizácie, Verzia vlastného
zostavenia). Tu je doloženie.

**Verzia** je značka `vROK.MESIAC.PORADIE` a nikde inde. Zmerané: druhý
`build.bat` nič nepreloží; `VERSION=2026.9.1` dá vo vlastnostiach EXE
`2026.9.1.0`; bez gitu na PATH vyjde `0.0.0-nezname` a preklad dobehne.
Porovnanie ako čísla drží `update_test`, overené mutáciou (prípona za číslami
prijatá → šesť zlyhaní).

**Workflowy.** `zostavenie.yml` beží na Windows s msys2 z runnera, tými
istými dávkami ako lokálne, ~1,5 min; balíky msys2 kešuje akcia sama,
preklad zámerne nie (zdôvodnené v súbore). `vydanie.yml` volá ten istý
workflow so značkou, ktorá existuje len v klone runnera, takže
`git describe` ju nájde bez zmeny v `Makefile`. Výpočet čísla overený v
dočasnom klone (po `2026.9.9` a `2026.9.10` vyjde `2026.9.11`, značka
s príponou sa nepočíta). Poistka proti ROM overená podstrčeným súborom
s 262 144 B vnútri ZIP-u — našla ho. Vydané: `v2026.9.1` až `v2026.9.3`,
všetky zelené.

**Aktualizácia sa pýta pred ROM, disketou aj strojom**, preto pri štarte
nič neukladá. Sonda mimo repozitára proti skutočnému `v2026.9.1`: otázka
na `releases/latest` vráti značku z presmerovania bez API; stiahnuté EXE
súhlasí so `SHA256SUMS.txt`; bežiaci súbor sa odsunie na `.old`, `.new`
nezostane. Skúšky majiteľa s NVDA na kópii s `VERSION=2026.9.0`: Neskôr
(ďalší štart v ten deň sa nepýta), Preskočiť (zapíše
`preskocena-verzia`), Aktualizovať pri štarte aj z ponuky, Reštartovať
teraz Nie (beží ďalej, ďalší štart je nová verzia a `.old` zmizne) aj Áno
(fokus, pokračovanie z pamäte bežiaceho stroja).

**Dve pasce, obe tiché:** program, ktorý linkuje `TaskDialogIndirect` bez
manifestu Common Controls 6, sa vôbec nenačíta (bash: kód 127 bez slova);
a nová verzia spustená až po zavretí posledného vlastného okna dostala
okno za terminálom. Druhú našiel majiteľ; preto sa nová verzia spúšťa
z časovača dialógu sťahovania a reštart z ponuky vedie cez `ShutDown`
ešte pri otvorenom okne.

**Neoverené:** zrušenie počas sťahovania, nesúhlasiaci súčet, priečinok bez
práva zápisu (ponuka stránky vydania) a štart bez internetu. Kód na to je,
žiadna z ciest nebola vyvolaná.

**Vedľajší nález:** návrat k staršej verzii zmaže z `nastavenia.txt`
kľúče, ktoré nepozná (`aktualizacie`, `posledna-kontrola`) — tak je súbor
navrhnutý a hovorí to jeho hlavička. Chýbajúci kľúč znamená zapnuté,
takže to aktualizácie nevypne.

### 6.53 Komunikácia: XMODEM cez ASCI1

Odmerané 29. 9. 2026 sondou s dočasnou inštrumentáciou a modelom príjmu
v kópii mimo repozitára (`C:\b\ea4-serial-scratch`, `PROGRESS.md`,
`tests\comm_test.cpp`; diskety `C:\b\ea4-comm`). Postup a stopky od
majiteľa: F4 „komunikace“; F3 „příjem souboru“, meno, Enter, „přijímám“,
po asi 80 s „není odezva“; Shift+F3 (`D2h`, nie `D3h` — to je Shift+F4,
„adresář disku“) „vysílání souboru“, meno, Enter, „vysílám, čekám na
přijímač“, po asi 66 s „není odezva“; F4 „mluvící terminál“.

**Kanál.** Príjem, vysielanie aj terminál idú cez **ASCI1**, ten istý port
ako tlač (6.3). Vstup do Komunikácie (`14BA4`) volá `E20E` s `A=1`, teda
`B88F`=1. ASCI0 (`B88F`=0, modem) nastavuje len telefónna cesta na
`14E0D` — neodmerané. Parametre z `C4E4`=`06h`, `C4E5`=`0Ch`,
`C4E6`=`00h`: 9600 Bd 8N1, XON/XOFF vypnuté.

**To je len predvolené nastavenie po resete, nie vlastnosť kanála**
(majiteľ, 29. 9. 2026). V Komunikácii Shift+F1 otvorí parametre prenosu:
F1 až F6 nastavujú modem, Shift+F1 až Shift+F6 sériovú linku, každý
kláves cyklicky prepína svoj parameter a ľubovoľný iný kláves (napríklad
medzerník) z nastavenia odíde. Tlačiareň má vlastnú sadu (Režim, F9, F8
„parametry tiskárny“, F1 až F5; `C4DE`–`C4E0`, 6.3), Komunikácia svoju
(`C4E4`–`C4E6`). Model preto rýchlosť a formát **nesmie predpokladať** —
musí ich brať z CNTLA1/CNTLB1, ktoré ROM z týchto bajtov nastaví.
Že sa zmena parametra do registrov naozaj prepíše, zatiaľ odmerané nie je.

**Doplnené v ten istý deň: prepíše, a hneď pri odchode z nastavenia.**
Sonda `kC3 . kD0 . kD0 . kD0 .` povie „nastavení parametrů přenosu“,
„19200“, „38400“ a `C4E4` ide `06h` → `07h` → `08h`. Pri odchode („parametry
přenosu jsou nastaveny“) ROM na `18423`–`18445` prečíta a zapíše CNTLB1
`12h` → `10h` a CNTLA1 zostane `64h`. SS klesne z ÷4 na ÷1, teda
6 144 000 / (10 · 16 · 1) = **38 400 Bd**, presne to, čo stroj ohlásil.
Model teda musí takt počítať z CNTLB1 pri každom zápise, nie raz pri boote.

**Všetkých šesť parametrov sériovej linky** (každý stlačený raz,
`kD0`…`kD5`, bajty `C4E4`–`C4E8`, zápis pri odchode na `18423`–`18445`):

- Shift+F1 **rýchlosť** („19200“…) — `C4E4`, CNTLB1 bity SS.
- Shift+F2 **dátové bity** („7“) — `C4E5` bit 2 (`0Ch` → `08h`),
  CNTLA1 MOD2.
- Shift+F3 **parita** („sudá“) — `C4E5` bit 1 zapína, bit 3 volí lichú
  (`08h` → `02h`), CNTLA1 MOD1 a CNTLB1 PEO.
- Shift+F4 **stop bity** („dva stop bity“) — `C4E5` bit 0 (`02h` → `03h`),
  CNTLA1 MOD0.
- Shift+F5 **riadenie toku** („DC znaky“, teda XON/XOFF) — `C4E6` `00h` →
  `01h`. **Len firmvér** (`C597`, 6.4), do registrov sa nepíše.
- Shift+F6 **emulácia terminálu** („VT 100“) — `C4E8` `00h` → `01h`.
  **Len firmvér**, do registrov sa nepíše.

Po tejto sérii zapísal CNTLA1 `64h` → `63h` (7 bitov, parita, 2 stop bity)
a CNTLB1 `12h` → `02h` (PEO = párna). Bity `C4E5` sedia s `modem_ctl_format`
v `DEVICES.10`. Štyri parametre teda patria UART-u a model ich musí brať
z CNTLA1/CNTLB1 — dĺžka znaku je štart + 7 alebo 8 dátových bitov +
prípadná parita + 1 alebo 2 stop bity, a pri 7 bitoch prejde len dolných
sedem. Dva sú čisto vec firmvéru a model sa o ne nestará.

**Celé cykly, overené proti vzorcu z dátového listu HD64180** (rýchlosť =
φ / (PS · DR · SS), φ = 6 144 000, PS bit 5 ÷10/÷30, DR bit 3 ÷16/÷64,
SS bity 2–0 ÷1…÷64, `111` je vonkajší takt). Rýchlosť cyklí 9600 → 19200
→ 38400 → 150 → 300 → 600 → 1200 → 2400 → 4800 a CNTLB1 (bez PEO) je
`02h`, `01h`, `00h`, `0Eh`, `0Dh`, `06h`, `05h`, `04h`, `03h` — každá
hodnota dá presne to, čo stroj povedal; 150 a 300 potrebujú DR ÷64, ktorý
pri 9600 nebolo vidno. PS ÷30 ROM nepoužíva nikde. Parita cyklí „sudá“
(CNTLA1 `66h`, PEO 0) → „lichá“ (`66h`, PEO 1) → „bez parity“ (`64h`).
Parametre sa teda dajú brať **z registrov vzorcom**, nie zo zoznamu hodnôt
firmvéru, a dá to správny výsledok pre každú kombináciu.

Pri tom sa znovu ukázalo to isté ako pri tlači: `k20` z nastavenia
**neodišiel** a ďalší kláves (`kC2`) sa v ňom zobral ako F3, modemová
parita („sudá“). Odišiel až text za ním. Medzerník ako hotový kód na
výzvach „ľubovoľný kláves“ nedôjde — patrí to k `ea4-7zw.5`.

Pripravenosť na vysielanie je
tá istá ako pri tlači (`184F2`: TDRE, `A8h` bit 2 v nule, `C595` bit 1);
DCD sa na ASCI1 nečíta.

**Protokol je XMODEM so súčtom, nie CRC.**

- Prijímač (`153EE`) začína NAK `15h`, `C` neposiela. 30 pokusov
  (`B=1Eh` na `153F6`) po 1,053 s (`158BB`: 100 × test prijatého bajtu).
  S aktívnym CTS vyjde „není odezva“ po 31,6 s; bez neho každý NAK najprv
  prepadne 65 536 ankami v `D4C2` (1,573 s), perióda je 2,626 s a 30 ×
  2,626 = **78,8 s** — stopky majiteľa.
- Vysielač (`15566`) pri čakaní nevysiela nič: 60 pokusov (`B=3Ch`) ×
  1,053 s = 63 s, s rečou okolo 66 s — stopky majiteľa. CTS pri čakaní
  nerozhoduje.
- Blok (`15586`): SOH `01h`, číslo, doplnok, 128 bajtov, súčet mod 256;
  výplň posledného bloku `1Ah`. ACK `06h` = ďalší blok, CAN `18h` alebo
  vypršanie (`DE=EA60h`) = „přijímač odpojen“, iné = opakovať. Koniec:
  EOT `04h` najviac päťkrát, každý s čakaním `DE=2710h` na ACK.
- Prijímač (`15443`–`15515`) potvrdí duplicitný blok ACK, chybu súčtu
  ohlási „chyba kontrolního součtu“ a pošle NAK, najviac päťkrát, potom
  CAN CAN; na ďalší blok čaká `DE=05DCh`, asi 15,8 s. Oneskorenie
  internetu mu teda vadiť nebude.

**Overené prenosom medzi dvoma strojmi v jednom procese:** TDR1 jedného do
RDR1 druhého a späť, CTS aktívne, bajt najskôr raz za 6400 cyklov.
`BIG.TXT` (1340 B, 11 blokov) aj `TEST.TXT` (96 B) prešli, `cmp` hlási
zhodu, obe strany povedali „provedeno“. Výmena pri `TEST.TXT`: prijímač
`15` v 7,71, 8,77, 9,82 a 10,87 s; vysielač `01 01 FE 41 68 6F 6A …`,
výplň `1A`, súčet `C8`; prijímač `06`; vysielač `04`; prijímač `06`.

**Mluvící terminál** počúva na ASCI1 a číta, čo príde („AHOJ“ povedal
„AHOJ“, CR „.“). Napísané klávesy **neodosiela** (TDR1 zostal nedotknutý).
Escape ako scancode `s01` vráti do „komunikace“.

**Čo z toho plynie pre model príjmu** (dnes RDR vracia 0 a STAT nemá
RDRF):

- STAT1 bit 7 RDRF, zhodí ho čítanie RDR1. Obsluha testuje RDRF, OVRN, PE
  a FE naraz (`AND F0h`) a pri chybe zhodí EFR (CNTLA bit 3) a bajt zahodí.
- Bajt sa doručuje len pri zapnutom RE (CNTLA1 bit 6).
- Prerušenie ASCI1 pri RDRF a RIE (STAT1 = `08h` z bootu), priorita pod
  CSI/O. Vektor: I=`C1h`, IL=`80h`, slot `C190` → RAM `CD55` → `D40F`
  (CBR=`10h`) → `JP E021`, obsluha na `1E021`.
- Kruhový buffer 128 B na `C59A`, zapisovací index `C598`, čítací
  `C599`, príznaky `C595`, čakajúci XOFF `C596`, XON/XOFF `C597`. RTS1
  zdvíha pri aspoň `7Ch` bajtoch (6.4); počas prenosov sa nepohol.
- Vysielacie prerušenie netreba — TIE sa nezapína, zápis na `0905h`
  mieri mimo STAT1 (6.3).

V prototype TDRE nikdy neklesne, takže blok odíde za asi 30 ms namiesto
137 ms pri 9600 Bd; prenosu to neprekážalo, model v repozitári má takt
držať.

**Otvorené:** modemová cesta cez ASCI0; prečo reč terminálu chodí
oneskorene; prečo meno napísané po omylom otvorenom „adresáři disku“
(`D3h`) odišlo na TDR1 (`45 53 54 2E 54 58 54 0D`); prijímač pri preplnení
buffra a pri prerušenom spojení. Práca: epic `ea4-7zw`, zvyšky
v `ea4-7zw.5`.

**Model v kóde, 29. 9. 2026 (`ea4-7zw.1`).** ASCI1 je teraz zariadenie:
`SerialLink` (`src/serial_link.h`) je druhý koniec kábla — CTS, RTS, znaky
oboma smermi — a `EurekaMachine::SetSerialLink` ho zapojí. Vysielač je
dvojito bufrovaný ako na čipe, TDRE je dole po čas znaku a znak dostane
partner až po ňom; čas znaku sa počíta pri každom znaku z CNTLA1 a CNTLB1
vzorcom vyššie, takže nastavenie v Komunikácii platí hneď. Príjem nastaví
RDRF (čítanie RDR1 ho zhodí) len pri zapnutom RE, jeden znak za čas znaku,
a vyvolá prerušenie na `IL|10h`. Pri 7 dátových bitoch prejde v oboch
smeroch len dolných sedem. Bez kábla je CTS neaktívne ako doteraz.

Zámerne **nie je**: parita a chyby rámca (nesúlad parametrov dvoch koncov
sa neemuluje, obe strany emulovaného kábla sa zhodnú), pretečenie
(znak sa od partnera berie až pri voľnom RDR, takže kábel nestratí nič —
firmvér RDR vyprázdňuje pri každom prerušení a RTS zhodí pri plnom buffri),
CTS1E v STAT1 (ROM ho nezapína) a kanál 0. Okno doň zatiaľ nič nezapája;
drží ho len `integration_test tlac` a `kabel` (overené mutáciou, viď
`tests/README.md`). Ďalší krok je kábel cez TCP, `ea4-7zw.4`.

**Kábel cez TCP, 1. 10. 2026 (`ea4-7zw.4`).** Veta „okno doň zatiaľ nič
nezapája“ už neplatí: `EmulatorThread` zapojí do zásuvky `TcpLink`
(`src/tcp_link.*`) a ovláda sa z ponuky **Stroj → Sériový kábel** (čakať na
porte, predvolene 4161, alebo sa pripojiť na adresu). Rozhodnuté s majiteľom
v poznámkach beadu: posledný port a adresa sa pamätajú v `nastavenia.txt`
(`kabel-port=`, `kabel-adresa=`), sám sa nepripája nikdy; spojenie a strata sú
štyri stúpajúce a štyri klesajúce tóny hostiteľa a stav v titulku, bez
`MessageBox` — ten je len pri zlyhanom pripojení, ktoré si používateľ vyžiadal.

Na drôte je RTS v tom istom prúde ako dáta (`FF 00`/`FF 01`, `FF FF` je bajt
`FFh`), takže zmena RTS nepredbehne bajt poslaný pred ňou. Každý stroj beží
v reálnom čase a socket nič netaktuje: vysielajúci stroj už znaky rozostupuje
časom znaku a prijímajúci ich berie, keď má voľný RDR. Čakajúca strana po
strate čaká ďalej, pripájajúca sa nepripája znova, tretí emulátor sa odmietne.
`Close()` vyhľadávanie mena ruší (`GetAddrInfoExCancel`), lebo ho volá okno.
Drží to `link_test` (bajty, RTS, strata, odmietnutie, adresa) a druhá polovica
`integration_test kabel` (XMODEM cez dva `TcpLink` na `127.0.0.1`, overené
mutáciou). Skúška dvoch okien rukou zostáva na majiteľovi.

**Kábel do COM portu hostiteľa, 2. 10. 2026 (`ea4-7zw.3`).** Do zásuvky sa
dá namiesto `TcpLink` zastrčiť `ComLink` (`src/com_link.*`), ponuka **Stroj →
Sériový kábel → Pripojiť na COM port…**. Stroj je od toho dňa zapojený do
`SerialSocket` (`src/serial_socket.h`) a kábel sa vymieňa v nej; zásuvka si
pamätá RTS a formát, lebo stroj ich hlási len pri zmene. Formát linky stroj
odvodzuje z CNTLA1/CNTLB1 (`SetLineFormat`, rýchlosť `kCpuHz / Asci1BitCycles`)
a skutočný port si z neho robí štart, paritu a stop bity — veta vyššie, že
parita sa neemuluje, platí pre emulovaný kábel ďalej, pre COM port ju robí
UART hostiteľa. Tok neriadi ovládač: RTS stroja ide na vodič cez
`EscapeCommFunction`, CTS sa sleduje cez `WaitCommEvent`, DTR je hore, kým je
port otvorený. Pri štarte firmvér zapisuje CNTLA1 dvakrát (najprv 7 bitov),
takže port dostane formát o raz viac — neškodné, odmerané v `tlac`.

Bez hardvéru overené na dvojici com0com COM8 ↔ COM9 (bead má postup):
`com_test` (bajty, RTS → CTS, odmietnutie portu, nečinné vlákno) a variant
`com=` v `integration_test kabel` (XMODEM medzi dvoma strojmi, okolo 6 s),
oba len s `EA4_COM_PAIR`. **Neoverené:** strata portu (vytiahnutý USB adaptér
— com0com sa bez správcu odpojiť nedá), či ovládač formát naozaj použije
(com0com bez `EmuBR=yes` posiela bajty, ako prišli) a skutočná tlačiareň či
Eureka na druhom konci. Skúška dvoch okien rukou zostáva na majiteľovi.

### 6.54 Zvuk disketovej mechaniky — krok 1: stroj hlási, čo robí mechanika

Prianie majiteľa (1. 10. 2026): počuť mechaniku tak ako na skutočnom stroji —
kroky hlavičky, presuny, točenie diskety — a nakoniec aj so skutočným
časovaním, teda s čakaním na disketu. Ide sa postupne, od najmenšieho
kompromisu k najvernejšiemu: (1) stroj hlási udalosti mechaniky bez zmeny
správania, (2) syntetizovaný zvuk ako kulisa s vlastnou hlasitosťou
a vypínačom, (3) ladenie zvukov podľa sluchu majiteľa, (4) voliteľné skutočné
časovanie radiča. Nahrávky nemáme; zvuky sa budú **syntetizovať**, lebo
nahrávky tretích strán by do zverejneného stromu nepatrili.

**Prečo dve cesty.** Bežné čítanie a zápis súborov radič vôbec nevidí —
BIOS 13 a 14 vybavuje `InterceptBios` sám. Radičom ide len formátovanie,
`fdc_ctl_disk_test` (verify) a `fdc_ctl_disk_in`. Udalosti preto hlásia obe
cesty jedným slovníkom mechaniky (`EurekaMachine::DriveEvent`: presun, čítanie,
zápis, formátovanie, s časom v cykloch), nie príkazmi radiča.

**Hlavička je vlastný stav, nie `fdcTrack_`.** Register stopy je to, čo si
myslí radič, a za obídením BIOS-u zostáva stáť. Poloha hlavičky
(`headCylinder_`) sa hýbe aj pri kroku bez príznaku update, Seek ide na cieľ
a nie o rozdiel voči registru, Restore na nulu (na nule krok nie je, TR00 je
už aktívne), cesta BIOS-u na `stopa / 2` (logická stopa je cylinder × 2 +
strana). Hostiteľ nič z toho nečíta, správanie stroja sa nemení.

**Čip je WD1772-02** (`SERVICE.3`, U14) a rýchlosť kroku r1r0 je vo firmvéri
vždy `00`, teda 6 ms na krok: `fdc_home`, `fdc_seek` a `fdc_stepin`
v `SYSEQU.LIB` ju nenastavujú. Udalosť nesie r1r0 surovo
(`hw::kFdcStepRate`), prevod na milisekundy patrí jednému miestu v kroku 2.

**Zmerané sondou** (token `mechanika`):

- **Formátovanie** nenaformátovanej diskety: na každom cylindri Write Track
  na oboch stranách, za každým desať čítaní (overenie) a medzi cylindrami
  jeden Step In o jeden cylinder dnu. Firmvér formátuje **81 cylindrov**
  (0 až 80) a hlavička skončí na **81**; späť na nulu ide až pri ďalšom
  prístupe. Na nenaformátovanej diskete sa stroj pýta len raz — „disk je už
  naformátován“ nepríde. Spolu 162 formátovaní, 163 čítaní, 81 presunov.
- **Kontrola „už naformátován“** na naformátovanej diskete je jediné verify
  na cylindri 0, hlavička sa nepohne. Hlási sa ako čítanie, lebo radič pri
  ňom číta hlavičku sektora.
- **Načítanie programu** (`Shift+F7`, `READ`): adresár na cylindri 0,
  dáta na 1 a 2, návrat na 0 a znova na 2 — 196 čítaní cez BIOS.
- **`F8`** (adresár): 65 čítaní, všetky na cylindri 0.

**Časovanie je teraz okamžité.** Celé formátovanie trvá v emulátore asi
milión cyklov, desatinu sekundy; na skutočnom stroji je to rádovo minúta
(otáčka 200 ms na stopu aj s overením). Zvuk v kroku 2 preto pôjde ako kulisa
za strojom, verné tempo prinesie až krok 4.

**Opravené pri kroku 2a:** „desatina sekundy“ bola zle prepočítaná. Takt
je 6,144 MHz (`kCpuHz`), takže milión cyklov je asi 0,16 s a zmeraných asi
0,9 M cyklov formátovania asi 0,15 s.

**Drží to** `integration_test format` (`CheckFormatMovedTheHead`: formátovanie
hlásené na každej stope 0–79/0–1, každý presun presne o jeden dnu, aspoň 79
presunov) a `wp` (načítanie `READ.COM`: aspoň 150 čítaní a presun z cylindra
0 von). Overené mutáciou: krok bez pohybu hlavičky zhodí `format`, čítanie
BIOS-u bez presunu zhodí `wp`. `wp` bez manuálu nebeží, takže cestu BIOS-u
vtedy nedrží nič.

#### Krok 2a: syntetizovaný zvuk, zatiaľ len v sonde (1. 10. 2026, `ea4-tvd.2`)

Aby majiteľ počul zvuk skôr, než sa siahne na okno, je krok 2 rozdelený:
2a je `src/drive_sound.*` a token sondy `wavm:SUBOR`, 2b zapojenie do
emulátora s vypínačom podľa toho, čo majiteľ na nahrávke povie.

**Udalosť nesie veľkosť prenosu** (`DriveEvent::bytes`): záznam BIOS-u 128 B,
sektor radiča 512, verify a Read Address 6 (`hw::kIdFieldBytes`), Write
Track a Read Track celá surová stopa, 6250 B (`hw::kRawTrackBytes`). Bez nej
by jeden čas na udalosť bol na jednej z ciest štyrikrát zle.

**Čo sa syntetizuje** (`DriveSound`, čisté C++ bez hostiteľa):

- **Krok hlavičky** — jedno cvaknutie, 12 ms: tri tlmené rezonancie (1800,
  650 a 3900 Hz) a krátky výbuch šumu, každý krok trochu inak silný. Presun
  je rad krokov po 6 ms (r1r0 = 00 na WD1772), takže dlhý presun bzučí.
- **Točenie** — šum v pásme okolo 380 Hz, modulovaný raz za otáčku (5 Hz),
  a slabé pískanie motora, oboje podľa rýchlosti vretena; roztočenie
  a dobeh majú zotrvačnosť.
- **Čas práce** — prenos trvá svoj podiel otáčky (200 ms na 6250 B), po
  presune sa čaká v priemere pol otáčky na sektor. Motor sa po príkaze
  roztáča 6 otáčok (1,2 s) a vypne sa 9 otáčok (1,8 s) po poslednej práci;
  obe čísla sú správanie WD1772 s príznakom h v nule, ktorý firmvér nikdy
  nenastavuje.
- **Mechanika nepracuje, kým hrá DAC.** Majiteľ si pamätá zo skutočného
  stroja (1. 10. 2026): počas reči aj inej hry na DAC disketa stála a len
  motor dobiehal; keď reč skončila dosť skoro, alebo ju používateľ prerušil
  Shiftom, disketa sa rozbehla bez roztáčania. Jeden procesor obsluhuje oboje.
  Model: práca nezačne, kým výstup stroja neutíchne aspoň na 50 ms (prah 64);
  motor medzitým dobieha a po 1,8 s sa zastaví.
- **Motor nasleduje činnosť, nie `pol_disk`.** Je to predpoklad, nie meranie
  (pozri Otvorené).

Šum má pevné semienko, tá istá sekvencia dá bajtovo ten istý WAV (overené).
Hladiny sú prvý odhad na ladenie v kroku 3: na nahrávke načítania `READ` má
reč špičky 20 000 – 30 000, cvaknutia okolo 7 000 (asi o 10 dB nižšie)
a točenie efektívnu hodnotu okolo 180 proti 5 000 pri reči (asi −29 dB).
Načítanie dá 5,8 s stroja a 12,3 s spolu, formátovanie 6,8 s stroja a 79 s
spolu — mechanika hrá ešte vyše minúty po „formátování skončeno“, čo je
kompromis kulisy, nie chyba.

**Ladenie s majiteľom, 1. 10. 2026 — popis točenia a kroku vyššie už
neplatí.** Päť kôl nahrávok `nacitanie-N.wav` a `formatovanie-N.wav`:

- Šum s hlbokým vlnením raz za otáčku znel pri formátovaní „ako vlak“;
  stíšený o 12 dB „ako veľký pevný disk alebo osempalcová mechanika bez
  krytu“. Majiteľ: na pozadí bolo vždy **vrčanie motorčeka**, šum diskety
  v obale bolo počuť len pri poškodenej diskete alebo uvoľnenom okienku.
  Točenie je preto teraz pílovitý tón **140 Hz so šiestimi harmonickými**,
  výška nasleduje rýchlosť vretena (rozvrčí sa a dovrčí), jemné vlnenie raz
  za otáčku; šum zostal len ako stopa (0,002). Po zosilnení o 6 dB má
  samotné točenie efektívnu hodnotu okolo 92.
- Krok s rezonanciami 1800 a 3900 Hz znel ako tikanie hlavičky pevného
  disku; teraz 420, 1100 a 2600 Hz, 20 ms, menej šumu.
- „Pozadie pri formátovaní silnie“ — v súbore nie: efektívna hodnota
  pozadia 43 – 44 po celý čas. Pripísané automatickému vyrovnávaniu
  hlasitosti pri prehrávaní; majiteľ odvtedy počúva iným prehrávačom.
- **Roztočenie motora po prerušení reči pred formátovaním majiteľ označil
  za dokonalé.** Pravidlo „mechanika stojí, kým hrá DAC“ teda sedí s jeho
  pamäťou.

**Prvé točenie si treba pamätať — „poškodená disketa“.** Majiteľ (1. 10.
2026): šum z prvej verzie znel ako disketa, ktorá sa v obale drhne, a mohol
by sa pre zábavu primiešať, napríklad náhodne pri jednej z desiatich
vložených diskiet. Parametre tej verzie, keďže v kóde sú už iné: šum
(xorshift32) cez pásmovú priepusť RBJ 380 Hz, Q 0,8, úroveň **0,05** plnej
škály, vlnenie raz za otáčku `0,4 + 0,6 · (0,5 + 0,5 · sin)`, k tomu
pískanie 420 Hz na 0,006; všetko násobené rýchlosťou vretena. Eviduje to
`ea4-tvd.5`.

**Nahrávky namiesto syntézy (pokus, 1. 10. 2026).** Syntéza majiteľa
neuspokojila, z voľne licencovaných nahrávok sa mu priblížili dve:

- **Flopster** (Shiru, mechanika NEC FD1231H, vzorky pod **CC-BY**):
  `spindle.wav` je vrčanie, ktoré majiteľ označil za výborné, a nesie
  značky slučky (`smpl`: 48707 – 181012 pri 44,1 kHz), takže sa delí na
  rozbeh 1,10 s, slučku 3,00 s a dobeh 0,50 s; `step_00` až `step_79` sú
  kroky na každý cylinder zvlášť.
- **BigSoundBank** 1396 „Floppy disk (3.5"), reading“ (**CC0**): úsek
  4,5 – 8 s je to „hrabanie“, ktoré si majiteľ pamätá pri načítaní
  dlhších programov. Rozbor: nárazy 40 – 240 ms, vnútri rad krokov asi po
  8 ms — teda rýchle presuny hlavičky cez mnoho cylindrov. Dlhý rovnomerný
  úsek 8 – 23 s to **nie je**.

`DriveSound::LoadSamples` berie priečinok so súbormi `motor-rozbeh`,
`motor-slucka`, `motor-dobeh`, `krok-00` … `krok-79` a `presun` (48 kHz,
mono, 16 bit; iné odmietne). Jeden krok hrá vzorku daného cylindra, presun
o viac cylindrov hrá `presun` tak dlho, koľko krokov trvá, a dozvoní 15 ms.
Motor: rozbeh prejde do slučky, vypnutie do dobehu, zmena inde sa prelína
10 ms; motor zachytený ešte v dobehu ide rovno do slučky. Všetko jedným
ziskom 0,25. Sonda ich načíta z `EA4_ZVUKY_MECHANIKY`; bez nej hrá syntéza.
Vzorky zatiaľ ležia mimo stromu (`%TEMP%\ea4-zvuk\vzory\eureka-test`);
kam patria a ako sa uvedie autor, sa rozhodne v 2b.

**Zvolená sada, verzia 8 (1. – 2. 10. 2026) — odsek vyššie už neplatí
v dvoch veciach:** kroky nie sú z Flopsteru po cylindroch a slučka motora
nie je surová. Majiteľovi Flopster vo verzii 7 „klapal ako ochodená
disketa“ a hrabanie v nahrávke načítania nepočul (`READ` leží na začiatku
diskety, presuny sú o 1 – 2 cylindre, hrabanie teda trvá ~12 ms).
Verziu 8 prijal: „hrabanie je úchvatné, ale kroky tiež“; zvuky sú
podľa neho hlučnejšie a tvrdšie, než mala Eureka — jej mechanika bola
jemnejšia —, ale **radšej verná nahrávka jednej mechaniky než
upravovaná**. Majiteľ je v kontakte s niekým, kto by mohol nahrať
skutočnú mechaniku Eureky; sada sa potom len vymení.

Recept, z ktorého sa sada dá zopakovať (priečinok `eureka-test-2`, 48 kHz):

- **Motor** — Flopster `spindle.wav` cez `lowpass=f=1500,acompressor=
  threshold=0.05:ratio=8:attack=0.1:release=20:makeup=1` (ffmpeg), až
  potom rozdelený podľa značiek slučky na `motor-rozbeh` (0 – 1,104467 s),
  `motor-slucka` (do 4,104580 s) a `motor-dobeh`. Klapanie je zhluk štyroch
  ťuknutí raz za otáčku (200 ms); úprava ho zníži zo 4,2× na 1,7× nad
  bežnú úroveň. Majiteľ vybral z troch ukážok túto (B). `adeclick` na tie
  dlhé ťuknutia nezaberie — výsledok bol bajtovo rovnaký ako originál.
  Surovú slučku si treba nechať pre „opotrebovanú“ disketu (`ea4-tvd.5`).
- **Kroky** — Wikimedia Commons `Floppy drive sounds.ogg` (AlepouTheFox,
  **CC0**), kde sa od 5,5 s do 15 s opakuje jeden krok presne každých
  1,199 s. Krok je len ~12 dB nad šumom točiacej sa diskety a trvá ~40 ms;
  vystrihnutý sám znel ako ďalší šum, a afftdn (ffmpeg) ho od šumu
  neoddelil. `tools/drive_steps.py commons.wav krok 7.0 7.6 6.730 9.125
  12.722` šum odčíta po frekvenciách (profil z 7,0 – 7,6 s) — o ~20 dB,
  krok ostane. Tri zábery `krok-1` až `krok-3` sa striedajú.
- **Hrabanie** — BigSoundBank 1396 (**CC0**), úseky 4,88 – 5,13 s
  a 7,22 – 7,52 s spojené `acrossfade=d=0.02` do `presun.wav` (0,53 s).
- Zisk 0,25 pre všetko.

**Ako hrabanie počuť v sonde.** Po formátovaní stojí hlavička na cylindri
81; prvý kláves len opustí formátovanie („ahoj“), druhý sa stratí počas
znelky hlavného menu. Funguje `... ?skonceno . kD6 . spin:6000000 . kD6
?programu READ~ . .` — `mechanika` potom ukáže `presun 81 -> 0`. Samotné
`F8` (adresár) disketu nečíta, kým sa v aplikácii nestlačí ďalší kláves.
V nahrávke `navrat-hlavicky-8.wav` je hrabanie až po reči (~25,9 s), lebo
mechanika stojí, kým hrá DAC, a stroj disketu prečíta okamžite — súbeh
hrabania s načítaním, ako si ho majiteľ pamätá, prinesie až krok 4.

Vlastný test 2a nemá; plánovanie by mal pribiť test bez ROM v kroku 2b.
Vypnutý stroj nevyrába zvuk, takže zvuk mechaniky by s ním zamrzol — rieši
sa v 2b.

#### Krok 2b: zvuk v emulátore (2. 10. 2026, `ea4-tvd.2`)

Obe vety tesne nad týmto nadpisom už platia len ako história: test je
(`drive_sound_test`) a vypnutý stroj zvuk mechaniky nezamrazí. Neplatí ani
„vzorky zatiaľ ležia mimo stromu“ z odseku o nahrávkach — sada verzie 8 je
v `src/res/zvuky-mechaniky` a v EXE.

Rozhodnuté s majiteľom: **sada ako zdroj EXE, možnosť vlastného priečinka,
predvolene vypnuté** (keby mal autor upstreamu iný názor, mení sa jedno
slovo v `settings.cpp`).

- **Kde sú zvuky.** Sedem WAV v `src/res/zvuky-mechaniky` (536 kB, EXE
  narástlo o pol megabajtu) s `PUVOD.md` — pôvod a licencie, CC BY pre motor
  z Flopsteru vyžaduje uviesť autora aj zmeny; uvedené aj v README
  (Licencie). V `eureka.rc` ako pomenované RCDATA (`MOTOR_ROZBEH`… `KROK_3`):
  meno je kmeň súboru veľkými písmenami s `_` namiesto `-`, takže zoznam mien
  je pre EXE aj vlastný priečinok jeden. `*.wav binary` v `.gitattributes`.
  `Makefile` má WAV ako prerekvizity `eureka_res.o`, lebo `.d` súbory ich
  nesledujú.
- **Načítanie** (`LoadDriveSound` v `main.cpp`, pred štartom vlákna):
  vlastný priečinok `zvuky-mechaniky` vedľa `nastavenia.txt`
  (`Settings::DriveSoundsDirectory`), inak zdroje EXE. `DriveSound` sa učí
  sadu cez `Fetch` (kmeň → bajty WAV), takže zostáva bez hostiteľa. Priečinok,
  ktorý existuje a nenačíta sa, ohlási `Warn` s dôvodom a hrajú vstavané —
  inak by vyzeral presne ako úspech. Hlási sa len so zapnutým zvukom.
- **Nastavenie** `zvuk-mechaniky=`, len `1` zapína (ako `rozsirena-ram`),
  v Nastaveniach skupina „Zvuk“ s políčkom „Zvuk disketovej &mechaniky“,
  ohraničená `WS_GROUP` ako ostatné (6.27). Platí hneď (`PostSetDriveSound`).
- **Vlákno.** Zvuk mechaniky ide pod vzorky stroja ešte pred `Submit`, takže
  ladenie latencie vidí jeden prúd. Udalosti sa berú vždy, aj pri vypnutom
  zvuku. Zapnutie začína od čistej mechaniky (kópia nehranej predlohy), takže
  po vypnutí nedohráva stará fronta. Pri **vypnutom stroji** stroj nedáva
  vzorky vôbec; vlákno vtedy dorobí ticho do zásoby zariadenia (22 ms)
  a `DriveSound::Continue` v ňom mechaniku dohrá. `Mix` potom čas mechaniky
  nikdy nevráti dozadu.
- **Overené.** Na hotovom EXE sú všetky reťazce v UTF-16 a všetkých sedem
  zdrojov; pokusný program mimo repozitára načítal sadu zo zdrojov hotového
  EXE (`LoadLibraryEx` ako dáta) cez tú istú cestu ako `main.cpp` — 7 súborov,
  bez chyby — a zahral z nej presun. `settings_test` drží kľúč (mutácia
  `== L"1"` → `!= L"0"` ho zhodí), `drive_sound_test` správanie (tri mutácie).
  Klávesové kruhy v dialógu (`IsDialogMessage`) **merané neboli**; skupina
  má rovnakú stavbu ako tri nad ňou.
- **Neoverené rukou:** v bežiacom okne zvuk zatiaľ nikto nepočul. Je na
  majiteľovi.

  *Doplnené 3. 10. 2026:* majiteľ zvuk v okne počul — „hodně dobrý“, ako
  imitácia mechaniky veľmi vydarený. **Vydávať sa to nemá, kým nebude
  časovanie (krok 4):** veľký súbor sa načíta okamžite, hlas to oznámi
  hneď a mechanika potom ešte hrá — to je podľa majiteľa mätúce. Práca
  na zvuku mechaniky žije vo vlastnej vetve `zvuk-mechaniky`; `main`
  zostáva na kóde upstreamu a pull request príde, až bude hotová.

#### Krok 4: skutočné časovanie — rozhodnuté 3. 10. 2026 (`ea4-tvd.4`)

**Prečo ovládač z ROM a nie odhad.** `A4DOS.6` (r. 77 – 86): štandardná
Eureka drží v pamäti posledný 512-bajtový sektor (ďalšie záznamy z neho sú
okamžite) a celú stopu prečíta **najmenej za tri otáčky**; „Advanced
English“ s AUO za jednu. `BIOS 15` (`bios_sectran`) na Eureke nerobí nič
(`BIOS.9`) — prekladanie teda dáva poradie sektorov, ktoré zapíše
formátovanie, a to, či ovládač stihne požiadať o ďalší sektor skôr, než
prejde pod hlavičkou. Model, ktorý tempo spočíta sám, by to všetko musel
uhádnuť; ovládač z ROM nad časovaným radičom to urobí sám.

Rozhodnutia majiteľa:

- **Cesta:** skutočný ovládač z ROM (bez `InterceptBios` pre disk) nad
  časovaným WD1772 — otáčka 1 228 800 cyklov, index raz za otáčku, sektory
  v poradí z formátovania, krok 6 ms, roztočenie 6 otáčok, prenos ~32 µs na
  bajt.
- **Jedna voľba, nie dve.** „Buď rýchla Eureka bez zvuku, alebo všetko podľa
  reálu, so zvukom aj pomalosťou; všetko medzi tým je prinajmenšom divné.“
  Dnešné políčko „Zvuk disketovej mechaniky“ sa v 4c zmení na voľbu vernej
  mechaniky, ktorá zapne oboje. Zvuk ako kulisa za rýchlym strojom potom
  zanikne.
- **Testy:** bežná sada zostáva rýchla so skratkou; skutočné časovanie
  dostane vlastné kontroly.

Poradie: **4a** skutočný ovládač bez časovania — vypínateľná skratka a celá
sada aj bez nej (overí čítanie, zápis, strany, kopírovanie cez ROM);
**4b** časovaný radič; **4c** zvuk podľa skutočného času a jedna voľba.

#### Krok 4a: ovládač z ROM bez skratky (3. 10. 2026)

`EurekaMachine::SetBiosDiskBypass(false)` pustí všetky diskové volania BIOS-u
(8, 10 – 14, 16) do ROM naraz; predvolene je skratka zapnutá. Testy a sonda
ju vypnú premennou **`EA4_BEZ_SKRATKY`** (`SetDefaultBiosDiskBypass` pre
každý nový stroj). **Celá sada prejde oboma cestami, 24 z 24.** Čo sa cestou
ukázalo:

- **Ovládač z ROM prekladá sektory sám, po troch.** Logický 512-bajtový
  sektor *k* (záznamy 4k – 4k+3) leží vo fyzickom **(3k + 1) mod 10 + 1**,
  teda 0 – 9 na 2, 5, 8, 1, 4, 7, 10, 3, 6, 9. Zmerané dočasným výpisom
  `bios_settrk`/`bios_setsec` vedľa príkazov radiča; logická stopa *t* je
  cylinder t/2, strana t mod 2. To je tých „najmenej tri otáčky na stopu“
  z `A4DOS.6`. Obraz to nepoznal, ovládač čítal všetko z cudzieho miesta
  a **nenačítal sa ani jeden program** („v programe 0,00 s“ po 291 s).
  Oprava: `SectorOffset` vo `virtual_disk.cpp` — obraz zostáva v logickom
  poradí (skratka, import a export sa nemenia), len pohľad radiča ide cez
  prekladanie. Drží to `disk_test` (adresár je fyzický sektor 2; mutácia na
  bez prekladania zhodí 22 kontrol).
- **Sektory číslované od nuly** — `ea4-ary` rozhodnutý, viď 6.12.
- **Ovládač číta fyzický sektor znova pre každý 128-bajtový záznam** a medzi
  skupinami čítaní čaká vo vlastnej slučke na `19CD9` (~3,8 M cyklov, 0,6 s).
  `READ.COM` cez ROM: 196 čítaní BIOS-u ako so skratkou, ale 19,4 s času
  stroja namiesto ~1 s — a to radič ešte nečasuje.
- **Pred každým príkazom radiču zapíše firmvér `ADh` do DAC** (`OUT (88h),A`
  na `19A01`). Pre zvuk mechaniky (4c) to treba vyšetriť — môže to byť
  zámerné cvaknutie.
  *Doplnené 4. 10. 2026: neplatí, cvaknutie to nie je.* Vysvetlenie stálo
  celý čas v `hardware-map.md` (Poznámky pre emulátor): `ADh` je prah
  komparátora na stráženie batérie počas diskovej operácie. Kód to potvrdzuje
  — čakacia slučka na `19A13` číta `A8h` bit 1 (`vm2_mask`). Výstup stroja
  počas načítania cez ovládač z ROM je nula (`wav:`), takže ani v emulátore to
  počuť nie je.
- **Prázdna mechanika:** Read/Write Sector bez média zostávajú BUSY
  (6.30 dovetok); `hlaseni` prejde oboma cestami.
- **Testy čakali na ticho.** `com`, `bas`, `wp` a `trap` končili pri prvom
  tichu konzoly, ktoré ovládač z ROM má uprostred načítania. Teraz čakajú na
  výsledok („Read which file?“, „ahoj“, a `bas` posiela RUN, až keď firmvér po
  LOAD znova čaká na kláves — cez `EurekaSession::WaitingForKey`). Stropy
  inštrukcií sú vyššie, so skratkou bežia rovnako rýchlo ako predtým.
  `debug_bios_reads` počíta aj čítania cez ROM (na stube, raz).
- **Mimo zadania, nahlásené:** v režime `bas` na testovacej diskete
  **chýba `BEEP.BAS`** — `run-tests` kopíruje len `READ.COM`. `LOAD` končí
  „soubor nelze najít, chyba 21“, RUN „chyba 26“, a test napriek tomu
  prechádza (oboma cestami rovnako). Majiteľ ho má v
  `D:\eureka\Diskety\basapl2\beep.bas`.
- **Do budúcna (majiteľ, mimo tejto vetvy):** načítanie obrazov diskety
  v surovom fyzickom poradí (2, 5, 8, …) — prekladanie v `SectorOffset` je
  presne to, čo na to bude treba.

**Dve vety vyššie už neplatia (3. 10. 2026, krok 4b):** „ovládač číta
fyzický sektor znova pre každý záznam“ a „19,4 s“. Obe boli chyba modelu,
nie firmvéru — majiteľ to tušil: firmvér drží posledný sektor v RAM
a z mechaniky číta, až keď mu záznamy v ňom dôjdu. Viď nižšie.

#### Krok 4b, prvá časť: motor beží 9 otáčok (3. 10. 2026)

Kto čakal: dočasný výpis na vstupe do čakacích rutín `192E4`/`192EC`
(logicky `E2E4`/`E2EC`, B = počet jednotiek) pri načítaní `READ.COM` cez
ROM ukázal **23 × 300 jednotiek z `EA9F` a 23 × 300 z `EAAE`** — takmer celých
19,4 s. Je to **zapnutie mechaniky** (`19A84`, logicky `EA84`): keď je
`pol_disk` (kópia `C43Ah` bit 0) už zapnutý, vráti sa hneď; inak odpojí
výber, čaká 300, zapne `pol_disk`, čaká 300 a vyberie mechaniku.

Kto vypína: **šetrič na `1D0D4`** — keď mechanika nepracuje (`C8DFh` = 0)
a je napájaná, prečíta stav radiča a pri **bite 7 (motor beží)** ju nechá
(`JP M`), inak vypne `pol_disk` aj výber. WD1772 drží motor 9 indexových
impulzov (1,8 s) po poslednom príkaze a celý ten čas hlási bit 7 — model
ho nehlásil nikdy, takže šetrič vypínal mechaniku po každom čítaní,
každé ďalšie ju 0,6 s zapínalo a posledný sektor v pamäti sa zahodil.

Oprava: každý príkaz okrem Force Interrupt nastaví `fdcMotorUntil_` na
9 otáčok (`kFdcMotorRun`, 11 059 200 cyklov) a čítanie stavu pridá bit 7,
kým neuplynie. Výsledok cez ROM: **`READ.COM` za 2,09 s** stroja a **52
čítaní sektora** (196 záznamov / 4) namiesto 327. Otáčanie diskety ešte
v čase nie je — to je zvyšok 4b. Kontrola `wp` z kroku 1 rátala udalosti
čítania (≥ 150 záznamov) a cez ROM ich je 52 sektorov; počíta sa teraz
v bajtoch (≥ 16 KiB). Sada 24/24 oboma cestami. **Samotný bit motora zatiaľ
žiadny test nedrží** — jeho vypnutie by sadu iba spomalilo; patrí to ku
kontrolám časovania vo zvyšku 4b.

*Doplnené 4. 10. 2026:* bit motora už drží režim `dc` (nižšie).

#### Krok 4b: disketa sa otáča (4. 10. 2026)

**Rozloženie stopy, zmerané** dočasným výpisom identifikačných polí
z dát, ktoré formátovanie posiela do Write Track (značka `F5 F5 F5 FE`, za ňou
C H R N): na každej stope sú sektory **1 až 10 za sebou, bez prekladania**,
identifikačné pole sektora *n* na bajte **151 + 607 (n − 1)** zo 6250. Prekladanie
po troch je teda len v ovládači (krok 4a).

**Model** (`machine.cpp`): s vypnutou skratkou (`FdcTimed`) príkaz v
`StartFdcCommand` len nastaví BUSY a spočíta okamih, keď by WD1772 skončil
(`FdcCommandTime`); `Step` ho potom vykoná doterajším kódom
(`ExecuteFdcCommand`) aj s DMA, INTRQ a udalosťami mechaniky — tie tak majú
skutočný čas. Čo sa počíta:

- otáčka 1 228 800 cyklov (300 ot/min), poloha disku = `cycles_` mod otáčka;
- **roztočenie 6 otáčok**, keď motor stál a príznak h je nula
  (`kFdcFlagNoSpinUp`; firmvér ho nenastavuje nikdy);
- kroky 6 / 12 / 2 / 3 ms podľa r1r0, overenie (verify) 15 ms usadenie
  a najbližšie identifikačné pole; pri type II bit 2 (E) 15 ms;
- čítanie a zápis sektora: čakanie, kým jeho identifikačné pole príde pod
  hlavičku, a 558 bajtov ID, medzery a dát;
- Read Address najbližšie ID; Read/Write Track od indexu jednu otáčku;
- **index raz za otáčku** (~125 bajtov) v stave po type I; predtým svietil
  stále. `fdc_ctl_disk_in` (19834) naň čaká ~240 ms, o niečo viac než otáčku,
  takže firmvér počíta presne s týmto;
- Force Interrupt a prázdna mechanika sú hneď ako predtým.

**Výsledky cez ovládač z ROM:** `READ.COM` za **6,33 s** stroja (bez otáčania
2,09 s), formátovanie celej diskety **52,8 s**. Sada 24/24 oboma cestami.
Drží to nová kontrola v režime **`dc`** (`CheckDriveTiming`): roztočenie
6 otáčok, bit motora 1,7 s áno a 1,9 s nie, index raz za otáčku, sektor 5 od
indexu po prechode pod hlavičkou. Overené mutáciou — bez roztočenia, motor
20 otáčok, index stále a sektor bez polohy zhodia každý svoj riadok.

**Nepresnosť, vedome:** zápis sektora sa dokončí, keď DMA naplní buffer,
hneď po príchode sektora — samotný prechod 512 bajtov pod hlavičkou (~16 ms)
sa po ňom nepočíta.

*Doplnené 4. 10. 2026: formátovanie netrvá 52,8 s, ale **82,5 s**.* Tých
52,8 s bol súčet odstupov z výpisu `mechanika`, ktorý zlučuje rovnaké
udalosti do riadku „x10“ a čas vnútri behu nevypisuje — súčet ho teda
vynechal. Výpis má teraz na konci riadok `spolu` od prvej po poslednú
udalosť; 82,5 s súhlasí s nahrávkou (koniec „ano“ 5,9 s, „formátování
skončeno“ 88,5 s). Rovnaké číslo stojí aj v správe commitu `d273d1e` a tam
zostáva nesprávne. `READ.COM` 6,33 s platí — meralo ho `@`, nie súčet.

#### Krok 4c: zvuk v skutočnom čase (rozpracované)

- Nová udalosť **`kSpinUp`**: stroj ju zaznamená na začiatku príkazu, keď
  motor stál. Presun hlavičky nesie čas, keď hlavička **začala** krokovať
  (`fdcStepsAt_` → `seekEventAt_`), nie keď príkaz skončil.
- `DriveSound::SetRealTime`: udalosti sa hrajú v okamihu, keď sa stali —
  bez čakania na ticho DAC (firmvér počas reči na disk nesiaha sám) a bez
  vlastného roztočenia (to už odčakal radič). Bez neho hrá kulisa z kroku 2
  ako predtým. Sonda ho zapína s `EA4_BEZ_SKRATKY`.
- **Krok je tichší než zvyšok sady: `kStepGain` = 0,3.** Pri formátovaní
  v skutočnom čase majiteľ počul, že krok na chvíľu prekryje otáčanie a
  znie „nahrane“ — nahrávky kroku sú očistené od mechaniky, na ktorej
  vznikli, a v pomere sady stál krok vyše 20 dB nad slučkou motora. Z
  variantov 1; 0,5 a 0,3 (špička kroku 2700, 1500 a 1000 pri slučke ~440)
  vybral 0,3; pri 0,5 už motor prekrýval. Hrabanie (`presun`) zostáva na
  úrovni sady, majiteľovi znie dobre. `drive_sound_test` hlasitosť drží
  (`kLoopAndStep`); hodnota 0,5 zhodí dve kontroly.
  *Doplnené 24. 10. 2026: neplatí, `kStepGain` je 1* — 0,3 patrilo
  k očisteným krokom cudzej mechaniky; nahrávky Eureky majú vlastný pomer
  (viď „Nahrávky skutočnej Eureky“ nižšie).
- **Krátky presun zatiaľ nikto nepočul.** Presun o 2 cylindre pri 6 ms za
  krok hrá hrabanie len 12 ms a 15 ms doznievania. Pri `READ.COM` sú dva
  také (2 → 0 → 2, jeden sektor na cylindri 0, dôvod zatiaľ nevyšetrený).
  Patrí to k ladeniu v kroku 3. *Dôvod je vyšetrený, viď doplnok na konci
  4c: druhý extent súboru.*
- **Jedna voľba v okne** (rozhodnutie majiteľa): políčko „Verná disketová
  &mechanika (zvuk aj rýchlosť)“ v skupine „Disketa“ (skupina bola „Zvuk“),
  kľúč `verna-mechanika=` (bol `zvuk-mechaniky=`, nikdy nevydaný). Zapnutá
  hrá zvuk a vypne skratku BIOS-u; vlákno hrá zvuk v skutočnom čase, len čo
  stroj skratku naozaj opustil (`!bios_disk_bypass()`).
- **Prepnutie za behu: `RequestBiosDiskBypass`.** Stroj ho prevezme až na
  kontrole klávesu `18675h` (tá beží len pri čakaní na kláves, nie pri reči,
  formátovaní ani štarte — `tests/eureka_session.cpp`), bez rozbehnutého
  príkazu radiča a bez zápisu; vypnutý stroj hneď. Dôvod je v komentári pri
  `SetBiosDiskBypass`: prepnutie medzi volaniami „nastav stopu“ a „čítaj“ by
  ovládaču z ROM podstrčilo prenos bez stopy. **Že ovládač medzi operáciami
  nič nedrží, je zmerané:** po výmene diskety za prázdnu povie „soubor nelze
  najít“ a adresár číta znovu, a dve načítania `READ.COM` po sebe majú tých
  istých 52 sektorov vrátane posledného na cylindri 2, ktorý ovládač
  v pamäti mal. Prepnutie v pokoji je teda bezpečné rovnako ako výmena
  diskety. Drží to režim `com` (`CheckFaithfulSwitch`); mutácia bez čakania
  ho zhodí v oboch smeroch („prepol uprostred nacitania“).
- **`ADh` do DAC nie je cvaknutie** (oprava pod krokom 4a): prah komparátora
  batérie, výstup stroja počas načítania je nula.

**Zostáva v 4c:** skutočný čas nedrží `drive_sound_test`; overené len
nahrávkami (`nacitanie-9`, `formatovanie-krok-30`) a uchom majiteľa.
Vyskúšať v okne naživo.

*Doplnené 4. 10. 2026:* oboje je hotové. Majiteľ vyskúšal v okne
prepínanie, načítanie, adresár aj ďalšie operácie, vrátane reči, ktorú
umlčí do 1,8 s a mechanika nadviaže na bežiaci motor; v správaní nepozná
rozdiel, len zvuk. Skutočný čas drží `drive_sound_test`
(`PlaysInRealTime`), viď CLAUDE.md. Otvorené zostáva len ladenie (krok 3:
krátky presun, prípadne skutočné nahrávky Eureky) a 2 → 0 → 2 na konci
načítania.

*Doplnené 4. 10. 2026: 2 → 0 → 2 je vysvetlené, je to CP/M, nie mechanika.*
`READ.COM` nemá 16 KB, ale **16 512 B = 129 záznamov**, teda dva extenty
(128 + 1). Po 128. zázname BDOS otvára druhý extent: číta záznam 0 adresára
(stopa 0) a potom posledný záznam súboru (stopa 4, záznam 32). Zmerané
dočasným programom v scratchpade, ktorý pri skratke vypisoval
`debug_bios_track()`/`debug_bios_sector()` pri každom čítaní (198 čítaní):
celý adresár (stopa 0 a 24 záznamov stopy 1 = 64 záznamov, prihlásenie
diskety pri každom spustení programu — preto stroj vymenenú disketu hneď
spozná), dvakrát záznam 0 adresára (vyhľadanie a otvorenie súboru), dáta na
stopách 1 až 4, a druhý extent. Skratka aj ovládač z ROM robia to isté,
takže skutočná Eureka tiež. Otvorené z 4c zostáva len ladenie v kroku 3.

#### Sada zvukov v balíku vydania (8. 10. 2026)

Priečinok `src/res/zvuky-mechaniky` ide celý do ZIP-u vydania
(`vydanie.yml`, krok „Balík“), aby ľudia, ktorí chcú vlastné zvuky, mali
vzor na počúvanie. Pribudol v ňom `NAVOD.md` pre tvorcov: kam priečinok dať,
formát, čo ktorý súbor robí a kedy sa hrá (roztočenie 1,2 s, slučka
dookola, motor 1,8 s po práci, krok len pri presune o jednu stopu, hrabanie
toľko, koľko presun trvá) a hlasitosti (sada × 0,25, krok × 0,3). Čísla sú
z `drive_sound.cpp`; **keď sa tam zmenia, patrí to aj do `NAVOD.md`.**

Druhý dôvod je licencia: motor je CC BY a EXE ho nesie zabudovaný, ale
`PUVOD.md` v ZIP-e doteraz nebol a README naň odkazovalo cestou v
zdrojákoch. Rozbaľovanie sady z emulátora sa zvážilo a zamietlo — nová
položka ponuky a kód na to, čo urobí priečinok v balíku. Zmena workflowu
**nie je vyskúšaná** — overí ju až najbližšie vydanie (v ZIP-e má byť
priečinok `zvuky-mechaniky` s deviatimi súbormi). *Od 24. 10. 2026 je ich
sedem: päť WAV zo skutočnej Eureky, `NAVOD.md` a `PUVOD.md`.*

Najbližšie vydanie (9. 10. 2026, beh 37903805526, `v2026.10.3`) ju naozaj
nepustilo: krok „Balík“ prešiel, ale **poistka proti ROM** v tom istom
workflowe zakazovala každý `.wav`, lebo jediné WAV v projekte boli dovtedy
v `audio/`, prevedené z ROM. Zastavilo ju všetkých sedem nahrávok v oboch
ZIP-och; značka ani vydanie nevznikli. Poistka teraz WAV púšťa len priamo
v `zvuky-mechaniky/` — podpriečinok tam neprejde — a kontrola veľkosti
262144 a mien `.dmp`, `.rom`, `a4rom` platí aj pre ne. Podmienka overená
na menách z toho behu aj na šiestich, ktoré musia ďalej zlyhať; celý
workflow overí až ďalšie vydanie.

#### Nahrávky skutočnej Eureky (24. 10. 2026)

Luboš Krejča nahral mechaniku skutočnej Eureky A4 (majiteľ je s ním
v spojení; licencia MIT ako projekt, `PUVOD.md`). Surové nahrávky v strome
nie sú — sú majiteľove, ležia v pracovnom priečinku `eureka jednotka/` mimo
gitu. Formát mali hneď správny (WAV PCM 48 kHz mono 16 bit), treba ich bolo
len rozstrihať; urobí to `tools/sada-mechaniky.sh` cez `ffmpeg`, bajtovo
rovnako ako v strome (overené `cmp`).

Čo nahrávky ukázali, zmerané čistým Pythonom v scratchpade:

- **Hrabanie klepe podľa rýchlosti kroku WD1772.** Autokorelácia obálky
  klepania: `pohyb1` 6 ms (rýchlosť ROM), `pohyb5` a `pohyb6` 12 ms,
  `pohyb2` až `pohyb4` 2 až 4 ms. Dĺžky sedia s presunom cez celú disketu
  a kus späť (0,56 s ≈ 93 krokov po 6 ms, 1,15 s ≈ 96 po 12 ms). Majiteľov
  odhad, že ostatné nahral DiskEdit, ktorý mení rýchlosť kroku, tým sedí.
  Emulátor podľa `stepRate` mení len dĺžku hrabania, nie jeho klepanie —
  na to by bolo treba hrabanie pre každú rýchlosť (zatiaľ nie).
- **Motor sa roztočí takmer hneď.** Dominantná frekvencia (~200 Hz) je od
  začiatku „Diskove funkce“ rovnaká, ráz zapnutia je okolo 0,1 s; rozbeh
  v sade má preto 0,3 s, nie sekundu.
  *Doplnené 16. 11. 2026: výška sedí, hlasitosť nie — motor je prvé asi
  3 s o 7 dB hlasnejší a utíši sa; rozbeh má teraz 3,5 s, viď „Motor, ktorý
  sa neopakuje“.*
- **Doběh:** tón klesne z 200 na 180 Hz asi 1,75 s po kroku (1,15 s → 2,9 s),
  čo sedí s 9 otáčkami motora po príkaze (krok 4b). Hlasitosť však začne
  klesať už asi 0,75 s po kroku, prečo, nie je zmerané.
  *Doplnené 16. 11. 2026: ten pokles hlasitosti je utíšenie motora po
  zapnutí, nie dobeh — dlhá nahrávka ho má bez jediného kroku. Motor
  „Diskove funkce“ sa do konca nahrávky nezastavil; skutočné vypnutie je
  rýchle (viď „Motor, ktorý sa neopakuje“).*
- **Krok v „Diskove funkce“ sú dva údery 50 ms od seba** (1,175 s a
  1,225 s), asi prvý pohyb po roztočení. Hraný na striedačku s obyčajným
  krokom robil z každého druhého kroku formátovania dvojitý — majiteľ to
  počul ako „znásobený“ krok. V sade je preto jediný krok, `Pohyb7`
  (`pohyb8` je ten istý záber, posunutý o 209 vzoriek, rozdiel na úrovni
  šumu). `KROK_2` a `KROK_3` zo zdrojov EXE zmizli.
- **`pohyb9` a `pohyb10` (len motor) sú asi o 11 dB tichšie** než motor
  v „Diskove funkce“, teda iné nastavenie nahrávania; nepoužité.

**`kStepGain` je späť na 1** (zrušené 0,3 z kroku 4c): sada je jedna
mechanika vo vlastnom pomere, tichý motor pod jasným krokom (krok asi 5×
nad slučkou), a majiteľ ju tak pamätá. Z variantov 0,3 a 1,0 vybral 1,0.
`drive_sound_test` to drží cez `kLoopAndStep`. Celá sada je zosilnená
spoločným ziskom 1,4 — viac nejde, krok z „Diskove funkce“ by sa orezal —
a `kSampleGain` 0,25 zostal; slučka (rms ~660) je blízko starej (~800).
*Doplnené 16. 11. 2026: ustálený motor má teraz rms ~290 (utíšený), slučka
s ~660 bola motor tesne po zapnutí.*

#### Motor, ktorý sa neopakuje (16. 11. 2026)

PR 11 so sadou vyššie bol zavretý pred zlúčením: Luboš Krejča (hudobník)
počul 0,75 s slučku opakovať sa a vadil mu dvojsekundový dobeh dorobený
stlmením. Nová nahrávka „jednotka jiná verze“ (25. 10. 2026, majiteľova,
mimo gitu): Eureka točí motor asi 12 s bez kroku, keď sa snaží čítať
disketu 1,44 MB z PC. Úroveň nahrávania je tá istá ako pri prvej sérii —
jej prvá sekunda (rms ~470) sedí so slučkou z „Diskove funkce“ — takže
zisk 1,4 platí pre celú sadu.

Čo ukázala (čistý Python, `build/zvuk-analyza/`, mimo gitu):

- **Motor sa po zapnutí utíši.** Rms 670 → 470 → 320 → ~205 počas prvých
  ~3,5 s, potom stojí (± 1 dB v oknách 50 ms, výnimočne 2 dB). Výška tónu
  sa nemení (hrubý odhad 170–175 Hz). Rozbeh v sade je preto 0–3,5 s
  a ustálený motor 3,5–12,2 s.
- **Otáčka je vzorec, nie cvaknutie.** Obálka (1 ms) sa opakuje po 199 ms
  (korelácia 0,49, susedné posuny pod 0,2), ale cez dve a tri otáčky
  slabne — perióda sa mení. Sledovanie otáčku po otáčke dalo 46 hraníc,
  196–199 ms.
- **Vypnutie motora je rýchle.** V 12,7 s spadne zvuk za 50 ms asi na
  tretinu, o 0,1–0,15 s slabo cvakne a nasleduje tichý dozvuk;
  `Jednotka.wav` (druhá dlhá nahrávka, s krokom každých 4,5 s) končí
  rovnako v 23,75 s. Dobeh je preto 12,45 s až koniec, bez dorobeného
  stlmenia.

**Žiadna slučka nevyhovela, ani 8,7 s** — pán Krejča ju počul opakovať sa
po deviatich sekundách. Dlhšia nahrávka by opakovanie len posunula
a formátovanie s vystrihnutými krokmi by dalo kúsky po sekunde, teda viac
švov. Emulátor preto ustálený motor **nehrá dookola**: `FindTurns`
v `drive_sound.cpp` nájde pri načítaní hranice otáčok (tým istým
sledovaním) a `RenderSampled` hrá náhodné behy 5 až 15 otáčok s 50 ms
prelínaním na hranici otáčky, nový beh nikdy do troch otáčok od konca
predošlého. Ukážku presne tohto (Python, `vrcanie.py`) pán Krejča schválil
s nadšením. Náhoda má vlastné pevné semienko (`shuffleSeed_`), takže
rovnaké udalosti dajú rovnaký zvuk aj naďalej. Krátka slučka (pod
20 hraníc, asi 4 s) sa hrá dookola ako predtým, takže staršie sady
fungujú bez zmeny. Prelínanie motora drží výkon (sin/cos), nie amplitúdu
— lineárne by na každom šve kleslo.

`drive_sound_test` to drží na umelej slučke 30 otáčok po 198 ms, kde má
každá otáčka puls na začiatku a vlastnú úroveň: rozostupy pulzov musia byť
presne otáčka (rytmus cez švy) a behy po sebe idúcich otáčok 5 až 15
(neopakuje sa). Overené mutáciou: vypnuté hľadanie otáčok (obyčajná
slučka) zhodí kontrolu behov, štart behu pol otáčky vedľa hranice zhodí
obe.

Overené aj sluchom na hotovom emulátore: celé formátovanie nenaformátovanej
diskety cez vernú mechaniku (sonda, `wavm:`, `EA4_BEZ_SKRATKY`, 93 s, rms
ustáleného motora 205–209 v 5 s oknách) pán Krejča posúdil 16. 11. 2026
ako „oproti originálnej Eureke naprosto bez chyb“.

**Review pred PR (16. 11. 2026) našlo dve cvaknutia.** Šov a prepnutie
motora (zastavenie, rozbeh, návrat do ustáleného) zdieľali jeden
odchádzajúci hlas, takže zastavenie uprostred 50 ms šva úsek, ktorý šov
stlmoval, odrezalo naraz — asi raz za 20 až 40 zastavení. Šov má teraz
vlastný hlas (`seamOut_`, `seamFade_`) a hlas, ktorý pri prepnutí
odchádza, slabne z hlasitosti, na ktorej bol (`motorOut_.gain`,
`MotorGain`). Druhé, staršie: vo vzorke, kde skončil rozbeh, motor
nezahral nič, a jedna tichá vzorka uprostred motora je cvaknutie; ustálený
motor teraz nastúpi v tej istej vzorke. Drží to `StopsCleanlyMidSeam`:
celý motor na jednej úrovni a tichý dobeh, takže každé prelínanie je
plynulý svah, a zastavenie posúvané po 10 ms cez 1,5 s; najväčší skok
medzi vzorkami musí byť pod 100. Overené mutáciou: vynulovaný šov pri
prepnutí (skok 1964), odchádzajúci hlas z plnej sily (1627) a chýbajúca
vzorka po rozbehu (1999). Hranica, od ktorej sa motor skladá, je asi 4,2 s
(20 hraníc otáčok plus 0,4 s na poslednú); `NAVOD.md` tvrdil 4,5 s,
opravené na „asi 4 s, s istotou od 4,5 s“.

#### Otvorené

- **Motor.** `pol_disk` (`A0h` bit 0, `IOPORT.LIB`: „high to power up fdc
  and disk drive“) firmvér pri formátovaní dvakrát zapne a vypne — je to
  kandidát na točenie diskety v kroku 2. WD1772 má vlastný výstup motora
  (stavový bit 7, `kFdcStatusMotorOn`), ktorý model nevedie. Ktorý z nich
  točí motor na Eureke, nie je zmerané. Krok 2 ho nepoužil: motor sa riadi
  prácou mechaniky (predpoklad).
- Krok 3 (ladenie, `ea4-tvd.3`), krok 4 (časovanie, `ea4-tvd.4`)
  a „poškodená disketa“ (`ea4-tvd.5`).
- Skutočné nahrávky mechaniky Eureky — majiteľ je v kontakte s niekým, kto
  ich môže nahrať; sada sa potom len vymení v `src/res/zvuky-mechaniky`.
  *Doplnené 24. 10. 2026: hotové, viď „Nahrávky skutočnej Eureky“.* Ďalšie
  nahrávky podľa potreby — najviac by pomohol dobeh až do zastavenia
  a motor naprázdno s nastavením nahrávania ako „Diskove funkce“.
  *Doplnené 16. 11. 2026: oboje dodané v „jednotka jiná verze“, viď „Motor,
  ktorý sa neopakuje“.*

### 6.55 Dump ROM z anglickej Eureky — program, ktorý rozozná stroj

4. 10. 2026. Majiteľ dostane na chvíľu anglickú Eureku a chce z nej ROM.
Mal na to `dumprom.pas` (disketa `C:\b\englishrom`), ktorý na našom stroji
dáva presnú kópiu (MD5 `9aa101ab…`). Na anglickom stroji by v pôvodnej
podobe nestačil, a na jednom variante by bol škodlivý. Mapy variantov sú
v `hardware-map.md`, sekcia „Iné varianty stroja podľa manuálu“.

**Tri chyby pôvodného programu:**

- Cieľ DMA mal napevno banku 5. Na Advanced English je TPA na 40000h a na
  ~5AF48h (banka 5 + logická adresa bufferu) leží telefónny zoznam — dump by
  ho prepísal a do súboru by išiel obsah bufferu, nie ROM.
- Čítal len banky 0–3. Standard English s 27C256 má ROM aj na
  40000h–4FFFFh, a tam je operačný systém.
- Inline `$22/$0003/$0000` sa prekladá ako `22 03 00`, teda
  `LD (0003h),HL` — overené v `DUMPROM.COM`. Pri každom volaní prepísal
  IOBYTE a bajt jednotky a používateľa. U nás bez následkov; vypustené.

**Nový program** je na diskete `C:\b\englishrom` ako `DUMPROM.PAS`
a `DUMPROM.COM` (preložený cez TPS); nič iné na nej nie je, pôvodný
program aj testovací dump boli kópie a sú zmazané.
Model rozozná testom z `a4_check` (CBAR = F0h a BBR = 40h → Advanced)
a povie ho. Fyzickú adresu bufferu počíta z CBAR, BBR a CBR. Ako prvé
zapíše `A4INFO.TXT`: registre MMU, adresu bufferu a slová na 0001h,
0006h, 000Dh — ešte pred kontrolou mapy, lebo keď adresa nevyjde do RAM
(banka pod 4), sú to práve údaje, ktoré treba; dump vtedy nerobí a dôvod
dopíše do súboru. Inak dumpuje banky 0–4 (320 KiB) a o každej povie aj
zapíše `data`, `empty` (FFh), `zeros` alebo `same as bank N` (rovnaký
súčet), v súbore so súčtom. Čo program povie, je teda celé v súbore a
pamätať si to netreba. Hlásenia sú anglicky, lebo ich bude čítať anglická
syntéza.

**Zmerané v emulátore:** „Standard Eureka“, CBAR D0h, BBR 70h, CBR FDh,
buffer AF78h → fyzicky 7AF78h, banky 0–3 `data`, banka 4 `zeros`; prvých
256 KiB dumpu má MD5 `9aa101ab69fc367e114e1a84b08feea1`. Vetva nečakanej
mapy overená mutáciou (podmienka `dest_bank < 8`): povie „unexpected memory
map, nothing dumped“, `A4ROM.DMP` nevznikne a `A4INFO.TXT` má registre aj
dôvod. Pozor pri skúšaní: s krátkym čakaním po konci programu bol súbor na
diskete ešte prázdny — zápis dobieha až po ohlásení.

**Neoverené:** vetva Advanced (emulátor ju nemodeluje; ručne prepočítané:
buffer na 4AF78h, v TPA), čo skutočný stroj vráti z nevyužitého priestoru
(emulátor nuly; preto program o banke 4 nerozhoduje, len hlási) a čas
behu na skutočnom stroji. Či `TPS.COM` naozaj rieši rozdiel TPA medzi
modelmi, je odvodené z jedinej zmenenej inštrukcie, nie zmerané.

**Otvorené:** spustiť na anglickom stroji a priniesť `A4ROM.DMP`
a `A4INFO.TXT`.

**Právny rámec** (14. 10. 2026, vetva `rom-dump`): postavenie projektu
k firmvéru, manuálu, rozmnoženine z vlastného stroja aj k tomuto nástroju
je v `PRAVNE.md`, ktorý nahradil `ROM-NOTICE.txt`. Opiera sa o český,
slovenský a austrálsky autorský zákon a smernicu 2009/24/ES; ustanovenia
sú overené proti úradným textom okrem článkov smernice a rozsudku
*UsedSoft*. Bod 5 hovorí, že nástroj je vlastné dielo projektu.
`DUMPROM.PAS` je upravená verzia vlastného programu majiteľa a `dma0move`
je jeho; test modelu treba pri úprave nástroja porovnať s `a4_check`
v `A4.INC` z vývojárskej diskety, aby bolo doložené, že prevzatá je len
skutočnosť (CBAR = F0h a BBR = 40h), nie kód.

**Po recenzii PR 8** (17. 10. 2026) už neplatí, že články smernice nie sú
overené: čl. 1 ods. 2, 4 ods. 2, 5, 6 ods. 1, 7 ods. 1 písm. c) a 8 sú
porovnané so slovenským znením na EUR-Lex. Neoverený zostáva len
*UsedSoft*, a preto už v bode 4.2 nenesie oprávnenie sám: hlavný základ je
vyčerpanie práva rozširovania hmotnej rozmnoženiny (smernica čl. 4 ods. 2,
CZ § 14 ods. 2, SK § 88, overené). Overením českého § 66 sa našla chyba
v bode 4.3: písmeno a) (zavedenie a prevádzka, zmluvou nezúžiteľné)
a písmeno b) (využitie v súlade s určením, „není-li dohodnuto jinak“) boli
zlúčené do jednej odrážky so znením b) a citáciou a). Beh v emulátore sa
teraz opiera o b) a vyhlásenie hovorí, že to nie je ustálené; nezúžiteľná je
záloha a austrálske s 47C(1)(c)(i). § 66 ods. 6 má dve vety (definícia
oprávneného používateľa, minimálny rozsah) a cituje sa po vetách. Robotron
Pty. Ltd. je v Australian Business Register zapísaná ako činná (ABN aktívne
od 28. 3. 2000, ACN pôvodnej spoločnosti, bez nástupcu; overené
18. 10. 2026 podľa hodín registra). Potvrdzuje to aj register ASIC
(otvorená sada „Company Dataset“ na data.gov.au, stav k 12. 10. 2026):
ACN 006 118 930 má stav `REGD`, bez dátumu výmazu, zapísaná 2. 2. 1983
vo Victorii ako FIFTY-FIFTH GLITTER PTY. LTD. a od 10. 3. 1983 pod menom
ROBOTRON PTY. LTD. — je to tá istá spoločnosť od založenia. Body 4.5
a 8.4 sú prepísané z príkazov na opis zákona a pravidlá prijímania
príspevkov.

**Otvorené vyššie už neplatí v celom rozsahu** (15. 10. 2026): `A4ROM.DMP`
zo stroja, ktorý je len požičaný, sa **nedonáša**. Rozmnoženinu smie
vyhotoviť a ponechať si len vlastník alebo nadobúdateľ licencie, a to pre
vlastné použitie (`PRAVNE.md` body 3.4, 4.3 a 4.5; austrálsky Copyright Act
s 47C ju výslovne viaže na vlastníka, ktorý si originál ponechá).
Vypožičiavateľ stroj vracia, takže by mu kópia neslúžila na nič, čo zákon
pozná, a vlastník mu svoju odovzdať nesmie. `A4INFO.TXT` emulátoru nič
nové neprinesie: mapu variantov už dokladá `MEMMAP.E`.

Podpora variantu, ktorý projekt nevlastní, sa preto robí takto:

- kód podľa manuálu (mapa pamäte, MMU, rozpoznanie modelu), ROM na to
  netreba (`PRAVNE.md` bod 2);
- nezdokumentované správanie pozorovaním **na samotnom stroji**, kým je
  požičaný (čas, reč, odozva na klávesy, disketu a sériovú linku), a
  vlastnými testovacími programami, ktorých výsledky sú naše, bez
  rozmnoženiny firmvéru (bod 8.4);
- čo sa dá zistiť len z kódu, overí **vlastník** variantu: spúšťa emulátor
  alebo sondu so svojou rozmnoženinou a posiela výsledky, nie súbor
  (bod 8.4).

Statická disassembly variantu, ktorý projekt nevlastní, tým odpadá. To je
cena hranice, ktorú `PRAVNE.md` drží.

**Program v Pascale už neplatí** (15. 10. 2026): nahradil ho
`tools/dumprom/dumprom.s` v assembleri Z180, 1294 bajtov, zostavený GNU
binutils pre Z80 (`build.sh`). Dôvod je právny, nie technický: COM
z Turbo Pascalu 3 nesie na začiatku runtime skopírovaný z prekladača, teda
kód Borlandu (a možno Robotronu, ktorý prekladač upravil, `TURBO.F`), a ten
pod licenciou projektu šíriť nemôžeme; podmienky jeho šírenia na diskete
nie sú. Assembler je celý náš. `DUMPROM.PAS` je zmazaný. Neplatí preto ani
odsek vyššie o dumpe bánk 0–4 do jedného súboru a o `A4INFO.TXT`:

- **`A4ROM.DMP` má 262 144 bajtov**, banky 0–3 — presne to, čo berie
  `LoadRom` (`kRomSize`). Pascalový program zapisoval 320 KiB a emulátor
  taký súbor odmietol; v odseku vyššie je to vidieť na „prvých 256 KiB“.
- **Banka 4 do neho nejde nikdy.** Na českom stroji s modulom z 6.51 je
  v nej RAM majiteľa, na Advanced English page 0 a TPA.
- **Rozloženie sa určuje z bánk 2 a 3**, nie z toho, čo vráti prázdne
  `40000h` (to nevieme). Podľa `MEMMAP.E` má každá zostava pre 27C512
  v bankách 2–3 ROM a zostava pre 27C256 tam čip nemá; jej ROM pokračuje na
  `40000h–4FFFFh`. Stroj s dátami v bankách 0–1 a 4 a bez nich v 2–3 dostane
  **`A4ROM256.DMP`** (327 680 bajtov, banky 0–4), aby sa raz dal podporiť.
  Inak program povie, čo našiel v ktorej banke, a nezapíše nič.
- Banka je **prázdna**, keď má každá jej strana jeden opakovaný bajt,
  a **zrkadlo**, keď sa podpisy všetkých 16 strán (dva 16-bitové súčty,
  druhý cez priebežný prvý, takže záleží na poradí) zhodujú s niektorou
  skoršou bankou. Každá strana sa číta **dvakrát**; banka, ktorej strana
  dá druhý raz iný podpis, je **nestabilná** („unstable“) a za dáta sa
  nepočíta — ROM sa číta vždy rovnako, prázdna pätica môže vracať, čo
  pláva na zbernici. Hranice modulov z manuálu sa nepoužívajú — česká zostava
  má operačný systém na `18000h`, nie na `08000h`.
- `A4INFO.TXT` nie je. Pri nečakanej mape program povie CBAR, BBR a CBR
  nahlas a nezapíše nič.
- Prenos DMA je `dmaread`; `DMA0MOVE.AS` z diskety je iný kód (`OTIMR`
  z bloku parametrov), spoločné sú len hodnoty, ktoré určuje HD64180
  (DMODE `02h`, bity DSTAT). Test modelu zdieľa s `a4_check` len skutočnosť
  CBAR = F0h a BBR = 40h a `JP` na `0008h`. Tým je splnené, čo žiada
  odsek „Právny rámec“ vyššie.

**Zmerané v emulátore** sondou (`kD6 DUMPROM~ ?Done . . ram`; disketu
zapíše do priečinka až `ram`, nie koniec programu): „Standard Eureka“,
banky 0–3 `data`, 4 `empty`, `A4ROM.DMP` 262 144 bajtov s MD5
`9aa101ab69fc367e114e1a84b08feea1`; to isté s `+banka4`. Vetvy, ktoré
emulátor nemodeluje, sú overené mutáciou v kópii mimo repozitára: banky
premapované na 0, 1, 0, 0, 2 dajú „ROM on 27C256 chips“ a `A4ROM256.DMP`
(obsah overený po bankách); 0, 1, 0, 3, 4 „Unknown ROM layout, nothing
written“ bez súboru; prah RAM `80h` namiesto `40h` „Unexpected memory map“
a „CBAR D0 BBR 70 CBR FD“; porovnanie s hodnotami tohto stroja „Advanced
English Eureka“ a normálny dump; druhé čítanie banky 2 z banky 1 „bank 2
unstable“ a „Unknown ROM layout“ bez súboru. Mutácia 27C256 prešla aj po
pridaní druhého čítania.

**Neoverené:** beh na skutočnom stroji vôbec, jeho trvanie, Advanced
English a 27C256 naozaj, a čo vráti prázdna banka na skutočnom hardvéri.
Prázdno, zrkadlo aj meniaci sa šum rozhodovanie zvládne. **Nezvládne šum,
ktorý sa pri dvoch čítaniach zopakuje a nie je jeden bajt** (napríklad
bajt závislý od adresy): na stroji s 27C256 by z bánk 2–3 spravil dáta
a program by zapísal `A4ROM.DMP` bez operačného systému z `40000h`. Rozhodne
to až prvý beh na takom stroji.

**Obraz diskety `DUMPROM.IMG`** (16. 10. 2026) zapisuje `build.sh` vedľa
COM: 819 200 bajtov, jedna položka adresára (`DUMPROM.COM`, bloky od 4),
posledný záznam doplnený `1Ah`, zvyšok bloku nulami, inde `E5h`. Poradie je
to, ktoré SAMdisk berie pri `samdisk DUMPROM.IMG A:` — najprv všetky stopy
hlavy 0, potom hlavy 1, sektory podľa ID, logické sektory preložené podľa
`SectorOffset`. Overené raz: zhoduje sa bajt na bajt s obrazom, ktorý
vyrobil doplnok CPMIMG do Total Commandera, doplneným `E5h` na plnú
veľkosť a preusporiadaným na hlavu 0 pred hlavou 1, a ten obraz prečítaný
cez prekladanie emulátora dá jeden súbor zhodný s `DUMPROM.COM`. Poradie
hláv je zo skúsenosti majiteľa so SAMdiskom, nie z jeho dokumentácie.
**Neoverené:** zápis na skutočnú disketu a čítanie na Eureke.

Od recenzie PR 8 (17. 10. 2026) to už nie je overené len raz ručne:
`disk_test` (`DumpromImageHoldsTheProgram`) zapíše obraz cez
`WritePhysicalSector` a vyexportovaný súbor porovná s `DUMPROM.COM`.
Overené mutáciou: tabuľka prekladania v `build.sh` bez prekladania aj
prehodené hlavy zhodia `dumprom_obraz_ma_jeden_subor`. Workflow „Zostavenie“
má úlohu `dumprom`, ktorá COM aj obraz zostaví na Ubuntu 24.04 (binutils-z80
2.38, tá istá verzia ako lokálne) a porovná ich s repozitárom.

### 6.56 Rad bodov na klávesnici PC (22. 10. 2026)

Prevzaté z emulátora GINa (jeho HANDOFF 7.5 a 7.6). Lacná klávesnica PC
nemusí ohlásiť päť klávesov domovského radu naraz. Záznam klávesov
v emulátore GINa ukázal, že niektorý kláves neohlási vôbec alebo až po
pustení ostatných; Poznámkový blok aj tento emulátor sa na nej správali
rovnako. Rad nad domovským ohlásil akordy spoľahlivo.

Ponuka Klávesnica preto volí body na domovskom rade (`F D S`, `J K L`,
predvolené) alebo o rad vyššie (`R E W`, `U I O`):

- Kláves sa pozná podľa scan kódu, teda podľa miesta, nie podľa
  virtuálneho kódu: body sú tvar pod prstami a rozloženie Windows ich
  nesmie presunúť. Česky sa píše na QWERTZ aj na US QWERTY a ľudia
  medzi nimi prepínajú; na AZERTY by podľa písmena nebolo W nad S.
  Rozšírené klávesy bodom nie sú.
- **Mení to aj domovský rad.** Ten sa do 6.56 poznal podľa virtuálneho
  kódu. Na QWERTZ a QWERTY je výsledok rovnaký, na rozložení, kde
  `F D S J K L` ležia inde (Dvorak), sú body odteraz pod prstami a nie
  pod písmenami. Kláves bez scan kódu vložil program, nie prst, takže
  miesto nemá a rozhoduje jeho písmeno ako predtým — inak by vložené
  `F D S J K L` prestali byť bodmi.
- `DotsByPlace` v `emulator_thread.cpp` prepíše udalosť na písmeno
  domovského radu, ktoré pozná `BrailleBit`. Držaná matica a všetko za
  ňou zostáva bez zmeny; písmeno, ktoré vo zvolenom rade bodom nie je,
  nie je žiadny kláves. Len v braillovskom režime, na externej
  klávesnici je písmeno písmenom.
- Záznam klávesov v diagnostike ukazuje oba kódy, keď sa líšia: R na
  rade vyššie je `vk=46 (stlačené 52) sc=13`, skutočné F tam
  `vk=00 (stlačené 46)` a končí ako ignorované.
- Prepnutie pustí všetky držané klávesy, inak by bod držaný počas
  prepnutia prišiel späť ako iný kláves a zostal stlačený.
- Voľba je v `nastavenia.txt`, riadok `rad-bodov=domovsky` alebo
  `rad-bodov=vyssi`. Chýbajúci riadok aj neznáme slovo znamenajú
  domovský rad (`settings_test`). Kľúč nie je `rozlozenie` — to je
  rozloženie klávesnice Windows a to sa tu nemení — ani `body`, čo by
  sľubovalo voľbu jednotlivých klávesov, kým sa volí len rad. Do vlákna
  ide pri štarte v `Start` spolu s režimom klávesnice.

**Vyskúšané v okne** majiteľom 24. 10. 2026 (`ea4-1es`): funguje podľa
očakávania. Je to jediné doloženie — `emulator_thread.o` nie je v žiadnom
teste, takže 24 `PASS` o tomto preklade nehovorí nič a pri zásahu do
`DotsByPlace` treba skúšku v okne zopakovať.

### 6.57 Rýchlo písané akordy meškali a strácali sa — príčina bola v emulátore (26. 10. 2026, `ea4-atx`)

Majiteľ hlásil, že akordy s viacerými bodmi (päťbodové, ale aj „l“ a „x“)
pri rýchlom písaní odpovedajú neskoro alebo sa stratia, na Logitechu aj na
klávesnici notebooku; dvojbodové sa zdali rýchlejšie. Záznam
`GetAsyncKeyState` ukázal, že oba rady hlásia päť aj šesť klávesov naraz,
takže hostiteľská klávesnica to nebola. Nebol to ani návrh ROM. Bola to
fronta živej vrstvy `HoldMembrane`.

**Ako ROM berie akord** (odmerané sondou po krokoch 1 ms, výpis zmien
v `C610h`–`C6A0h`):

- Heartbeat beží asi 75 Hz (tik 13,3 ms) a sken na `1D1A9` porovná riadky
  s tieňmi `C62E`–`C630`. Pri zmene uloží na `1D1FA`/`1D222` nový stav do
  `C631`… a nastaví `C61E` = 3.
- Každý tichý tik `C61E` zníži; pri nule je akord **prijatý**: `C634` =
  akord, `C61C` = znak (12345 → `71h` „q“), `C637` = negovaný akord
  a začne ozvena (`C621`).
- Do fronty ROM (`C67A`/`C67D`/`C67E`) ide znak až po pustení **všetkých**
  klávesov a ďalších troch tichých tikoch.
- Stav teda stačí **vidieť** jeden tik, ale **prijatý** je až po troch
  tichých tikoch, a sken, ktorý zmenu zbadá, príde až o tik neskôr. Najhorší
  prípad je štyri tiky, 53,3 ms.
- Kým nula po akorde nevydrží do dekódovaného pustenia (`C637` = `FFh`),
  prvý prst ďalšieho akordu ROM zahodí (`AND (HL); RET Z` na `1D51E`).
- Ukážkový `TECHMAN1/KEYSCAN.MAC` robí to isté: akord sa vezme, keď sú
  klávesy ~20 ms stabilné, a ďalšie prsty sa ignorujú, kým sa nepustí
  všetko. Prsty, ktoré dopadnú ďalej od seba, než je okno debounce, dajú
  aj na skutočnom stroji čiastočný akord — to je návrh, nie chyba.

**Čo robil emulátor.** `ReadMembraneKeyboard` držal **každý** stav
z fronty `kHoldStepMs` = 40 ms, teda presne tri tiky. Dva následky:

- ROM videla prsty, ktoré dopadli 10 ms po sebe, 40 ms po sebe (stavy na
  8, 48, 88, 128 ms) a päťbodový akord prijala až po 128–168 ms namiesto
  48. Rovnako sa predlžovalo pustenie a ďalší akord čakal vo fronte za ním.
  Oneskorenie rástlo o 40 ms na prst — preto dvojbodové trpeli najmenej.
- Medzistav držaný 40 ms sedí presne na hrane prijatia, takže o tom, či ROM
  prijme **čiastočný** akord, rozhodovala fáza tiku. Odtiaľ stratené
  a zlé akordy; pri prstoch 10 ms od seba 12345 nezaznelo vôbec.

**Oprava.** `kHoldStepMs` je preč. Stav z fronty prejde hneď, keď ruka
pokračuje tým istým smerom (pribúdajú prsty a ďalší stav obsahuje terajší,
alebo ubúdajú a terajší obsahuje ďalší — `MembraneHold::Contains`). Len
body obratu — vrchol, teda akord, a prázdna matica medzi akordmi — zostanú
`kHoldTurnMs` = 55 ms, teda nad štyrmi tikmi. So 40 ms sa akord „l“ držaný
60 ms hneď po „q“ stratil (odmerané). Stav nesú `holdSince_`
a `holdRising_`.

**Odmerané** (sonda, tri akordy q l p, držanie 30/60/100 ms × medzera
5/15/40 ms): nová verzia dá „qlp“ vo všetkých deviatich; stará pri
držaní 30 ms nedala nič, pri väčšine len „q“ a všetky tri len pri 60 ms
a medzere 40 ms. Prsty 10 a 20 ms od seba: akord prijatý 48 ms po
poslednom prste, rovnako ako súčasne stlačený, a pustenie už nemešká.
Pomalé čiastočné akordy z ea4-v1j (1 → +2 → +4 = „f“) sú bajtovo rovnaké
ako predtým.

**Drží to** `integration_test … akord`, kontrola `CheckFastChords`
(výpis `rychle=ok`): prsty 10 ms od seba hore aj dole, držanie 60 ms,
medzera 15 ms, očakáva „qlp“. Overené mutáciou: každý stav 40 ms dá
nezmysel, bod obratu 40 ms dá „q “.

**Otvorené, mimo rozsahu:** `kMinPressMs` = 40 ms pre skriptované
stlačenie skrátené pustením hostiteľa má ten istý argument štyroch tikov
(40 < 53,3). Nemerané, bead `ea4-rwq`.

**`ea4-rwq` uzavreté (26. 10. 2026).** Odmerané na F10 z hlavného menu,
tak ako ho okno v braillovskom režime posiela pre F9 – F11 (`QueueKey`
a hneď `ReleaseKey`), dvadsať fáz proti tiku: stlačenie do 30 ms ROM
nevezme ani raz, 45 ms 8-krát, 50 ms 15-krát, od 55 ms vždy. Svižné
ťuknutie sa teda občas ticho stratilo. `kMinPressMs` je teraz 55 ms, ako
`kHoldTurnMs`; dlhšie stlačenia sa nemenia. Drží to `CheckQuickTap`
v režime `kbd` (`rychle=`): F10 pustené po 1 ms musí prejsť vo všetkých
dvadsiatich fázach, so 40 ms neprejde ani v jednej. Komentár pri
`PressPowerOffChord` — vypínací akord s okamžitým pustením ROM „nikdy
nevidí“ — je odmeraný pri 40 ms a je to tá istá príčina; okno ho bez
pustenia posiela ďalej, takže sa na tom nič nemení.

**Rovnaká chyba z druhej strany (26. 10. 2026).** Balík opráv Jiřího
Zadražila (23. 10. 2026, mimo repozitára, postavený nad `v2026.10.3`) ju
našiel nezávisle a priniesol regresnú sadu: 63 masiek
v šiestich časovaniach proti `PressBraille`, opakované a striedavé akordy,
pomalé skladanie a systémové klávesy, spolu 448 prípadov, a 29 pri
zmenených režimoch CPU. Na 40 ms vrstve zlyhalo 359 a 26 z nich, takmer
všetky ako „neprišiel žiadny znak“. Na tejto oprave prejdú všetky; dvadsať
„y“ s prstami 5 – 20 ms od seba príde všetkých dvadsať a rýchle pustenie
bodu 4 z 1-2-4 dá „f“ vo všetkých 80 časovaniach. Jeho vlastná oprava
a pravidlo emulátora Arie (`aria`: stlačenie hneď, pustenie až 54 ms po
poslednom stlačení) dali na tých istých testoch to isté, pri rýchlo
písanom troj- až šesťbode o 13 – 27 ms skôr; prevzalo sa to, čo už je
tu.

Z tej sady je `CheckEveryChordAtSpeed` v režime `akord` (`vsetky=`), lebo
`CheckFastChords` drží jediný scenár: všetkých 63 kombinácií bodov po
prstoch trojako proti tomu istému akordu cez `PressBraille`, dvanásť
rovnakých akordov bez medzery, rýchle 1-2-4 s pusteným bodom 4 a dvadsať
akordov plynulého písania. Kódy číta z kruhovej fronty ROM (`C67Bh`,
index `C67Ah`, uloženie na `1DCCC`–`1DCD8`), takže vidí aj dva akordy
medzi dvoma pohľadmi aj akord, ktorý neprišiel. Overené mutáciou: bod
obratu 40 ms, vrchol bez čakania aj prázdna matica bez čakania zhodia
`vsetky=` (aj `rychle=`).

Päť akordov nedá kód hneď — bod 5, bod 6, 4-6, 4-5-6 a 3-4-5-6; sú medzi
nimi predpony počítačového bodového písma, veľkých písmen, riadiacich
znakov a čísel, a test ich porovnáva rovnako. Predpony platia v celom
systéme, nie v jednej aplikácii: program v BASICu, ktorý hlási kódy
klávesov, pri predpone nepovie nič a až pri nasledujúcom akorde ohlási
rovno veľké písmeno, číslo a pod. (overil majiteľ). Vo fronte `C67Bh` je
to vidno o krok skôr, odmerané: predponu veľkého písmena (bod 6) ROM
zapíše ako `8001h` až spolu s nasledujúcim znakom, predponu skupiny
veľkých písmen (body 5-6) hneď ako `8003h`, a písmená za oboma idú do
fronty malé (`161h` je „a“) — veľké z nich teda robí ROM až pri čítaní
z fronty. Predponu čísla (3-4-5-6) do fronty nezapíše vôbec a z
nasledujúceho „a“ urobí rovno „1“ (`131h`).

Mimo repozitára ležia skript majiteľa na meranie klávesnice
(`C:\b\akordy-test.ps1`) a dočasná sonda s tokenmi `h:`, `r:`, `run:`
a `runw:` (`C:\b\ea4-atx`).

### 6.58 Nepoužité bity RCR, ICR a OMCR sa čítajú ako jednotky

**Odkiaľ to je.** Balík opráv od Jiřího Zadražila (23. 10. 2026, mimo
repozitára), postavený nad `v2026.10.3`. Jeho súčasťou je `EUTEST13.TXT`,
výpis testovacieho programu spusteného na **skutočnej** Eureke kamaráda,
ktorý pred meraním aj po každej etape vypíše porty 50, 54, 62 a 63. ROM je
tá istá ako naša (SHA-256 `bde51032…` = MD5 `9aa101ab…`).

**Čo stroj prečítal** a čo emulátor čítal dovtedy:

- port 54 (RCR) po štarte, keď doň firmvér na `00018` zapísal `00h`:
  `3Ch`; emulátor `00h`. Po `OUT 54,252`: `FCh`.
- port 63 (ICR) po štarte, firmvér zapísal `00h` na `0001C`: `1Fh`;
  emulátor `00h`.
- port 62 (`3Eh`) po zapnutí: `FFh`, po `OUT 62,1`: `5Fh`, po `OUT 62,255`
  zase `FFh`; emulátor `00h`, lebo tam register nemal.

Všetko sedí so Zilogom (UM005004): v RCR sú nepoužité bity 5–2, v ICR 4–0,
a na `3Eh` má Z80180 `OMCR` s M1E v bite 7, M1TE v bite 6 (len zápis), IOC
v bite 5 a nepoužitými bitmi 4–0. Čítanie teda vráti bity 7 a 5 a inde
jednotky — pre `01h` presne `5Fh`. Firmvér na `3Eh` nesiaha (v ROM nie je
`OUT0 (3Eh)` ani `IN0 A,(3Eh)`), takže po štarte zostáva hodnota z resetu.

**Čo sa zmenilo.** `ReadPortInner` k uloženej hodnote priORuje
`hw::kRcrReadOnes`, `hw::kIcrReadOnes` a `hw::kOmcrReadOnes`; `PowerOn`
nastaví `io_[hw::kOmcr]` na `FFh`. Zápis sa nemení — do `io_` ide tak, ako
prišiel, a model obnovovania sa pýta práve jeho, nie čítanej hodnoty.

Vedľajší účinok, ktorý stojí za zapísanie: `CheckRefreshCycles` si RCR
odkladá cez `debug_in` a na konci ho zapíše späť, teraz teda `3Ch` namiesto
`00h`. Je to neškodné (REFE zostáva nula) a robí to aj skutočný stroj, keď
BASIC napíše `OUT 54,INP(54)`.

Drží to `CheckRegisterReadback` v režime `dc` (`citanie=`) a berie len
hodnoty, ktoré stroj naozaj prečítal, nič odvodené len z manuálu. OMCR ide
prvý, aby čítal hodnotu z resetu. Overené mutáciou: čítanie bez
priORovania zhodí OMCR, RCR aj ICR, chýbajúci reset `FFh` zhodí „OMCR po
zapnutí“.

**Otvorené:** čo `OMCR` robí s časovaním. Ten istý balík tvrdí, že
`OUT 62,1` stroj zrýchli (vypne čakací stav na M1), a dokladá to časmi
z EUTEST10/13. To je samostatná zmena modelu jadra a posudzuje sa zvlášť.

**Uzavreté v 6.59.**

### 6.59 Čakanie na M1: OMCR ho vypína a s MWI sa prekrýva

**Odkiaľ to je.** Ten istý balík Jiřího Zadražila ako 6.58: výpisy
EUTEST10 a EUTEST13 zo skutočnej Eureky, ktoré merajú tri slučky po
1 048 576 obehoch hodinami stroja. Jeho úprava jadra sa nepreberala
doslova; model je ten istý, kód a test sú prepísané po našom.

**Slučky** (generátor `build_eutest13.py` v balíku):

- CPU: `NOP`, `NOP`, `DEC BC`, `LD A,B`, `OR C`, `JR NZ` — šesť M1 a jedno
  čítanie posunu, 26 T podľa tabuliek Z180, s čakaním dosky 32 T.
- READ: dva `NOP` vymenené za `LD A,(HL)` — 32 T, s doskou 38 T.
- WRITE: za `LD (HL),A` — 34 T, s doskou 40 T.

Na stroji 32,3 T pri 5,52 s pre CPU, rozdiel sú prerušenia. Ten istý
pomer stačí na predpoveď každého ďalšieho merania z hlavy, bez emulátora.

**Čo stroj nameral proti dvom modelom** (súčet je to, čo emulátor robil
od 6.43, maximum je to, čo robí teraz):

- `OUT 62,1`, MWI 0 (EUTEST10): CPU 4,48 s, READ 5,52 s, WRITE 5,86 s.
  Maximum dáva 26/32/34 T, teda 4,49, 5,52 a 5,87 s. Súčet ani starý
  model OMCR nepoznali, dávali 5,52, 6,56 a 6,90 s.
- DCNTL 60h (MWI 1), M1E zapnutý (EUTEST13 P01): CPU 5,70 s, READ 7,08 s.
  Maximum 33 a 41 T, teda 5,69 a 7,07 s. Súčet 39 a 47 T, teda 6,73
  a 8,11 s.
- DCNTL 60h a k tomu `OUT 62,1` (P03): CPU 5,71 s — rovnako ako bez OMCR,
  lebo max(0, 1) = max(1, 1). Súčet by tu rozlíšiť nevedel, maximum to
  predpovedá.
- DCNTL AAh (MWI 2, P05): CPU 6,93 s, maximum 40 T, teda 6,90 s; súčet
  46 T, teda 7,94 s.

Dvanásť čísel zo stroja sedí na najviac 0,03 s, súčet minie o 18 %.

**Prečo by to tak mohlo byť** — je to výklad, nie meranie: M1E rozhoduje,
či procesor pri načítaní kódu vôbec vysiela `/M1`. Generátor čakacieho
stavu na doske spúšťaný `/M1` je v návrhoch so Z80 bežný, a keď `/M1` nepríde,
nečaká sa. Prekrytie s MWI zodpovedá tomu, že vnútorné aj vonkajšie čakanie
predlžuje ten istý cyklus a vyhráva dlhšie (UM005004, kapitola o čakacích
stavoch). Schému dosky nemáme.

**Čo sa zmenilo.** `m1_wait` v `z80.c` už nie je konštanta, ale pole
jadra `z->m1_wait`; `z80_init` ho nastaví na 1, takže samotné jadro
(`zex_test`) sa správa ako predtým. `EurekaMachine::UpdateM1Wait` doň
zapíše max(doska, MWI) − MWI — MWI pri načítaní kódu účtuje `rb()` už samo
— a volá sa po `z80_init` a pri každom zápise do `OMCR` aj `DCNTL`.
Doska je `hw::kBoardM1Wait`, bit `hw::kOmcrM1e`. Snímka RAM stav CPU
neukladá, takže `pamat.bin` sa to netýka.

**Pri predvolenom stave sa nezmenilo nič**: M1E zapnutý a MWI 0 dávajú
1 T na M1 ako doteraz. Tempo znelky (`seq 20000000 kC6 spin:2000000`)
97 850 na 37 343, do obehu to isté ako v 6.43. `zex_test` `errors=0`.

**Čo pocíti používateľ.** Iba program, ktorý sám zapíše do `OMCR` alebo
nastaví MWI: `OUT 62,1` zrýchli stroj asi o pätinu, `OUT 50,96` a
`OUT 50,170` spomalia menej než doteraz.

Drží to `CheckMemoryWaitStates` v režime `dc`, prepísaný: šesť inštrukcií
(aj s prefixmi `ED`, `CB` a `DD`, každý je samostatné M1 účtované na inom
mieste jadra) v štyroch nastaveniach M1E a MWI, každé proti prechodu
s oboma vypnutými. Zapisuje len register, ktorý sa medzi prechodmi mení,
inak by zápis jedného prekryl chýbajúci prepočet pri druhom — presne tak
prvá verzia testu prepustila mutáciu. Overené piatimi mutáciami: súčet
namiesto maxima, ignorovaný M1E, prefix `ED` s pevnou jednotkou, chýbajúci
prepočet po `OMCR` a chýbajúci prepočet po `DCNTL` — každá test zhodí.

**Čo zostáva neisté:** M1TE a IOC sa nemodelujú (nikto ich neočakáva) a
nerozlišuje sa, či `/M1` pri potvrdení prerušenia čaká inak. Rozšírená RAM
na 40000h sa v tých meraniach nepoužila.

### 6.60 Čo ešte vydal balík Jiřího Zadražila

Okrem opráv v 6.58 a 6.59 je v balíku (23. 10. 2026, mimo repozitára)
materiál, ktorý stojí sám za seba. Tu je to, čo sa z neho prevzalo alebo
overilo; celý balík sa nikam nedistribuuje.

**Testovacie programy a výpisy zo stroja sú v `tools/eutest/`** (popis
v `tools/README.md`). Generátory dajú bajtovo tie isté COM, aké bežali na
skutočnej Eureke (SHA-256 sedí s tým, čo balík uvádza), a oba výpisy sú
pôvodné súbory zo stroja; EUTEST13 má SHA-256 `45c7efa5…`, rovnaký, aký
uvádza Jiřího porovnávací protokol. Bez nich by sa 6.58 a 6.59 nedali
zopakovať.

**Oba programy dobehnú v emulátore** (25. 10. 2026, sonda, vetva s 6.59):
EUTEST10 aj EUTEST13 skončia `TEST COMPLETE` so skratkou BIOS-u aj bez nej
a všetky prečítané registre sa zhodujú so strojom (P54 `3Ch`/`FCh`, P62
`FFh`/`5Fh`, P63 `1Fh`). Kontrola MLT v EUTEST10 prejde. Časy zo sondy
neznamenajú nič — hodiny stroja idú podľa hostiteľa a sonda beží bez brzdy.

**DCNTL po načítaní programu: `3Ah` na stroji aj bez skratky, `38h` so
skratkou.** Ovládač diskety z ROM nechá v DCNTL bit DIM1 (smer DMA 1,
I/O → pamäť) z posledného čítania. EUTEST13 ho na stroji prečítal ako
`3Ah`; v emulátore bez skratky BIOS-u (`EA4_BEZ_SKRATKY`) tiež `3Ah`,
so skratkou `38h`, lebo skratka na DMA nesiaha. Čakacie bity sú v oboch
rovnaké, takže na rýchlosť to vplyv nemá. EUTEST10 na stroji číta `38h` —
meria po zápise súboru, keď smer ostal opačný. Je to vlastnosť skratky,
nie chyba; kto by porovnával DCNTL so strojom, nech púšťa bez nej.

**Obnovovanie pamäte je potvrdené** — pozri dodatok v 6.45.

**BDOS funkcia 105 v ROM nie je.** Rozdeľovač na `1B025h` má
`LD A,C / CP 2Eh / RET NC` (overené v dumpe), takže každú funkciu od 46
vyššie odmietne bez slova a nič nevykoná. Čo presne volajúci dostane späť,
sa nerozoberalo; Jiří hlási nuly a nedotknutý buffer, aj zo stroja. Program
pre CP/M 3, ktorý si o čas pýta funkciu 105, ho teda nedostane ani na stroji.

Inou cestou sa k nej tiež nedá prísť. Vstup BDOS je `JP C011h` na `C006h`
(vektor na `0005h` nastavuje `196FD`); kód na `C011h` firmvér pri štarte
skopíruje z `1930Fh` (`18099`: `LDIR` 256 bajtov na `C000h`). Ten si odloží
registre, prepne zásobník, namapuje banku BDOS (CBR `0Eh`, CBAR `D0h`, preto
je logické `D025h` fyzické `1B025h`) a skočí na `D000h`, odkiaľ vedie len cez
rozdeľovač vyššie. `CP 69h` v celej ROM nie je.

**Manuál si tu protirečí sám.** `BDOS.8` (súbor vo formáte WordStar, text
treba čítať s orezaným ôsmym bitom) funkciu 105 `bdos_gettime` v tabuľke aj
opisuje: dátum ako počet dní od 1. 1. 1978, hodiny a minúty v BCD, sekundy
v A. Ale knižnice z tej istej diskety, ktoré si vývojár naozaj vkladal,
`A4DOS.LIB` aj `CPM.LIB`, končia na 45 (`bdos_set_error_mode`) a
`bdos_gettime` nepoznajú. ROM sa zhoduje s knižnicami, nie s textom
kapitoly; funkcia 105 bola asi plánovaná alebo z inej verzie firmvéru.
Pôvodná cesta Eureky k času je zariadenie **`dev_rtc`** (`DEVICES.10`),
ktoré prečíta osem registrov hodín do `TIME_BUF`; EUTEST čítajú porty
`90h`–`93h` priamo.

**Úplný test MLT** (`CheckMultiply` v režime `dc`, `nasobenie=`): všetky
dvojice operandov pre BC, DE, HL a SP, 262 144 prípadov, súčin aj to, že
príznaky zostanú. ZEXDOC MLT nepozná, je len pre Z80. Prevzaté z testu
v balíku. Overené mutáciou: zlý súčin pre SP aj nastavovaný príznak Z ho
zhodia.

**Vedľajší nález: token `mount:` v sonde disketu nezapíše.** Pri behu
EUTEST sa ukázalo, že `mount:` vymení disketu bez `settleForSwap`, takže
čo program zapísal, sa do priečinka nedostane — hoci `CLAUDE.md` píše, že
všetky tokeny výmeny čakajú a zapisujú. `ram` a `folder` to robia správne.
Neopravené, je to mimo tejto zmeny (`ea4-dn6`).

**Čo sa neprevzalo:** kópia našich testov klávesnice, testy jadra, ktoré
už kryje režim `dc`, voliteľná diagnostika zvuku (sonda má `wav:`),
spúšťacie skripty balíka a úprava `localtime_r` pre jeho linuxový
harness. Braillovské zmeny a zvuková latencia sa posudzujú samostatne.
Hlásené chyby z balíka sú v beadoch: štvoršípkový vypínací akord na Jiřího
Windows (`ea4-46b`), oneskorenie braillu (`ea4-sk1`), hlásenie Defendera na
staršej zostave (`ea4-jsz`).

### 6.61 Škobrtanie zvuku: najprv merať, potom hĺbka fronty

Jiřího patch 0001 mení cieľ zvukovej fronty `kTargetLatencyMs` z 22 na
65 ms; podložené je to len tým, že používateľ a hudobník na svojom PC pri
počúvaní hudby počuli neplynulosť a pri 65 ms nie. Merania z ich PC v balíku
nie sú. Cena je istá: o 43 ms neskôr všetko, čo je počuť — ozvena klávesu,
začiatok reči, odpoveď na F10 — a to práve pri hlásení o pomalej odozve
braillovskej klávesnice (`ea4-sk1`), ktoré prišlo z tej istej zostavy
s 65 ms. Majiteľ počuje pri hudbe opakovane krátke prasknutie aj u seba,
hudba sa nezasekne.

Na stroji majiteľa v 6.38 fronta nevyschla (najnižšie 16,4 ms, nič
zahodené), praskanie vtedy robil model DAC. Odvtedy sa to nemeralo.

**Čo sa pridalo na meranie.** Premenná `EA4_ZVUK_MS` (10 – 100) zmení cieľ
na jedno spustenie, takže tá istá zostava sa dá porovnať pri 22 aj 65 ms.
Výpis diagnostiky (`F11`, `Ctrl+D`) má zvukový súhrn a pod ním sekundy,
v ktorých sa niečo stalo (`PrintAudioTimeline`); vlákno si každú sekundu
uloží `AudioPlayer::TakeStats` a dĺžku najdlhšieho priechodu, najviac
desať minút. Medzera sa meria dvakrát nezávisle: hĺbka fronty **v
zariadení** pod 1 ms (`DeviceQueuedMs`), a o koľko menej zariadenie
prehralo, než ubehlo času na hodinách počítača (minimum za sekundu, aby
hrubé kroky pozície nevyzerali ako medzery; medián cez sekundy sa odpočíta
ako posun hodín karty). Prázdny priechod — vypnutý stroj — sa za medzeru
nepočíta. Bez výpisu to stojí pár porovnaní na priechod.

**Prvé kolo merania a čo z neho zostalo (25. 10. 2026).** Majiteľ hral
`BACH.MEL` pri 22 a 65 ms a dával výpis vždy, keď počul prasknutie; pri
22 ms ho počul často, pri 65 ms nikdy. Vtedy ešte bol riadok len jeden,
za čas od posledného výpisu, a dve chyby merania sa ukázali až na dátach:

- **Výpis sám zvuk kazí.** Každý vypíše okolo 590 riadkov diagnostiky na
  vlákne emulátora a to stojí asi 320 ms. Potom stroj dobehne dlh naraz
  (strop 250 ms), fronta pretečie nad 120 ms a zahodí sa 51 blokov —
  presne toľko mal každý ďalší riadok. Preto po stlačení `F11`, `Ctrl+D`
  počas hudby škobrtalo niekoľko sekúnd. Odtiaľ časová os a výpis raz na
  konci.
- **„Vyschla“ medzeru neukázal**, ani po 320 ms státí. Do hĺbky sa
  počítal aj `staging_`, rozpracovaný blok, ktorý zariadenie ešte nemá —
  vyhladované zariadenie sa tak tvárilo, že má 1 – 5 ms. Odtiaľ
  `DeviceQueuedMs`.

Čo sa z prvého kola dá čítať aj tak: pri 22 ms klesala fronta (aj s
`staging_`) na 0,2 – 5,5 ms, pri 65 ms najnižšie na 19,9 ms aj s 45 ms
státím od výpisu.

**Druhé a tretie kolo, s časovou osou (25. 10. 2026).** `BACH.MEL` celá,
výpis raz po naběhnutí a raz na konci; prvé dve sekundy za výpisom sú jeho
dozvuk a nerátajú sa. Majiteľov sluch v zátvorke.

- 22 ms, 125 s: medzera v 53 sekundách, priemerne raz za 2,4 s, zvyčajne
  1 – 9 ms, miestami dve-tri sekundy za sebou (počul každé dve sekundy,
  chvíľami každú pol sekundu).
- 30 ms, 77 s: dve medzery po 2,5 ms (počul jedno-dve zaškobrtnutia).
- 40 ms, 79 s: žiadna (počul asi štyri — kratšie než 1 ms, ktoré detektor
  neukáže, alebo prechody v samotnej hudbe; nerozhodnuté).
- 50 ms, 76 s, a 65 ms, 77 s: žiadna (nepočul nič).

Pri všetkých hĺbkach slučka stíhala (najdlhší priechod do 5,5 ms), nič sa
nezahodilo a fronta **vo waveOut** neklesla pod 12 ms ani pri 22 ms —
„vyschla“ zostal na nule. Medzery teda nevznikajú v emulátore ani vo
fronte, ktorú vidí, ale až za waveOut: waveOut je na Windows 10 obal nad
WASAPI s vlastnou medzivrstvou, pozíciu hlási hrubo a zvukový systém z nej
kŕmi po svojich kusoch, takže 12 ms vo waveOut nestačí. Koľko stačí, závisí
od ovládača — u majiteľa medzi 30 a 50 ms. Niekoľko „medzier“ okolo 30 ms
pri náraste fronty (22 ms, sekundy 58 a 88) sú začiatky a konce skladby,
nie vyhladovanie. Detektor sa s majiteľovým sluchom zhodol pri 22, 30, 50
aj 65 ms. Výpisy sa neuchovávajú; čísla, na ktorých záleží, sú tu.

**Záver.** Hlbšia fronta problém naozaj rieši, takže príčina je potvrdená,
ale 65 ms je len hodnota, o ktorej vieme, že stačí, a každá milisekunda
navyše je oneskorenie ozveny, reči aj klávesnice. Prispôsobivý cieľ nad
waveOut by bol heuristikou nad nepresným meraním. Ďalší krok, rozhodnutie
majiteľa: nahradiť waveOut zdieľaným WASAPI v `AudioPlayer` s tým istým
rozhraním — `GetCurrentPadding` hovorí presne, koľko leží priamo vo
vyrovnávacej pamäti zvukového systému — a odmerať tou istou diagnostikou
pri 22 a 30 ms. Jiřího patch 0001 sa uzavrie podľa toho.

**WASAPI — vyriešené (25. 10. 2026).** `AudioPlayer` je teraz zdieľané
WASAPI na predvolenom zariadení s tým istým rozhraním; slučka, riadenie
tempa aj diagnostika sa nezmenili. Každý priechod zapíše, koľko sa zmestí;
hĺbku hovorí `GetCurrentPadding`, pozíciu pre detektor medzier
`IAudioClock`. Formát prevedie sám zvukový systém
(`AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM`, v hlavičkách MinGW chýba a je
dodefinovaný), takže stroj ďalej dáva mono 16 bitov 48 kHz. Zmenu
predvoleného zariadenia waveOut sledoval sám, tu sa pýta raz za sekundu, a
stratené zariadenie sa otvorí znova. Každý nový prúd — pri štarte, resete
aj zmene zariadenia — dostane hneď cieľovú hĺbku ticha (`prefillMs`); inak
by ho dva percentá riadenia tempa plnili asi sekundu a zvukový systém by
celý ten čas hladoval. Na tichom teste prvá sekunda bez vyschnutia, predtým
tri. `-lwinmm` z linkovania vypadlo, nič iné ho nepoužívalo.

Overené dvakrát. Tichý test na stroji majiteľa (nuly, takže nič nepočuť;
skript mimo repozitára): pri cieli 22 ms ustálená fronta najnižšie 15,8 ms,
bez medzier, a úmyselné 50 ms státie detektor ukázal ako jedno vyschnutie
a 30 ms medzery. Potom majiteľ, 22 ms, 265 s čítania textu a celá
`BACH.MEL`: **žiadna medzera** okrem dvoch sekúnd dozvuku výpisu na
začiatku, a nepočul žiadne prasknutie. Pri tom istom cieli dával waveOut
medzeru priemerne raz za 2,4 s.

Výchozí cieľ preto zostáva **22 ms** a oneskorenie sa nemení. Jiřího patch
0001 (65 ms) sa neprevezme: odstraňoval ten istý príznak za cenu 43 ms
oneskorenia všetkého, čo je počuť. Že to bolo práve vo waveOut, ukázala až
diagnostika, ktorú si jeho zmena vynútila. `EA4_ZVUK_MS` a časová os
zostávajú — na overenie u Jiřího používateľa a na každý ďalší stroj, kde by
zvuk škobrtal.

**Doplnené pri prehliadke PR (30. 10. 2026).** `Open` pri zlyhaní `Start` nechá
enumerátor, takže nedostupné zariadenie sa skúša ďalej; predtým by reset
v takej chvíli nechal stroj nemý až do reštartu. Časová os sa vypíše aj pri
ukončení.

**Zapnutie z vypnutého stavu fronta nehladuje, ale pretečie.** Prehliadka
predpokladala opak: prúd sa pri zapnutí znovu neotvára, tak sa zdalo, že sa
vyprázdnená fronta bude plniť sekundu. Výpis majiteľa to vyvrátil: v sekunde
zapnutia fronta 103 – 111 ms, zahodených 37 blokov (185 ms), najdlhší priechod
20 ms. Vypnutý stroj má `guestClock` pripnutý štvrť sekundy pred počítadlom
cyklov (strop dlhu v `EmulatorThread::Run`), takže po zapnutí odbehne 250 ms
hneď. Začiatok štartovacích tónov sa tak zahodí a fronta klesá k 22 ms až za
niekoľko sekúnd. Majiteľ to nepočul ako chybu. Strop dlhu je starší než
WASAPI, preto to PR nerieši; evidované v beade.

**Čo sa malo odmerať.** Či počuteľné prasknutie sprevádza vyschnutá fronta
alebo dlhý priechod; ak nie, príčina je inde (ovládač, mixér Windows,
model) a hĺbka fronty ju nevyrieši. Odpoveď vyššie: ani jedno z toho, ale
medzera za waveOut, ktorú hĺbka fronty rieši.

### 6.62 Držané klávesy pri otvorení ponuky

Druhá polovica Jiřího patchu 0003; prvú, zlučovanie stavov akordu, nahradila
oprava v 6.57. Táto mala dve časti a prevzatá je len jedna.

**Prevzaté: ponuka pustí, čo je držané.** Pri `F12` (alebo kliknutí do
ponuky) okno fokus nestratí, takže `WM_KILLFOCUS` nepríde, ale klávesnicu
si vezme slučka ponuky a pustenia klávesov, ktoré sú ešte dole, idú jej.
Okno teraz na `WM_ENTERMENULOOP` pošle `PostFocusLost()`, tak ako pri strate
fokusu. Že zaseknutý kláves nie je neškodný, je odmerané na modeli
v textovom procesore: držaná šípka sa cez typematic ROM opakuje — prvý kód
po sekunde, potom asi 7,5 za sekundu, 31 kódov za päť sekúnd — a kurzor by
počas otvorenej ponuky ušiel. Držaný bod sám nič nenapíše (akord sa odovzdá
až pri pustení), ale pridal by sa do ďalšieho akordu napísaného po
zatvorení ponuky. `ForgetStaleHeld` to nezachráni: beží až na ďalšej
klávesovej udalosti a len po dvoch sekundách ticha. Že slučka ponuky
pustenie naozaj berie, overil majiteľ v okne (27. 11. 2026): v textovom
procesore držať šípku vľavo, stlačiť `F12`, šípku pustiť pri otvorenej
ponuke a počkať tri sekundy. Predchádzajúca zostava počas ponuky posúvala
kurzor ďalej, nová mlčí. Test v sade na to nie je — okno nemá pokrytie.

**Neprevzaté: zahodenie fronty pri strate fokusu a zmene režimu**
(`ClearHeldMembrane`). V balíku riešilo, aby Eureka nedopisovala do
otvorenej ponuky to, čo sa nahromadilo pri rýchlom písaní. Po 6.57 sa už
nehromadí nič: stavy po ceste prejdú hneď a vo fronte čaká najviac to, čo
stojí za bodom obratu, kým ten nevydrží 55 ms — vrchol akordu a prázdna
matica za ním, spolu najviac asi 110 ms.
Zahodiť ich by naopak stratilo akord, ktorý ROM ešte neprevzala, a ticho.
Strata fokusu preto zostáva taká, ako bola: držané klávesy sa pustia
(`RecomputeHeldMembrane` s prázdnym stavom) a čo je vo fronte, dobehne.

### 6.63 Hodiny ICM7170: model upravený podľa merania na skutočnej Eurece

**Zmerané na skutočnej Eurece a model upravený 31. 12. 2026** (`ea4-i88`
zavretý). Rozdiely nižšie popisujú stav spred úpravy.
Podnet je rozbor od Jiřího Zadražila (27. 10. 2026, `podklady/`, mimo gitu).
Jeho tvrdenia sú tu overené znova; meranie z 30. 12. 2026 je na konci sekcie
a **rozhoduje pred datasheetom aj manuálom**.

**Obvod je doložený.** `SERVICE.3` na vývojárskych disketách: „U17
(ICM7170)“. Datasheet v repozitári nie je; čítaný bol Intersil FN3019
Rev. 6.00 z novembra 2003
(`https://www.renesas.com/en/document/dst/icm7170-datasheet`), teda revízia
novšia než stroj.

**Čo robí ROM.** Nájdený zapisovač alarmových registrov je jeden, `0DA5B`
(hľadané boli len `LD BC,nn` s číslom portu; volania BIOS-u pri
`19CAC`–`19CBD` pustia program len k stavu, maske a príkazu, nie
k `190h`–`197h`). Do stotín a dňa v týždni píše `80h`, do
sekúnd `80h`, ak `C43Fh` nie je 1; rok, mesiac, deň, hodinu a minútu píše
vždy skutočné. Potom `rtc_mask` = `01h` a `rtc_command` = `1Ch`. Vetva pri
`0DAA8` budík vypína: prečíta `rtc_status`, spraví `AND FEh`, zapíše to do
`rtc_mask` a do príkazu dá `0Ch`. Alarmové registre nechá, ako boli.

**Rozdiely proti datasheetu:**

1. **Hodinový alarm maskuje bit 6, nie bit 7** (tabuľka 3). `RtcAlarmMatches`
   berie bit 7 pri všetkých ôsmich. ROM hodinu nikdy nemaskuje, takže sa to
   dá spozorovať len programom, ktorý si alarm zapíše sám.
2. **Zamaskované stotiny sa porovnávajú ako `00`** (všeobecné poznámky,
   bod 6). My ich ignorujeme. ROM ich maskuje vždy. Keď sú zamaskované aj
   sekundy, z toho istého pravidla vyplýva zhoda raz za sekundu po celú
   minútu — to je odvodenie, datasheet taký príklad neuvádza. My hlásime
   jednu hranu za minútu.
3. **Stavové bity sa nastavujú bez ohľadu na masku** (strana 8 a bod 6
   poznámok). `UpdateRtcEvents` ich maskuje, a to podľa prílohy H
   (`IOPORT.H`: „Whenever one of the events in rtc_mask occurs the
   corresponding bit in rtc_status is set“). Tu si teda výrobca obvodu
   a Robotron protirečia.
4. **Bit 7 stavu** datasheet viaže na skutočné prerušenie, teda na bit 4
   príkazu aj bit masky. Príloha H píše „regardless of the state of the
   interrupt enable bit“ a náš model ide podľa nej. V prečítaných miestach
   ROM sa bit 7 netestuje.

**Čo znamená bod 3 na stroji.** Meranie potvrdilo, ako sa správa obvod; čo
s tým robí firmvér, je odvodené z ROM a manuálu, nezmerané:

- Vypnutý budík, ktorého čas potom príde, nastaví bit 0. Heartbeat
  (`1D354`–`1D36C`) by mal zavolať obsluhu diára; `SYSJUMPS.11` o nej píše, že
  bez čakajúceho budíka neurobí nič. **Na stroji neoverené:** čo spraví
  zapnutie rukou s takto nastaveným bitom (`180C2`, `ea4-60n`, viď „Úprava
  modelu“ nižšie).
- `0DAA8` do masky zapíše aj periodické bity. Pri `rtc_command` = `0Ch`
  prerušenie povolené nie je, takže by sa to nemalo prejaviť.
- Program, ktorý pri nulovej maske čaká na sekundový bit, na stroji dobehne;
  v starom modeli nedobehol.

**Meranie: `tools/clktest/CLKTEST.COM`** pokrýva všetky štyri body naraz.
Masku si zapisuje sám, do počítadiel `90h`–`97h` nepíše, na konci vráti
alarmové registre a zavolá `schedule_alarm`. Riadky výsledku a čo v nich
ktorý model dáva, sú v `tools/README.md`.

Najprv bol overený v emulátore (30. 12. 2026). So starým modelom dal jeho hodnoty,
s dočasnou kópiou zdrojákov prerobenou podľa datasheetu (tu vymenované body
a okamžitá zhoda po zápise alarmu) sa všetky riadky, kde sa modely majú
líšiť, zmenili. Budík nastavený na 23:30 bol po behu v alarmových registroch
aj maske rovnaký ako pred ním.

**Pri tom sa ukázala aj súvisiaca vec.** V starom modeli každý zápis do
`190h`–`197h` porovnal komparátor a existujúcu zhodu pohltil (`machine.cpp`,
vetva `kRtcRamBase`), aby ju nevyrobil napoly zapísaný alarm. Priamy zápis
alarmu, ktorý sa už v tej chvíli zhodoval, preto nič neohlásil (riadok `M1`).
Meranie ukázalo, že skutočný obvod ho ohlási.

#### Meranie na skutočnej Eurece (30. 12. 2026)

Luboš Krejča pustil `CLKTEST` dvakrát (`podklady/clk00.txt`, `clk01.txt`).
Oba behy dávajú to isté okrem časov. Prvý:

```
OLD=800D00800C1E1A80 NOW=200C130E0C1E1A02
F0 C=0C M=00 A=8011808080808080 ST=0E N=00
F1 C=0C M=00 A=000C808080808080 ST=0F N=02 1000 1100
B1 C=0C M=02 A=8011808080808080 ST=06 N=00
B2 C=1C M=02 A=8011808080808080 ST=8E N=00
B3 C=1C M=00 A=8011808080808080 ST=06 N=00
H1 C=0C M=01 A=000C808080808080 ST=0F N=02 1300 1400
H2 C=0C M=01 A=0011808080808080 ST=0E N=00
H3 C=0C M=01 A=0051808080808080 ST=0F N=01 1700
H4 C=0C M=01 A=0011808080808080 ST=0E N=00
M1 C=0C M=01 A=800C808080808080 ST=0F N=01 194F
M2 C=0C M=01 A=000C808080808080 ST=0F N=03 1E00 1F00 2000
M3 C=0C M=01 A=500C808080808080 ST=0F N=03 2050 2150 2250
NEW=800D00800C1E1A80
```

Čo z toho platí o obvode:

- **Bod 1 potvrdený.** `H3` (bit 6) budík ohlási, `H4` (bit 7) nie. Bit 7 sa
  do registra hodiny navyše **vôbec neuloží**: zapísané `91h` sa číta ako
  `11h` (v starom modeli `92h`, hodina behu bola o jednu iná). „U nás“ v tomto
  zozname znamená model spred úpravy.
- **Bod 2 vyvrátený.** `M1` ohlási budík raz a nie každú sekundu pri
  stotinách `00`, takže zamaskované stotiny sa ignorujú, ako u nás.
- **Priamy zápis už zhodného budíka sa ohlási raz, hneď** (`M1` `N=01` pri
  prvom čítaní; u nás `N=00`). Pohltenie zhody pri zápise je teda nesprávne
  aspoň pre takýto zápis.
- **Bod 3 potvrdený.** `F0` a `F1` nastavujú stavové bity pri nulovej maske.
  Príloha H (`IOPORT.H`) tu pre skutočný obvod neplatí.
- **Bod 4 potvrdený podľa datasheetu.** Bit 7 je nastavený len v `B2`; v `B1`
  s nepovoleným prerušením nie. Ani toto nesedí s prílohou H.

Budík bol po oboch behoch v registroch obnovený (`NEW` = `OLD`). Meraný je
**jeden stroj** (nevieme, ktorá z jeho dvoch Eureiek). Luboš navyše potvrdil
(cez majiteľa, 31. 12. 2026), že budík nastavený pred testom zostal po ňom
nastavený správne.

#### Úprava modelu (31. 12. 2026)

- Register hodiny bit 7 neukladá a maskuje sa bitom 6.
- Stavové bity sa nastavujú bez ohľadu na masku; bit 7 len s maskou **aj**
  s bitom 4 príkazu. `WakeOnAlarm` je ten istý vývod, takže chce obe tiež.
- Zápis do alarmového registra už zhodu nepohltí. Len ju zabudne, keď obsah
  prestane sedieť, a porovnanie odloží o 5 ms, aby napoly zapísaný alarm
  (`0DA5B` píše osem registrov po jednom) nezazvonil. **Čo s ním robí
  skutočný obvod, zmerané nie je.**

S hodinami dočasnej kópie odvodenými od cyklov dá `CLKTEST` na novom modeli
v každom riadku to isté ako skutočná Eureka. Drží to `integration_test dc`
(`hodiny=`, `CheckRtcChip`) a `budik` (zobudenie chce povolené prerušenie);
sedem mutácií, každé pravidlo zvlášť, ich zhodí.

**Doplnené pri zlúčení PR 17 (31. 12. 2026):** pre odklad o 5 ms to neplatilo.
Test čakal po napoly zapísanom alarme len 1 ms, takže model bez odkladu ním
prešiel. Čaká teraz tesne pod 5 ms a tá mutácia ho zhodí.

**Čo robí firmvér** (starý a nový model vedľa seba, sondou): budík na bežiacu
minútu sa nespustí v slučke — ROM ho naplánuje na ďalší deň; po zazvonení sa
v tej istej minúte neopakuje a po vypnutí v nej stroj nezobudí; budík
a odbíjanie na tú istú minútu zaznejú raz, rečou aj zvukom rovnako.

**Jeden rozdiel, v stroji nezmeraný (`ea4-60n`).** Majiteľ sa 31. 12. 2026
rozhodol nechať nové správanie, lebo je bližšie k zmeranému obvodu; výnimka
pre zapnutie sa nepridáva, kým to nerozhodne meranie. Budík sa v menu nastaví
a zruší (`Shift+F3` a prázdny Enter, stroj povie „budík je vypnut“; pôvodne tu
stál medzerník, ten z klávesnice PC budík nezruší, zmerané sondou). Alarmové
registre si čas **nechajú** a maska má bit 0 vypnutý. Kým stroj beží aj keď čas príde vypnutému, je ticho na
oboch modeloch. Ale **zapnutie v minúte zrušeného budíka**: starý model
zostal zapnutý, nový sa **hneď sám vypne** (`C45Ah` = `FFh`), aj pri druhom
pokuse; po uplynutí minúty sa už zapne. Po `PowerOn` totiž prvá kontrola
nájde zhodu, bit 0 sa nastaví aj bez masky a `180C2` zavolá
`.service_alarm1`, ktorý po obslúžení stroj uspí.

**To isté platí pre štart emulátora s obnovenou pamäťou** (zmerané pri zlúčení
PR 17 na starom aj novom modeli). Snímka nesie alarmové registre, ale nie
`rtc_mask` ani `rtc_command`, tie sú po štarte procesu nulové. Starý model
preto bit 0 pri štarte nenastavil nikdy, nový ho nastaví, keď sa čas zhoduje:

- Štart v minúte **nastaveného** budíka: starý model ho mlčky preskočil na
  ďalší deň, nový ho odzvoní, a keď nikto neodpovie, stroj sa vypne. Je to
  správanie zapnutia v tej minúte bez ukončenia emulátora, kde to tak robil
  aj starý model.
- Štart v minúte **zrušeného** budíka: stroj sa hneď vypne a nič nepovie.
  O päť minút už naštartuje normálne.

Skutočný obvod má napájanie stále, takže bit pravdepodobne nastaví už vtedy,
keď je stroj vypnutý, a Eureka by sa mohla vypnúť pri **prvom zapnutí
kedykoľvek potom**. My `rtc_status` v `PowerOn` nulujeme, takže toto
nemodelujeme. **Merať na stroji:** nastaviť budík o dve minúty, zrušiť ho
prázdnym Enterom a počkať na „budík je vypnut“, vypnúť, (a) zapnúť v tej minúte, (b) zapnúť o päť minút.

### 6.64 CCF, DAA, RLD a RRD sa na Eureke správajú ako na Z180, nie ako na Z80

**Opravené 30. 12. 2026.** Jadro ich počítalo ako Z80. Podnet, meranie aj
patch sú z balíka Jiřího Zadražila (11. 11. 2026, `podklady/`, mimo gitu).
Pred opravou bol jeho program `EUCPU2.COM` pustený na **našom neopravenom**
emulátore a porovnaný s výpisom zo skutočnej Eureky; líšili sa všetky štyri
inštrukcie. S opravou sa 2 048 výsledkov DAA a 16 surových riadkov CCF
zhoduje bajt na bajt a počty nezhôd RLD a RRD sú nulové. Zdroje programu
boli prečítané a COM sa z nich postaví bajt na bajt
(SHA-256 `ab51e9aa…13b4e63`).

**Čo robí stroj a čím je to doložené:**

- **CCF dáva H=0** (Z80 doň kopíruje predošlé C). Oba procesorové manuály
  (6.33 bod 6) a meranie. Poznámka Zilogu AN971800100 medzi odlišnosťami
  od Z80 CCF neuvádza, rozhodlo teda meranie.
- **RLD a RRD nastavujú S, Z, P podľa bajtu, ktorý zostal v (HL)**, nie
  podľa A. AN971800100, strana 6-2, a meranie: 768 prípadov na každú
  inštrukciu v oboch priechodoch. Surové príznaky výpis neukladá, len počet
  nezhôd s maskou `D7h`.
- **DAA** má vlastné pravidlo (`daa_z180` v `z80.c`): podtečenie pri
  odčítaní nastaví C a pri H=1 sa pre `9Ah`–`9Fh` nepridáva korekcia
  vyššej číslice. AN971800100 potvrdzuje len prípad `DEC 00` → `F9h`
  (Z80 dá `99h`); zvyšok tabuľky stojí na meraní **jedného stroja**. Tabuľka
  je úplná — 256 hodnôt A krát osem kombinácií N, H, C. Po sčítaní a
  odčítaní platných BCD čísel dáva Z180 aj Z80 rovnaké A aj príznaky
  S, Z, H, P/V, N, C; líšia sa len bity 3 a 5.

**Čo doložené nie je:**

- **Bity 3 a 5.** V žiadnom meranom vstupe neboli v F nastavené, takže pri
  CCF a DAA sa „nulujú sa“ a „nechávajú sa“ nedá rozlíšiť; model ich
  nuluje. Pri RLD a RRD sa neprejavili vôbec a zostali, ako boli.
- **Pôvod výpisu:** Eureka Luboša Krejču. Balík hovorí len „Lubošova“;
  majiteľ potvrdil (30. 12. 2026), že iný Luboš v komunite teraz nie je.

**Potvrdené druhým meraním** (`ea4-7er` zavretý). Luboš pustil náš balík
s `EUCPU2.COM` dvakrát (30. 12. 2026). Program, zdroje a prvý výpis sú
v `tools/eucpu2/`.
Ten istý program v opravenom emulátore s diskom cez ovládač z ROM
(`EA4_BEZ_SKRATKY`) a s hodinami dočasnej kópie odvodenými od cyklov dal **všetkých
592 riadkov zhodných**, okrem čítaní hodín a časov. `DCNTL` pri štarte je na
oboch `3Ah` (so skratkou BIOS-u `38h`, lebo ovládač nebežal). Tri časované
slučky trvajú na oboch 1,38, 1,64 a 1,73 s v medziach 0,01 s, takže čakacie
stavy (6.59) sedia tiež. Či to bola iná z jeho dvoch Eureiek než prvý raz,
nevieme.

**Prejaví sa to?** Vo vstavanom softvéri pravdepodobne nie, ale skúška bola
tenká: `sweep` každú funkciu len otvoril a stlačil Escape, v BASICu boli
dva príkazy a v kalkulačke prešiel jediný výraz (`100/7`), ďalšie dva
odmietla tak, ako boli napísané. DAA, RLD ani RRD sa pri tom nevykonali ani
raz. CCF beží často, ale jeho H sa prejaví len pri DAA hneď po ňom. Týka sa
to skôr programov z diskety.

**Kde to je.** Prepínač `z80::z180_alu`: stroj ho zapína v `PowerOn`, holé
jadro ho má vypnutý, aby ZEXDOC ďalej porovnával so Z80. Drží to režim
`dc` (`CheckZ180Alu`), na stroji a proti hodnotám z výpisu, nie proti
pravidlu v jadre; overené mutáciou na piatich miestach. ZEXDOC po zásahu:
67 skupín OK.

Z balíka sa **neprevzalo**: druhý patch (dokumentácia pod číslom 6.62, ktoré
je obsadené) a `EUDISK3` — jeho výpis je z nedokončeného behu, ktorý sám
balík pripisuje napájaniu.

## 7. Nástroje

V `tools/`, čistý Python 3, bez závislostí. ROM sa berie z `$A4ROM`.

| nástroj | čo robí |
|---|---|
| `z180dis.py` | disassembler Z80/Z180 (knižnica) |
| `z180len.py` | dĺžky inštrukcií (knižnica) |
| `dis.py LO:HI …` | disassembluje rozsahy fyzických adries |
| `strings_kam.py MIN LO HI` | reťazce s dekódovaním Kamenických |
| `rommap.py` | entropia a zloženie ROM po 4 KB blokoch |
| `ports.py` | mapa I/O portov lineárnym rozmetaním inštrukcií |
| `latches.py` | všetky odkazy na tiene latchov + súhrn po bitoch |
| `melodies.py` | vyrenderuje melódie z ROM do `audio/melodie/` |
| `check_io_names.py` | overí `src/eureka_io.h` proti `IOPORT.LIB`, `IOREG.LIB`, `SYSEQU.LIB` a `KB.H` |
| `drive_steps.py IN OUT T0 T1 KROK…` | vystrihne kroky hlavičky z nahrávky mechaniky a odčíta z nich šum točenia (6.54) |
| `eutest/` | generátory EUTEST10/13 od Jiřího Zadražila, ich výpisy zo skutočnej Eureky a porovnanie výpisov (6.60) |
| `clktest/` | `CLKTEST.COM` so zdrojákom: správanie obvodu hodín na skutočnej Eurece (6.63) |
| `eucpu2/` | `EUCPU2.COM` od Jiřího Zadražila s generátorom a výpisom zo skutočnej Eureky: CCF, DAA, RLD a RRD (6.64) |

Príklad:

```
set A4ROM=C:\b\a4rom.dmp
python tools\dis.py 19837:19880
python tools\strings_kam.py 8 0xd000 0xe000
```

---

## 8. Ako pokračovať

Poradie podľa pomeru prínos/námaha:

**Hotové 26. 8. 2026: default zrušený** (6.11), a s ním parkovanie,
zachytávanie konzolového vstupu aj `RenderIdle`. Malo to riešiť tri hlásené
chyby — hladujúce funkčné klávesy, ukladanie v BASICu a medzerník, ktorý
nezastaví hudbu. Deväť testov prechádza a majiteľ to odskúšal aj ručne.

**Hotové 27. 8. 2026: GUI** (6.18) — okno, ponuka, akcelerátory, vlastné
vlákno emulátora a dva skutočné dialógy. Deväť testov ďalej prechádza.
Výmena diskety za behu a sloty rýchlej voľby pribudli 28. 8. 2026 (6.22);
z pôvodného zoznamu zostáva len to, ktoré prepínače dialógu `Nastavenia`
majú beh prežiť. Podrobnosti sú v `HANDOFF-archiv.md` 6.18, otvorené kusy
v 6.18 tu.

**Hotové 27. 8. 2026: doplnok pre NVDA** (`nvda-addon/`) — čítačka spí nad
oknom stroja a len nad ním, takže ponuka a dialógy sa čítajú ďalej.
Odskúšané v ostrom používaní; doplnok sa od začiatku používa aj ladí
a funguje, ako má (potvrdené 7. 9. 2026). Rozbor je na konci 6.18. Pozor
len na vývojovú slučku: beží zo scratchpadu, takže zmena v repozitári sa
neprejaví, kým sa modul nenakopíruje (`build-addon.bat scratchpad`)
a nenačíta znovu (`NVDA+Ctrl+F3`).

**Hotové 14. 9. 2026: posuvníky hlasitosti a rýchlosti reči** (6.34,
`ea4-06x`) — model, nastavenia, ponuka, skratky, dialóg, tón na konci
posuvníka a hlásenie v doplnku NVDA. Otvorené zostáva hlavne to, kam siahal
skutočný posuvník rýchlosti (6.34, Otvorené).

1. **Sonda na klávesnicu** (6.18, koniec) — dva krátke `.COM` programy
   cez `dev_kb` a `con_ctl_getkey`, ktoré ohlásia prijatý kód. Bez ich dát
   sa nedá rozhodnúť, ktoré medzerníkové akordy sú voľné na ovládanie
   emulátora, lebo Space+body456 je Eurekin vlastný prefix Ctrl. Krátke a
   odblokuje to väčšiu vec. Pozor aj naďalej na to, že ROM na exterke
   Ctrl+písmeno rešpektuje (`1DE0E`), takže každá ďalšia taká skratka
   berie hosťovi jeden riadiaci znak.
2. **Hudba hrá o 14,5 % pomalšie** (6.10). Zmerané; hľadá sa okolo dvoch
   percent zle započítaných cyklov v obsluhe generátora tónov. Pozor na
   páku 8 : 1 — tempo reaguje osemkrát citlivejšie než cena obsluhy.
   **Doplnené 12. 9. 2026:** model má doklad od výrobcu — Z180 plus jeden
   T-stav na cyklus M1 (`KEYSCAN.MAC`, `rtc_ctl_wait_de_ms` na `19CD9`)
   trafí znelku bez kalibrácie a model čakania na ROM padá na pulznej
   voľbe. Podrobne v dodatku k 6.10; ďalší krok je zaviesť ho do jadra.
   **Zavedené 12. 9. 2026:** znelka je zo 14,5 % pomalšie na asi 3,7 %
   rýchlejšie, vypočuté a prijaté. Zostáva rozhodnúť o čakacích stavoch
   `TMDR0L`, až keď to vypočujú aj iní.
   **Uzavreté 20. 9. 2026:** druhá, nezávislá nahrávka skutočného stroja
   dala `TMDR0L` = 3 a znelka sedí na **0,2 %**; reč sa nepohla (0,03 %).
   Tento bod je hotový, bead `ea4-9an` zavretý.
3. **Umŕtvená klávesnica po čase** (6.9) — čaká na postup na
   reprodukciu; bez neho je to beh naslepo. Prvá stopa, ktorá sa dá
   sledovať bez neho, sú `C598h`/`C599h` (viď 6.9). Pozor: kým nebol
   modelovaný vypínací strob, päť minút nečinnosti stroj potichu zabilo,
   takže časť starších pozorovaní „po čase prestane reagovať" môže byť
   práve toto. **Časť z toho už mohla spadnúť s GUI:** `WM_KILLFOCUS` teraz
   pustí všetko deterministicky a `ForgetStaleArrows` je len poistka.
   Skúsiť to znovu skôr, než sa bude hľadať inde.
4. **Zachovanie RAM medzi behmi** (6.15) — rozhodnuté, nespravené.
   Vypnutie je hotové a `C45Ah` už nesie značku, ktorú na to ROM sama
   používa. Oplatí sa rozhodnúť naraz s uchovaním nastavení (6.18).
   Od 9. 9. 2026 k tomu vedie kratšia cesta: vypnutý stroj zostáva
   v okne aj s RAM (6.31), takže **teplé zapnutie** sa dá odmerať bez
   toho, aby čokoľvek prežilo proces (`ea4-aip.1`).
   **Ten krok je hotový ešte v ten deň** — `EurekaMachine::PowerOn()`,
   tokeny sondy `vypni`/`zapni`/`studeno` a `Stroj` → `Zapnúť Eureku`
   v ponuke; odmerané je, že firmvér nadviaže.
   **Doplnené 10. 9. 2026: prežitie procesu je hotové, epic `ea4-aip`
   uzavretý.** `SaveSnapshot`/`LoadSnapshot` so snímkou do `pamat.bin`,
   MD5 ROM v hlavičke, osem bajtov `rtcRam_` v nej, zmeškaný budík
   odmeraný (`ea4-oti`) a prepínač „Pamäť" v Nastaveniach (`ea4-dh1`,
   kľúč `zachovat-ram`). Podrobne v 6.15. Otvorené zostáva len doloženie
   relogovania po ceste vypnutie–zapnutie (`ea4-rwe`).
5. **Správa diskiet** (6.22) — **celá spravená** 9. 9. 2026 a stiahnutá
   do archívu; čo sa kedy urobilo, je tam. Otvorené z nej zostalo len
   doloženie: že sa EurekaDOS po výmene preloguje sám, je odmerané
   (koniec 6.17), zatiaľ ale len ručne (`ea4-rwe`), a chýba test cez ROM
   na hromadné kopírovanie, ktoré je najtvrdšia skúška celej správy
   diskiet (6.24, `ea4-442`).
6. **Prerenderovať `audio/`** — **hotové 10. 9. 2026 (`ea4-upc`)**:
   `tools/speech_wav.py` renderuje dáta reči pri 7493 Hz (φ/(20·41),
   RLDR0=`28h`) a `tools/melodies.py` prešiel na 11 378 Hz (φ/540, 6.10)
   namiesto hádaného 22050. Podrobne v 6.1 „Čo zostáva“.
7. **Formáty súborov z `FILE-FMT.D`** — telefónny zoznam, diár, melódie,
   databáza a texty sa dajú konvertovať do a z hostiteľských formátov.
   Doteraz to nešlo, lebo formáty neboli známe.
8. **Zahodené zápisy na 1C1FA** (6.2) — krátke, ale treba disassemblovať
   cestu adresára disku.
9. **Sériová relácia** — odblokuje `B0h` bit 7, `A8h` bity 2 a 5 a
    rozhodne otázku 6.3.
    **Čiastočne hotové 29. 9. 2026:** tlač je odmeraná a otázka 6.3 pre ňu
    rozhodnutá — pripravenosť je `A8h` bit 2, tlačiareň je na ASCI1 a bit 7
    `B0h` pri tlači stojí správne (6.3, 6.4). Bit 5 zostáva otvorený.
    Pokračuje sa modelom kanála 1, epic `ea4-7zw`. Komunikácia je XMODEM
    na tom istom kanáli, overený prenosom medzi dvoma strojmi (6.53).

### Čím sa dá testovať

Manuálová disketa priniesla dobové binárky. `tests/integration_test.cpp`
v režime `com` očakáva `READ.COM` v priečinku disku — je
v `eurekatech/TECHMAN1/READ.COM`. Obidva integračné testy prechádzajú:

```
integration_test ROM DISK_FOLDER bas   -> PASS
integration_test ROM DISK_FOLDER com   -> PASS (196 BIOS čítaní)
integration_test ROM DISK_FOLDER kbd   -> PASS (klávesy, braille, PC)
integration_test ROM DISK_FOLDER power -> PASS (vypnutie štyrmi kurzormi)
integration_test ROM DISK_FOLDER dc    -> PASS (výstup po reči sadne na ticho, DAC na 88h–8Fh)
integration_test ROM DISK_FOLDER rtc   -> PASS (budík sa nastaví a zazvoní)
integration_test ROM DISK_FOLDER hudba -> PASS (medzerník zastaví znelku)
integration_test ROM DISK_FOLDER format-> PASS (Shift+F8 naformátuje prázdnu)
integration_test ROM DISK_FOLDER wp    -> PASS (zámok číta, zápis odmietne)
integration_test ROM DISK_FOLDER hlaseni -> PASS (tri stavy mechaniky, tri vety)
integration_test ROM DISK_FOLDER snimka -> PASS (RAM do súboru a späť, tri odmietnutia)
integration_test ROM DISK_FOLDER akord -> PASS (postupné skladanie akordu bodmi)
integration_test ROM DISK_FOLDER budik -> PASS (budík zobudí vypnutý stroj a uspí ho)
integration_test ROM DISK_FOLDER trap  -> PASS (TRAP.COM povie „pred ahoj“, nie „po“)
integration_test ROM DISK_FOLDER zvuk  -> PASS (rekonštrukcia DAC, odstup šumu nad 55 dB)
disk_test                              -> PASS (214 kontrol, bez ROM)
codec_test                             -> PASS (bez ROM)
settings_test                          -> PASS (75 kontrol, bez ROM)
```

Všetkých **osemnásť** naraz spustí `run-tests.bat`: paralelne, s jedným
súhrnom na konci a nenulovým návratovým kódom, keď čokoľvek zlyhá. Priečinok
diskety si pripraví sám, takže ručne netreba nič.

Ten počet je jediné miesto, kde sa tento zoznam dá overiť zvonka, a preto tu
stojí číslom: keď režim pribudne do `MODES` v `Makefile` a sem nie, rozdiel
nevidno inak než spočítaním riadkov `PASS`. Presne to sa aj stalo — `wp`
tu chýbal a text hovoril „jedenásť“, kým `run-tests.bat` už dávno púšťal
dvanásť procesov. Trinásty je `hlaseni` (6.30), štrnásty `snimka` (6.15),
pätnásty `akord` (ea4-v1j, 11. 9. 2026) a šestnásty `budik` (6.32, v ten
istý deň). Sedemnásty je `trap` (6.33 bod 5, 18. 9. 2026), osemnásty `zvuk`
(6.38, 22. 9. 2026).

Pozor: `com` potrebuje `READ.COM` v priečinku disku a bez neho zlyhá.
Netreba ho hľadať — je v `eurekatech/TECHMAN1/READ.COM`, a `run-tests.bat`
si ho kopíruje sám.

**Doplnené 20. 9. 2026 (`ea4-fo1`):** priečinok je mimo repozitára, takže
`run-tests.bat` ho hľadá cez `%EUREKATECH%` (inak `C:\b\eurekatech`). Keď
ho nenájde, vynechá `com` **aj `wp`** a `PASS` je šestnásť. Že ten súbor
potrebujú dva režimy a nie jeden, sa ukázalo až meraním: `wp` ním overuje
čítanie z chránenej diskety (`CheckProtectedDiskStillReads`) a bez neho
padne na `citanie=chyba`.

`TP.COM` a `TPS.COM` (Turbo Pascal) sú zatiaľ nevyskúšané a boli by
podstatne tvrdším testom EurekaDOS.

**Už neplatí (17. 9. 2026, `ea4-1s4`):** oba sú vyskúšané ručne v emulátore
a prešli. Majiteľ nimi preložil program s 996 riadkami, a to **na disketu**,
nie do pamäte, takže kompilátor výsledný `.COM` naozaj zapísal. Disketa mala
domov (priečinok) a preložený program sa spustil a beží správne. Oproti
`READ.COM` pribudol zápis nového súboru cez EurekaDOS a spustenie
programu, ktorý nevznikol na dobovej diskete.

Čo to **nerozhodlo**: `ea4-ary` (číslovanie logických sektorov, 6.12).
Chyba sa neprejavila, ale to dokladá len toľko, že tieto dva programy
na ňu nenarazili — nie že model čísluje správne. Automatický test z toho
nie je; ručné meranie sa pri zmene diskovej vrstvy musí zopakovať ručne.
