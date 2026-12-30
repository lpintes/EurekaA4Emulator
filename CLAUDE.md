# Pokyny pre agentov

## Dôležité: NA EDITOVANIE A VYTVáRANIE SÚBOROV NEPOUŽÍVAJ PYTHON ANI INÉ NEŠTANDARDNÉ NÁSTROJE

Robíš neakceptovateľne veľa chýb, heredoc to často kazí. Nevieš to, plytváš tokenmi a zdržuje to.

## Spôsob práce

Kvôli lepšiemu manažovaniu limitu postupuj inkrementálne. Najskôr spravíš časť práce, nejaký zmysluplný krok, zhrnieš čo si urobil a zastavíš sa. Po pokyne pokračuj alebo next urobíš ďalší krok.

## Najprv si prečítaj HANDOFF.md

`HANDOFF.md` je nosič kontextu tohto projektu: čo je zistené, čím je to
doložené, čo je otvorené a v akom poradí pokračovať. Bez neho budeš
znovu odvodzovať veci, ktoré sú už overené. Mapa hardvéru je
v `hardware-map.md`.

Vedľa neho je `HANDOFF-archiv.md` s uzavretými zásahmi aj s meraniami.
**Pri štarte ho nečítaj** — otvor ho, až keď robíš na téme, ktorú menuje
niektorý odsek v `HANDOFF.md`. Zásah sa doň sťahuje, len keď jeho záver
**niekde inde naozaj stojí** (v kóde, tu, v mape alebo v README), text sa
pri sťahovaní neupravuje, čísla `6.x` zostávajú platné — odkazuje sa na ne
zo zdrojákov — a otvorený zvyšok uzavretej témy zostáva v `HANDOFF.md`.
Kým záver inde nestojí, sekcia je otvorená, aj keď je práca hotová.

## Beads evidujú otvorenú prácu, HANDOFF nesie doloženie

Od 7. 9. 2026 je v projekte **beads** (`bd`, prefix `ea4`). Deľba je
jednoslovná: **bead je ukazovateľ na otvorenú prácu, HANDOFF je
doloženie.** Bead nesie názov, prioritu, závislosti a odkaz na sekciu;
prečo je niečo pravda a čím je to zmerané, stojí ďalej v `HANDOFF.md`
a čísla `6.x` sa **nemenia** — odkazuje sa na ne zo zdrojákov.

`bd ready` povie, čo sa dá robiť, `bd list --priority 1`, čo horí. Obsah
je aj v `.beads/issues.jsonl` — commitovaný text, čitateľný bez `bd`.
Samotná databáza je Dolt v `.beads/embeddeddolt` a do gitu nejde.

**Hook `bd prime` vkladá pri štarte relácie pravidlá, ktoré si s týmto
projektom v dvoch bodoch protirečia. Platí toto, nie ony:**

- „Do NOT use markdown files for task tracking" sa na `HANDOFF.md`
  **nevzťahuje**. Nie je to zoznam úloh, je to nosič doloženia a
  udržiava sa ďalej presne podľa sekcie vyššie.
- „Do NOT use MEMORY.md files" **neplatí**. Poznámky používateľa žijú
  v `MEMORY.md` a zostávajú tam. `bd remember` nepoužívaj: automatický
  export ho **nevyváža** (`--include-memories` je vypnuté), takže by
  vznikol obsah, ktorý nie je nikde v gite a stratil by sa ticho.

### Viacriadkový text do `bd` z PowerShellu

**`--description=@'…'@` nie je here-string.** Keď je `@'` prilepené
k prepínaču za `=`, PowerShell ho neberie ako začiatok reťazca, ale ako
obyčajné znaky — do beadu sa uloží `@` a nový riadok na začiatku a nový
riadok a `@` na konci. `bd` nič nenamietne, je to **ticho**. Takto skončil
popis `ea4-68i` a dôvod zavretia `ea4-0vw` (ten zostal v
`interactions.jsonl`, ktorý sa len pripisuje).

- Here-string patrí do premennej a tá sa podá ako samostatný argument:
  `$d = @'` … `'@` a potom `bd update ID --description $d`. To isté pre
  `--reason`, `--notes` a `--design`.
- Po zápise over, čo sa naozaj uložilo:
  `(bd show ID --json | ConvertFrom-Json)[0].description` a pozri prvý
  a posledný znak.
- Oprava sa **nemusí dostať do `.beads/issues.jsonl`**: automatický export
  beží najviac raz za 60 s, takže druhý zápis tesne po prvom v súbore
  chýba. Pred commitom preto `bd export -o .beads/issues.jsonl` a
  kontrola, že v ňom nie je `":"@\n` ani `\n@"`.

Sekcia sem nie je vložená šablónou — `bd setup claude` sa zámerne
nespustil, lebo jeho text hovorí to prvé z tých dvoch. Ak ho niekedy
spúšťaš, výsledok najprv prečítaj.

## Máme oficiálny manuál — pozri doň skôr, než začneš odvodzovať

**Eureka A4 Technical Manual** od Robotronu aj s vývojárskou diskétou
existuje a je po ruke. Nie je to doplnok, je to **prameň**: príloha H
(`TECHMAN1/IOPORT.H` a `IOPORT.LIB`) je úplná mapa externých I/O portov
s názvami signálov a bitovými maskami, `DEVICES.10` má volania
zariadení, `SYSRAM.A` pomenované premenné, `MEMMAP.E` mapy pamäte
a `FILE-FMT.D` formáty súborov.

**V repozitári ho nehľadaj — nie je v ňom.** Od 20. 9. 2026 leží mimo
stromu rovnako ako ROM, lebo je to materiál tretích strán a projekt sa má
dať zverejniť. Cesta je v premennej `EUREKATECH`, inak `C:\b\eurekatech`;
odkazy nižšie typu `TECHMAN1/IOPORT.LIB` sú relatívne voči nej.

Dvakrát sa už stalo, že odvodenie zo samotnej ROM vyzeralo doložene
a bolo nesprávne — vždy tak, že si **susednosť pomýlilo s príčinnosťou**
(prehliadnutý swap registrov, zápisy do DAC vedľa nesúvisiaceho bitu).
Manuál to oba razy rozhodol za pár minút. Keď narazíš na port, bit alebo
volanie, hľadaj najprv tam.

Pozor: obsah toho priečinka je materiál tretích strán (Robotron
a Borland) a MIT licencia projektu sa naň nevzťahuje. Viď `PUVOD.md`
v ňom a `PRAVNE.md` tu. **Nekopíruj z neho súbory do repozitára** —
to je presne tá cesta, ktorou by sa do zverejneného stromu vrátili.

### Čísla portov a bitov sú v `src/eureka_io.h`, s menami z manuálu

Namiesto `0xa0` a `0x40` má kód `hw::kPowerLatch` a `hw::kVmselMask`.
Mená sú tie, ktoré používa ich prameň, len prepísané do `kPascalCase`, a pri
každej konštante je v komentári napísané, ktorý súbor manuálu ju
dokladá. To je celý zmysel: meno sa dá grepnúť a spor o to, čo bit robí,
rozhodne Robotron.

Keď pridávaš konštantu, **nevymýšľaj meno, kým si nepozrel `IOPORT.LIB`,
`IOREG.LIB`, `SYSEQU.LIB` a `KB.H`**. Kde prameň nesiaha (príkazy WD177x,
adresy v ROM), patrí k menu odkaz na miesto, ktoré ho potvrdzuje.
`SYSEQU.LIB` pribudol 1. 9. 2026 s `fdc_verify`; nemá s ostatnými dvoma ani
jednu kolíziu, takže kontrolu iba rozširuje.

Hlavička na dvoch miestach zámerne drží **dve mená pre tú istú hodnotu** —
stavové bity WD177x znamenajú po príkaze typu I niečo iné než po prenose dát.
Nezlučuj ich. A `IOPORT.LIB` si s textom prílohy H protirečí v číslovaní
`bkb_row0`/`bkb_row2`; hlavička hovorí, ako je to rozhodnuté a prečo
(HANDOFF 6.29).

**Po zásahu do hlavičky spusti `python tools/check_io_names.py`.** Prehodená
maska prejde prekladom aj všetkými testami — sú to nezávislé veci.
Tento skript porovná každú konštantu s tým, čo o nej hovorí manuál, a je
jediné, čo taký preklep chytí. Teraz kontroluje 108 konštánt; keď manuál
nenájde, skončí s **návratovým kódom 2** a povie to — mlčanie by sa čítalo
ako „skontrolované, v poriadku“, a to je presne tá tichá chyba, proti
ktorej celý skript stojí.

## O používateľovi

Používateľ je **nevidiaci**, pracuje s čítačom obrazovky (NVDA), hovorí
po slovensky. Z toho plynie:

- Odpovedaj po slovensky.
- Formátuj pre čítač obrazovky: nadpisy a zoznamy áno, ASCII grafika a
  zarovnávanie medzerami nie. Tabuľky používaj striedmo.
- Neodkazuj sa na to, „čo vidno na obrazovke". Výstup nástrojov, ktorý je
  dôležitý, zopakuj v texte.
- Pri tomto projekte je zvuk celé používateľské rozhranie emulovaného
  stroja, nie doplnok. Zmeny, ktoré zhoršia zvuk, sú vážne.

## ROM

Dump je **mimo repozitára** na `C:\b\a4rom.dmp` (262144 B, MD5
`9aa101ab69fc367e114e1a84b08feea1`). Je to firmvér — nikdy ho
necommituj a nikam ho neposielaj. `.gitignore` vylučuje `*.dmp` aj celý
`audio/`, lebo tie WAV sú prevedený obsah ROM.

Nástroje ho hľadajú cez premennú prostredia `A4ROM`.

## Adresy

Adresy sú v celom projekte **fyzické**, teda offsety v dumpe, pokiaľ nie
je výslovne napísané inak. Logická adresa závisí od stavu MMU; pri
common area 1 s CBR=`0Bh` platí fyzická = logická + `B000h`.

## Zostavenie

Prekladá sa **mingw64 z msys2**, ktorý je na stroji v
`C:\msys64\mingw64\bin`. Iný prefix sa dá podstrčiť premennou
`MINGW64`. Visual Studio už netreba.

**Od 21. 9. 2026 sa to isté dá aj z Linuxu a z WSL**, krížovým prekladačom
`mingw-w64` (na Ubuntu balíky `g++-mingw-w64-x86-64` a
`binutils-mingw-w64-x86-64`). Vstupné body sú `build.sh`, `build-tests.sh`
a `run-tests.sh` — náprotivky tých troch dávok. Prekladové pravidlá v
`Makefile` sa kvôli tomu **nemenili**: priradenia na príkazovom riadku
prebijú aj `:=`, takže stačí podať `CXX`, `CC` a `RC`, a `MINGW64` sa
jednoducho nepoužije. Prefix je v premennej `TOOLPREFIX`, predvolene
`x86_64-w64-mingw32-`. Jediná zmena v `Makefile` sú úvodzovky okolo `ROM`
a `DISK` v recepte testov — viď `## Spustenie testov`.

Zdrojáky na to nepotrebovali ani jednu zmenu — odmerané, GCC 13 preloží
všetkých devätnásť jednotiek bez jediného varovania a testov je osemnásť.
Predvolený `x86_64-w64-mingw32-g++` je pritom variant s modelom vlákien
**win32**, a emulátor má vlastné vlákno stroja, ktoré nedrží ani jeden
test — `emulator_thread.o` nie je v `CORE_OBJS` ani v jednom linkovaní
testu, takže tých osemnásť `PASS` o ňom nepovie nič. Overené preto ručne
24. 9. 2026: takto preložený emulátor nabootuje a povie „inicializace
eureky“, čiže vlákno beží. Keby sa to niekedy zmenilo, sú vedľa varianty
`...-g++-posix` a `...-gcc-posix` a podstrčia sa cez `TOOLPREFIX`; linkuje
sa staticky, takže na hotovom EXE to nič nepýta.

Doplnok pre NVDA linuxový náprotivok **nemá** a nemá ho mať — `build-addon.bat`
je zip a jeden `msgfmt`.

Emulátor: `build.bat` z ľubovoľného príkazového riadka — cestu k mingw
si predradí sám a na globálny PATH sa nespolieha. Hotové EXE ide do
`bin\`, medzivýstupy do `build\`; oba sú v `.gitignore`.

Tri veci, bez ktorých sa emulátor nezlinkuje alebo nepobeží správne:
`-municode` (vstupný bod je širokoznakový), `-mwindows` (GUI subsystém,
vstupný bod je preto `wWinMain`, nie `wmain`) a
`-static -static-libgcc -static-libstdc++`, inak EXE pýta mingw DLL
a mimo msys2 shellu sa nespustí.

Testy a sonda `-mwindows` **nemajú** — sú to konzolové programy s `wmain`.

Zdroje okna (`src/res/eureka.rc`) prekladá `windres` — ponuka,
akcelerátory, šablóny dialógov a manifest. Dve veci na ňom:
`--codepage=65001`, lebo `.rc` je v UTF-8 a sú v ňom slovenské reťazce
(bez toho by windres čítal bajty ako ANSI a diakritika by sa do zdrojov
dostala rozsypaná, a **potichu**), a `--include-dir src/res`, aby vedľa
`.rc` našiel `resource.h` aj `eureka.manifest`. Manifest si pýta Common
Controls 6, preto pribudlo `-lcomctl32` a `InitCommonControlsEx`.

Keď na `.rc` siahneš, over výsledok na hotovom EXE, nie na zdrojáku —
reťazce sú v ňom v UTF-16, takže `s.encode('utf-16-le') in data`
povie, či prežili. Sám preklad nezlyhá ani keď ich rozsype.

`z80.c` sa prekladá ako C, nie C++; `Makefile` to už rieši.

Preklad je jediná pravda o chybách. Ak ti editor alebo LSP hlási chyby
v kóde, ktorý `build.bat` preloží bez jediného varovania, pozri sa
najprv na `.clangd` — clangd do `Makefile` nevidí a bez neho prekladá
pod C++17, s MSVC hlavičkami z Visual Studia a s `-I`, ktoré si
vyhodnocuje voči priečinku súboru, nie voči koreňu. Sú to tri nezávislé
zdroje falošných chýb a `.clangd` rieši všetky tri. Overené na všetkých
vtedajších sedemnástich zdrojákoch cez `clangd --check` — nula chýb;
odvtedy pribudli `settings.cpp` a `settings_test.cpp`. Nemaž ho a
keď siahneš na prepínače v `Makefile`, zosúlaď ho; je to jediné miesto,
kde sú zdvojené.

Doplnok pre NVDA: `build-addon.bat`. Nie je v `Makefile` a nemá to byť —
je to zip a jeden preklad `.po` → `.mo` cez `msgfmt` z msys2, teda nič, čo
by malo závislosti alebo sa dalo zbytočne prekladať znovu. `build-addon.bat
scratchpad` nakopíruje modul do vývojového priečinka NVDA; to je vývojová
slučka, `NVDA+Ctrl+F3` ho načíta znovu. Pozor, v scratchpade nefunguje
`addonHandler.initTranslation()` (nie je to doplnok) — modul to ošetruje.

Sonda a testy: `build-tests.bat`. Zostaví `bin\diag_probe.exe`,
`bin\integration_test.exe`, `bin\codec_test.exe`, `bin\disk_test.exe`,
`bin\settings_test.exe`, `bin\update_test.exe`, `bin\link_test.exe` a `bin\drive_sound_test.exe`, a linkuje ich proti objektom z `build\`. Zostaví aj `bin\zex_test.exe`, ktorý
púšťa ZEXDOC na holom jadre; program je mimo repozitára
v `C:\b\z80-tests`, preto nie je v `run-tests.bat` (`tests/README.md`,
HANDOFF 6.33 bod 8). Keď siahneš na `z80.c`, pusti ho — trvá dve minúty.
Rovnako stojí mimo `run-tests.bat` **`bin\com_test.exe`**, ktorý drží
sériový kábel na COM port hostiteľa (`src/com_link.*`, `ea4-7zw.3`): potrebuje
dvojicu portov spojených nulmodemom (com0com, na stroji majiteľa COM8 a COM9)
v premennej `EA4_COM_PAIR=COM8,COM9`, bez nej povie `preskocene` a skončí s 2.
Drží bajty v oboch smeroch, RTS → CTS aj nastavené pred otvorením, odmietnutie
chýbajúceho a obsadeného portu s dôvodom a to, že nečinné vlákno netočí
procesor. Overené mutáciou: nevynulovaná udalosť zápisu (2031 ms CPU za
sekundu), chýbajúce `EscapeCommFunction` a RTS nepoužité pri otvorení. Keď
siahneš na `com_link.cpp`, pusti ho.

**Verzia nie je napísaná v žiadnom zdrojáku** (od 29. 9. 2026, epic
`ea4-hg9`). Určuje ju značka v gite `v2026.9.1` — rok, mesiac, poradie
v mesiaci. `Makefile` sa pri čítaní spýta `git describe` a zapíše
`build\ea4_version.h`, **len keď sa jej obsah zmenil**; zapisovaná pri každom
behu by bola vždy novšia než objekty a každý build by linkoval nanovo. Mimo
značky má verzia príponu gitu (`2026.9.1-5-gabc1234`, `-dirty`, bez značky
`0.0.0-hash`) a také zostavenie je vývojové: `version::CurrentNumber()` preň
nevráti nič, takže sa nikdy nepovažuje za staršie než vydanie. `VERSION=...`
na príkazovom riadku make to prebije. Porovnáva sa **ako čísla** —
ako text by `2026.9.5` bola novšia než `2026.10.1`; drží to `update_test`.
Keď git nie je (zdrojáky zo ZIP-u), vyjde `0.0.0-nezname` a preklad dobehne;
shell pritom vypíše jeden riadok, že `git` nepozná (odmerané).

Všetky tri dávky sú len obálky nad `Makefile` — nastavia PATH, dopočítajú
`-j` z počtu jadier a zavolajú `mingw32-make`. Meniť pravidlá prekladu má
zmysel v `Makefile`, nie v nich.

Objekty nikdy nie sú staršie než zdrojáky, ale drží to niečo iné než
kedysi. Kým tam bola podmienka na existenciu `build\machine.o`, testy sa
dali zlinkovať proti kódu, ktorý sa nepreložil, a meranie ukazovalo
správanie, ktoré už v zdrojáku nebolo. Riešilo sa to prekladom **všetkého**
pri každom spustení, čo bolo správne, ale hrubé: dávka nevedela, na ktorej
hlavičke ktorý objekt visí. Teraz to vie `make` z `.d` súborov, ktoré
vypisuje `gcc -MMD -MP`. Zastaraný objekt tak nevznikne a pritom sa
neprekladá viac, než treba — po dotyku na `machine.h` sa preložia presne
`machine.cpp` a `main.cpp`.

**Nepridávaj podmienky typu „ak už existuje, preskoč".** Sú zbytočné (od
toho je make) a presne takto vznikla tá pôvodná pasca.

Od 9. 9. 2026 má každé prekladové pravidlo aj **`Makefile` ako
prerekvizitu**. `.d` súbory sledujú hlavičky, nie prepínače, takže zmena
`CXXFLAGS` objekty nepreložila a `make` vyhlásil za hotové niečo, čo je
preložené inak, než hovoria pravidlá. Chytilo sa to hneď pri pridaní
`-ffunction-sections`: EXE nezmenilo veľkosť ani o bajt, lebo sa nič
neprekladalo. Je to tá istá pasca ako to „ak už existuje, preskoč“, len
tichšia — a udrie práve vtedy, keď sa meria dopad prepínača.

Emulátor sa linkuje s `-s` a `-Wl,--gc-sections`: prvé zahodí symboly,
druhé kód, na ktorý sa nikto neodkazuje (2 032 128 → 1 937 408 bajtov).
To druhé funguje len vďaka `-ffunction-sections -fdata-sections` pri
preklade — sú v premennej `SECTIONS`. Testy a sonda si symboly nechávajú
zámerne: keď spadnú, chce sa vedieť kde. A **`-Os` neskúšaj** — pri ňom
prestane byť presúvací konštruktor `std::string` inlinovaný a v libstdc++
ako samostatný symbol neexistuje, takže sa štyri jednotky vôbec
nezlinkujú.

Pozor na jednu vec v `Makefile`: `make` si shell vyberá podľa PATH — z
`cmd.exe` použije cmd, z bashu `sh.exe` z Gitu. Recepty preto nesmú
používať `copy`, `if not exist` ani `mkdir -p`. `mkdir build` funguje v
oboch, kopírovanie `READ.COM` nie, a preto ho robí `run-tests.bat`.

Pozor: `codec_test`, `disk_test`, `settings_test` a `zex_test` majú obyčajný `main`, takže
sa prekladajú **bez** `-municode`; s ním linker spadne na chýbajúcom `wWinMain`.

`disk_test` beží bez ROM aj bez diskového priečinka — testovacie priečinky si
generuje v `%TEMP%` a po sebe ich maže. Drží pravidlá kapacity diskety
(396 blokov po 2 KiB, 256 položiek adresára) a to, že sa žiadny súbor
nestratí potichu. Skutočný diskový priečinok na to nepoužívaj, mení sa pod
rukami.

Drží aj **zásobník diskiet** (`DiskStash`): že slot vráti tú istú disketu aj
s jej obsahom, že sa sloty navzájom nemiešajú, že disketa s priečinkom sa
neodkladá a že slot 0 neexistuje. A od 6.26 aj **zámok**: že cestuje na
poličku a späť, že sa dá hýbať aj kým disketa leží v slote, a že prázdny slot
sa zamknúť nedá — to je jediný dôvod zošediť to políčko.

Drží aj to, že **slot dostane disketu, keď sa zakladá, nie až pri vložení**
(`CreateEmptyIfMissing`), a hlavne že **druhé volanie ju nevyrobí znovu** —
inak by ďalšie OK v dialógu vrátilo prázdnu disketu namiesto popísanej, teda
tichá strata z 6.24 dosiahnutá z dialógu.

Drží aj **to, že uloženie je „uložiť ako“** (6.28): `VirtualDisk::SaveAs`
priečinok prevezme, a hlavne prestavia `imported_`. Bez toho by disketa
v deň uloženia vyzerala v poriadku a odvtedy by ticho prestala rešpektovať
mazanie súborov — write-back presúva do `.eureka-trash` len súbory, o ktorých
vie. Drží to `SavingAdoptsTheFolder`.

Drží aj **presné mená** (HANDOFF 6.36): že ôsmy bit a malé písmeno v mene
prežijú zápis do priečinka a nové načítanie cez súbor `.eureka`, že bežná
disketa ho nedostane a nepotrebný zmizne, a že dve mená líšiace sa len
veľkosťou písmen skončia v dvoch súboroch vo Windows, nie v jednom. Na tých
bitoch stojí ochrana EUŠOU a Sokobanu a ich strata je **tichá** — program
len povie, že disketa nie je originál. Overené mutáciou.

Drží aj **prekladanie sektorov** (HANDOFF 6.54, krok 4a): ovládač z ROM
ukladá logický 512-bajtový sektor *k* do fyzického (3k + 1) mod 10 + 1 a
`VirtualDisk::ReadPhysicalSector`/`WritePhysicalSector` idú cez rovnaké
prekladanie (`SectorOffset`). Adresár je preto **fyzický sektor 2**, nie 1 —
test to má v `PhysicalSector` a `kDirectorySector`. Bez prekladania sa cez
ovládač z ROM nenačíta ani jeden program a so skratkou to nie je počuť;
mutácia na poradie bez prekladania zhodí 22 kontrol.

Drží aj **obraz `tools/dumprom/DUMPROM.IMG`** (HANDOFF 6.55): zapíše ho cez
radič a overí, že nesie práve `DUMPROM.COM`. `build.sh` má vlastnú kópiu
tabuľky prekladania a toto je jediné, čo ju porovná so `SectorOffset`. Cesty
sú voči koreňu repozitára, odkiaľ ho púšťa `make`.

Drží aj **klasifikáciu typov súborov pri exporte**, a to je jediné, čo ju
drží. `VirtualDisk::IsTextType` je allowlist a jeho dve chyby stoja rôzne:
typ zle označený za textový sa oreže na prvom `1Ah` a **stratí dáta
natrvalo**, typ zle označený za binárny nechá pár bajtov výplne. `BAS` v tom
zozname stál dva roky a prezradil sa až zničenou zálohou (HANDOFF 6.23).
Keď na `IsTextType` siahneš, zmenu musí prijať `klasifikacia_typov_je_pribita`
— a nový typ patrí najprv overiť v `FILE-FMT.D`, nie odhadnúť podľa toho, ako
koncovka vyzerá.

Drží aj **rozdeľovač kolekcie** (`src/disk_layout.*`), teda vrstvu, ktorá
z veľkého priečinka poskladá plán diskiet. Beží bez ROM aj bez jediného súboru
na disku, lebo berie len mená a veľkosti a vracia plán — nekopíruje nič.
Kapacitu ani mená si nepočíta sama: pýta sa `src/cpm_disk.h`, kde sú od
9. 9. 2026 v jednej kópii aj pre `virtual_disk.cpp`. **Keď siahneš na kapacitu
diskety alebo na skladanie 8.3 mena, patrí to tam.** Druhá kópia by dala plán,
ktorý sľúbi disketu, akú obraz nepostaví, a obe polovice by sa ďalej prekladali
aj testovali nazeleno.

Drží aj **vykonanie plánu** (`src/disk_split.*`), teda vrstvu nad ním, ktorá
sa disku už dotýka: prečíta kolekciu, plán opíše a vykoná ho. Testuje sa
v priečinkoch v `%TEMP%` a drží to, čo je o dátach, nie o algoritme — že sa
každý súbor skopíruje **práve raz a bajt na bajt** pod menom, ktoré sľúbil
plán, že zdrojový priečinok má po rozdelení presne toľko súborov ako pred ním,
a že **neprázdny cieľ aj cieľ vnútri zdroja sú odmietnuté a nič v nich
nevznikne**. To pravidlo o cieli je `TargetIsUsable` a je **jedno** — pýta sa
naň aj prvá stránka sprievodcu, aby ho používateľ počul pred plánom, nie po
ňom. Do zdroja zapisuje jediná funkcia, `WriteSpolu`, a len na výslovný pokyn.
Overené mutáciou: vypnutá kontrola prázdneho cieľa zhodí dve kontroly.


Režim `dc` drží medzi kontrolami hardvéru aj **časovanie radiča WD1772**
(HANDOFF 6.54, krok 4b), a je jediné, čo ho drží: s pokazeným časovaním by
sada len bežala rýchlejšie. Radič ovláda priamo cez porty, procesor stojí na
`DI; JR $`, takže firmvér do toho nesiahne: zastavený motor sa roztáča
6 otáčok, bit motora svieti 1,7 s po príkaze a o 1,9 s nie, index príde raz
za otáčku a sektor 5 čítaný od indexu skončí, keď prejde pod hlavičkou.
Časovanie platí len **bez skratky BIOS-u** (`FdcTimed`); so skratkou sú
príkazy okamžité ako predtým. Overené mutáciou: každá zo štyroch vecí zhodí
svoj riadok.

Ten istý režim drží **obvod hodín tak, ako sa správa na skutočnej Eurece**
(`CheckRtcChip`, HANDOFF 6.63), tiež cez porty: stavové bity bez ohľadu na
masku, bit 7 len s maskou a povolením prerušenia, hodinu maskovanú bitom 6,
priamy zápis zhodného alarmu ohlásený práve raz a napoly zapísaný neohlásený.
Meranie tu **rozhoduje proti prílohe H manuálu**, takže to podľa nej
neopravuj. Overené mutáciou.

Režim `dc` drží aj **CCF, DAA, RLD a RRD podľa Z180** (HANDOFF 6.64), a je
jediné, čo to drží — ZEXDOC beží na holom jadre, ktoré ich počíta ako Z80.
Porovnáva so skutočnou Eurekou: šestnásť riadkov CCF a odtlačok všetkých
2048 výsledkov DAA z jej výpisu, pri rotáciách S, Z, P bajtu v pamäti.
Overené mutáciou: každá zo štyroch inštrukcií vrátená na Z80 aj stroj bez
`z180_alu` režim zhodia.

Režim `com` drží aj **prepnutie vernej mechaniky za behu**
(`RequestBiosDiskBypass`, HANDOFF 6.54, krok 4c) — tak, ako ho robí okno.
Pri otázke `READ.COM` sa musí prepnúť hneď; pri druhom spustení, požiadané
uprostred načítania, až po poslednom prístupe na disketu, a program sa musí
načítať. Stroj prepína len na kontrole klávesu `18675h`, ktorá uprostred
diskovej operácie nebeží — prepnutie medzi „nastav stopu“ a „čítaj“ by
ovládaču podstrčilo prenos bez stopy. Sada beží oboma spôsobmi
(`EA4_BEZ_SKRATKY`), takže každý smer drží jeden z behov. Overené mutáciou:
prepnutie bez čakania zhodí `prepnutie=` v oboch behoch.

Režim `zvuk` (`integration_test ROM DISK zvuk`) drží **rekonštrukciu DAC**,
a je jediné, čo ju drží. Firmvér v ňom nebeží vôbec: cez `debug_feed_dac`
dostane DAC 440 Hz sínus v takte melódie (540 cyklov na krok) a Goertzel
zmeria, koľko energie sedí mimo základnej a jej harmonických. Prah je 55 dB.
Nie je to kozmetika: kým sa DAC čítal **v okamihu** vzorky namiesto cez jej
interval, hrana schodu kmitala až o celú vzorkovaciu periódu (540 cyklov je
4,22 vzorky, nie celé číslo) a šum vyšiel 43 dB pod signálom namiesto 63 —
počulo sa to ako praskanie hudby (HANDOFF 6.38). Režim `hudba` tú mutáciu
prejde bez zamrmlania, preto je tento test samostatný.

Režim `session` drží **`EurekaSession`** (`tests/eureka_session.*`, návrh
v `eureka.md`), hlavne jej čakanie. To je najkrehkejšia časť vrstvy a najtichšia:
`WaitIdle`, ktorý prestane počúvať syntezátor, pokazí každý scenár nad sebou
a chyba sa potom hľadá v hodinách alebo v disketách, nie v čakaní. `WaitIdle`
sa pýta firmvéru, či čaká na kláves — kontrola klávesu na fyzickej `18675h`
beží bez prestávky aspoň 20 ms a `C677h` je nula (`WaitingForKey`). Ticho to
povedať nevie: po Escape z hodín je medzi „ahoj“ a znelkou menu vyše pol
sekundy oneskorovacej slučky a kláves poslaný vtedy sa stratí. Rozhodujúce
kontroly sú F10 hneď po tom Escape a hodina aj minúty po F2. Overené
mutáciou: návrat k tichu konzoly aj zrušenie 20 ms behu režim zhodia.
Drží aj to, že `WaitSaid` počúva **len odpoveď na posledný kláves** — test
reč neberie, takže inak by opakovaná otázka našla sama seba z minulého kola.

Režimy `tlac` a `kabel` držia **sériový kanál 1** (`SerialLink`,
`src/serial_link.h`, HANDOFF 6.3 a 6.53) a sú jediné, čo ho drží. V okne je
do zásuvky zapojený `TcpLink` (`EmulatorThread`, ponuka **Stroj → Sériový
kábel**, `ea4-7zw.4`); bez spojenia sa správa ako prázdna zásuvka. `tlac` tlačí z textového procesora postupom majiteľa:
bez kábla musí zaznieť „tiskárna není připravena“, s tlačiarňou v pamäti
prísť 174 bajtov strany nie rýchlejšie než znak za 6400 cyklov, a pri
sekundovom výpadku CTS tá istá strana celá. Drží aj to, že kábel sa
dozvie **formát linky** (`SetLineFormat`, 9600 8N1 z CNTLA1/CNTLB1) nielen
pri zapojení, ale aj keď ho firmvér po resete nastaví znova — skutočný COM
port (`ea4-7zw.3`) si z neho robí štart, paritu a stop bity. Overené
mutáciou: neohlásený zápis do CNTLA1/CNTLB1 zhodí `tlac`. `kabel` spojí dva stroje
nulmodemom v jednom procese, pošle XMODEM-om 1340 bajtov a porovná prijatý
súbor s pôvodným; stroje beží striedavo podľa vlastného času, inak by jeden
odbehol druhému do časového limitu. Ten istý prenos potom zopakuje cez dva
`TcpLink` na `127.0.0.1` (`tcp=ok` vo výpise) — bajty drží `link_test`, toto
drží, že Komunikace prejde, aj keď bajty prichádzajú z iného vlákna a o niečo
neskôr. Diskety si robí v `%TEMP%`, zdieľanú
nepoužíva. Overené mutáciou: znaky bez času znaku zhodia `tlac`, chýbajúce
prerušenie od prijatého bajtu `kabel`, CTS aktívne bez kábla zase `tlac`,
zahodené RTS na sockete variant `tcp` v `kabel`.
Tretí variant, `com=`, pošle ten istý súbor cez dva `ComLink` na dvojici
portov z premennej `EA4_COM_PAIR` (com0com, `ea4-7zw.3`), zapojené tak ako v
okne: stroj je od začiatku v `SerialSocket` a port sa doň zastrčí až potom.
Bez premennej vypíše `com=preskocene` a režim prejde — CI ani iný stroj
dvojicu portov nemá. Overené mutáciou: zásuvka, ktorá pri zastrčení nepodá
RTS, zhodí `com` (príjemca zostane na „přijímám“).
Odpovede na výzvy tlače idú cez `Type`, nie `Press` — hotový kód tam
nedôjde (`ea4-7zw.5`).

`settings_test` beží tiež bez ROM a v `%TEMP%`. Drží formát súboru
s nastaveniami a hlavne to, že cesta s diakritikou prežije zápis aj čítanie.
Drží aj **zámok diskety proti zápisu** (`zamok1=`, `zamok2=`… so zoznamom
ciest) — že prežije uloženie, že zrušený zámok zo súboru zmizne a že tá istá
cesta napísaná inak je tá istá disketa. To posledné nie je kozmetika: výber
priečinka, ručne napísaný slot a kanonická cesta z `VirtualDisk` sa líšia
veľkosťou písmen, tvarom lomky a koncovou lomkou, a surové porovnanie by zámok
stratilo potichu. Pravidlo je `Settings::SameDisk` a je len jedno — pýta sa naň
aj dialóg slotov.
Drží aj **prepínač zachovania RAM** (`zachovat-ram=`, `ea4-dh1`): že chýbajúci
kľúč znamená zapnuté (starší súbor nesmie ticho prestať uchovávať RAM), že
vypnuté aj zapnuté prežijú zápis a čítanie a že sa píšu ako `0`/`1`.
Overené mutáciou: `CP_UTF8` → `CP_ACP` v `settings.cpp` zhodí tri kontroly.
Drží aj **rozšírenú RAM** (`rozsirena-ram=`, HANDOFF 6.51) — naopak: chýbajúci
kľúč aj iné slovo než `1` znamenajú vypnuté, a `0` sa píše tiež, lebo súbor je
jediné miesto, kde ten prepínač je.
Drží aj **aktualizácie** (`aktualizacie=`, `posledna-kontrola=`,
`preskocena-verzia=`, `ea4-hg9.4`): rovnako ako zachovanie RAM chýbajúci kľúč
aj iné slovo než `0` znamenajú zapnuté — súbor spred aktualizácií ich nesmie
ticho vypnúť. Overené mutáciou (`!= L"0"` → `== L"1"`).
Drží aj **vernú mechaniku** (`verna-mechanika=`, HANDOFF 6.54, krok 4c; do
4. 10. 2026 `zvuk-mechaniky=`, nikdy nevydané) — ako rozšírenú RAM:
chýbajúci kľúč aj iné slovo než `1` znamenajú vypnuté, lebo je to nový zvuk
pod hlasom stroja aj pomalšia disketa a nikto ich nemá dostať bez toho, aby
si ich zapol.
Overené mutáciou (`== L"1"` → `!= L"0"`).
Drží aj **rad bodov** braillovskej klávesnice (`rad-bodov=`, HANDOFF 6.56)
— ako rozšírenú RAM: chýbajúci kľúč aj iné slovo než `vyssi` znamenajú
domovský rad `F D S`, `J K L`, kde body boli vždy, a `domovsky` sa píše tiež.
Overené mutáciou (`== kDotRowUpper` → `!= kDotRowHome`). Samotné body podľa
scan kódu (`DotsByPlace`) nedrží žiadny test, len skúška majiteľa v okne
(HANDOFF 6.56) — keď na ne siahneš, treba ju zopakovať.
Drží aj **posledné odpovede sériového kábla** (`kabel-port=`, `kabel-adresa=`,
`ea4-7zw.4`, a `kabel-com=`, `ea4-7zw.3`): že adresa s dvojbodkami, zátvorkami aj diakritikou príde späť
tak, ako bola napísaná, a že zrušená zo súboru zmizne. Sú to texty, nie čísla —
či dávajú zmysel, rozhoduje dialóg (`ParseTcpAddress`, drží `link_test`).
Pravidlá samotnej ponuky — čo je značka vydania v presmerovaní GitHubu, súčet
zo `SHA256SUMS.txt`, že vývojové zostavenie neponúka nič a preskočená verzia sa
neponúkne, novšia než ona áno — drží `update_test` (`src/update.*`, bez siete).
Drží aj **posuvníky** (`rychlost-reci=`, `hlasitost=`, `ea4-06x`): že chýbajúci
kľúč znamená stred, že poloha prežije zápis aj čítanie, že slovo v súbore
nechá predvolenú polohu (čítané ako nula by hlasitosť ticho stlmilo) a číslo
mimo rozsahu sa pritiahne na koniec. Keďže je to test bez ROM, drží aj
**zobrazenie polôh** zo `src/sliders.h`: že každá poloha rýchlosti padne do
vlastného kroku firmvéru (`00258` berie päť bitov), že stred nesedí presne na
`80h`, úrovni ticha, a že vrch hlasitosti výstup nemení. **Rozsahy posuvníkov
sú v `sliders.h` a nikde inde** — pýta sa ich stroj, nastavenia, dialóg aj
sonda. Doplnok NVDA má počty polôh napevno, takže zmena rozsahu patrí aj doň.
Skutočný súbor nastavení na to nepoužívaj — patrí tomu, kto testy spúšťa.

`link_test` drží **sériový kábel medzi emulátormi cez TCP** (`src/tcp_link.*`,
`ea4-7zw.4`) — dva konce na `127.0.0.1`, bez ROM a bez stroja, porty z
`Listen(0)`. Stroj pokazený kábel od tichého nerozozná, takže test drží presne
to, čo by inak nikto nespozoroval: každý bajt príde raz a v poradí, aj `FFh`,
ktorým sa na drôte escapuje; RTS dôjde na druhú stranu ako CTS a **nepredbehne
bajty poslané pred ním** (ide v tom istom prúde); strata kábla sa ohlási a CTS
po nej nevisí; tretí emulátor sa odmietne bez toho, aby prvým dvom spadol
kábel; odpojenie počas pripájania na adresu, kde nikto neodpovedá, nečaká
(volá ho okno); a adresa sa rozoberie tak, ako ju napíše používateľ. Overené mutáciou:
vynechané escapovanie `FFh` zhodí tri kontroly. Vynechané nulovanie CTS po
strate nezhodí nič a je to správne — `ClearToSend` sa pýta aj na stav spojenia.
Drží aj **zásuvku** (`src/serial_socket.h`), do ktorej sa káble zastrkávajú:
že prázdna nemá CTS a znaky z nej nikam nejdú, a hlavne že **zastrčený kábel
dostane RTS aj formát, ktoré stroj nastavil pred ním** — stroj ich hlási len
pri zmene, takže kábel zastrčený neskôr by ich inak nepočul nikdy a druhá
strana by ticho neposielala. Overené mutáciou: vynechané RTS pri `Plug`.

`drive_sound_test` drží **zvuk disketovej mechaniky** (`src/drive_sound.*`,
HANDOFF 6.54) bez ROM a bez zvukovej karty. Nahrávky nepoužíva: postaví si
vlastnú sadu WAV, kde je každý súbor jedna stála úroveň, takže z výstupu
mixu je počuť, čo práve hrá, a úrovne porovnáva so slučkou motora, nie
s číslami — zisk sa ešte bude ladiť. Drží to, čo by inak nikto nespozoroval:
že mechanika **mlčí, kým hrá DAC** (inak by hovorila Eureke do reči), že
motor sa rozbehne, krok padne až po 1,2 s roztočenia a motor **zastane** 1,8 s
po práci (inak by vrčal pod každou výzvou), že `Continue` nechá mechaniku
dobehnúť aj bez stroja, že presun cez veľa cylindrov hrá hrabanie, že tie isté
udalosti dajú ten istý zvuk, a že sada so zlou vzorkovacou frekvenciou alebo
bez kroku sa odmietne s dôvodom, ktorý menuje súbor. Overené mutáciou:
mechanika bez čakania na DAC, motor, ktorý nezastane, a prázdne `Continue`
zhodia každé svoje kontroly. Zapnutie a vypnutie zvuku žije vo vlákne
emulátora a toto ho nedrží. Drží aj **hlasitosť jedného kroku** voči slučke
(`kStepGain` = 1 od nahrávok skutočnej Eureky, 24. 10. 2026; predtým 0,3,
HANDOFF 6.54) cez `kLoopAndStep`. Drží aj **motor, ktorý sa neopakuje**
(`ShufflesTheMotor`, od 16. 11. 2026): dlhý ustálený motor sa hrá po
náhodných behoch 5 až 15 celých otáčok, nie dookola, a každý šov sedí na
hranici otáčky — na umelej slučke s pulzom a vlastnou úrovňou v každej
otáčke. Overené mutáciou: obyčajná slučka a šov pol otáčky vedľa. Drží aj to, že **zastavenie uprostred šva
necvakne** (`StopsCleanlyMidSeam`): šov aj prepnutie motora majú každý
vlastný odchádzajúci hlas. Overené mutáciou: šov odrezaný pri prepnutí,
odchádzajúci hlas z plnej sily a tichá vzorka po rozbehu. Drží aj **skutočný čas** (`SetRealTime`, verná mechanika,
`PlaysInRealTime`): mechanika mlčí do prvej udalosti, krok zaznie hneď —
bez vlastného roztáčania a aj pod rečou, lebo to už odčakal radič a firmvér
— a motor zastane 1,8 s po poslednej udalosti. Overené mutáciou: čakanie na
DAC aj vlastné roztáčanie v skutočnom čase zhodia po dve kontroly.

## Spustenie testov

`run-tests.bat` zostaví testy a pustí všetkých dvadsaťštyri naraz — šesť
samostatných testov a osemnásť režimov `integration_test`. Sú to nezávislé
procesy, nič nezdieľajú. Priečinok diskety si vyrobí čerstvý v
`build\testdisk` a skopíruje doň `TECHMAN1\READ.COM` z manuálu, bez
ktorého režim `com` zlyhá. ROM berie z argumentu, inak z `%A4ROM%`, inak
`C:\b\a4rom.dmp`; manuál z `%EUREKATECH%`, inak `C:\b\eurekatech`. Po
úspechu všetkých dvadsiatich štyroch zapíše `build\otestovany-strom`, na ktorý
sa pýta `./release` (viď `### Vydanie navrhni`); bez manuálu ho nezapíše.

Vo WSL robí to isté `run-tests.sh` a líši sa v troch veciach, všetky
odmerané 21. 9. 2026. ROM **musí** byť zadaná — záložná cesta z jedného
stroja do zverejneného stromu nepatrí, takže bez `A4ROM` alebo argumentu
skončí s kódom 1. Beží len vo WSL, lebo testy sú EXE pre Windows a spúšťa
ich interop; bez neho sa dajú aspoň zostaviť cez `build-tests.sh`.
A priečinok diskety **nie je** `build\testdisk`: `fs::weakly_canonical`
v `VirtualDisk::Mount` odmietne cestu `\\wsl.localhost\...`, takže keď
repozitár leží v linuxovom súborovom systéme, disketa sa z neho otvoriť
nedá. Skript si ho preto vyrobí v `%TEMP%\ea4-testdisk` a windowsové
`%TEMP%` si pýta od `cmd.exe` spusteného s pracovným priečinkom na
`C:` — z UNC cesty by `cmd` najprv vypísal hlášku a tá by skončila
v premennej. Než sa čokoľvek zmaže, cesta sa overuje na písmeno disku.
Vlastné miesto sa dá zadať premennou `EA4_TESTDISK`.

Cesty do `make` idú s lomkami **dopredu**, rovnako ako ich dávka prepisuje
cez `%A4ROM:\=/%`. Nutné to už nie je — `ROM` a `DISK` sú v recepte
`CHECK_RULE` od 24. 9. 2026 v úvodzovkách, takže prejde aj cesta so spätnými
lomkami (odmerané priamym `make check-bas check-com check-wp` v oboch
podobách). Kým tam úvodzovky neboli, zožral shell spätné lomky ako escape
sekvencie: z `D:\eureka\A4ROM.DMP` prišlo programu `D:eurekaA4ROM.DMP`
a test hlásil, že nevie otvoriť ROM. Prvý beh na Linuxe takto spadol na
dvanástich režimoch naraz a vyzeralo to ako chyba emulátora.

**`A4ROM` a `EUREKATECH` sa smú zadať oboma spôsobmi** — linuxovo aj
windowsovo (`D:\eureka`). Skript ich normalizuje podľa **tvaru** cesty, nie
pokusom o prevod, a to preto, že `wslpath` je zradný v oboch smeroch: bez
prepínača (a s `-u`) na linuxovej ceste skončí chybou, a `-w` na ceste,
ktorá už je windowsová, vráti **ticho nezmysel** — z `D:\eureka\A4ROM.DMP`
spraví `DeurekaA4ROM.DMP` a skončí s kódom 0. To druhé stálo 24. 9. 2026
tri `PASS` a dvanásť zlyhaní, ktoré vyzerali ako chyba emulátora, hoci to
bola pokazená cesta. Keď na `to_unix` v `run-tests.sh` siahneš, drž sa
tvaru cesty.

**Sada má prejsť aj bez skratky BIOS-u.** Premenná `EA4_BEZ_SKRATKY`
(ľubovoľná hodnota; z WSL aj s `WSLENV=EA4_BEZ_SKRATKY/w`) pustí v
`integration_test` aj v sonde všetko čítanie a zápis diskety cez vlastný
ovládač z ROM a radič, namiesto `InterceptBios` (HANDOFF 6.54, krok 4a).
Tak bude bežať verná mechanika, takže keď siahneš na radič, obraz diskety
alebo test, ktorý z diskety niečo spúšťa, pusti sadu oboma spôsobmi — 24
`PASS` v oboch. Ovládač z ROM je pomalší a robí uprostred načítania pauzy
dlhšie než pol sekundy; test, ktorý by bral ticho za koniec, so skratkou
prejde a bez nej nie.

**Keď manuál nie je po ruke, je `PASS` dvadsaťdva a nie je to regresia.**
Dávka vynechá cez `SKIP_MODES` režimy `com` **aj `wp`** a napíše, prečo.
Že sú to dva a nie jeden, ukázalo až meranie 20. 9. 2026: `wp` spúšťa ten
istý `READ.COM` a overuje ním, že z chránenej diskety sa dá čítať
(`CheckProtectedDiskStillReads`), takže bez neho padne na `citanie=chyba`.
Odhad hovoril, že ide len o `com`. Zoznam režimov je len v `Makefile`
(`ALL_MODES`), aby sa druhá kópia nemala ako rozísť.

Výstup drží pohromade `--output-sync=target`; bez neho sa riadky dvadsiatich
troch procesov premiešajú. `-k` nechá dobehnúť aj zvyšok po prvom zlyhaní.

**Pasca, do ktorej som už spadol:** režimy sa v `Makefile` generujú ako
výslovné pravidlá cez `foreach`/`eval`. Vzorové pravidlo `check-%` tam
najprv bolo a bolo tiché — `make` implicitné ani vzorové pravidlá na
`.PHONY` cieľoch nehľadá, takže všetky režimy zostali bez receptu, make ich
vyhlásil za splnené a `run-tests.bat` ohlásil úspech bez toho, aby čokoľvek
z nich bežalo. Keď na tú časť siahneš, over počet riadkov `PASS` — musí ich
byť dvadsaťštyri, alebo dvadsaťdva bez manuálu — a raz to skús s nezmyselnou ROM
aj s nezmyselným `EUREKATECH`, či poistky naozaj zvonia.

## Diagnostická sonda

`tests/diag_probe.cpp` je hlavný vyšetrovací nástroj. Nabootuje ROM
a vypíše, čo model hardvéru neobsluhuje.

```
diag_probe ROM DISK_FOLDER boot
diag_probe ROM DISK_FOLDER sweep 4000000
diag_probe ROM DISK_FOLDER seq 15000000 kD7 Y Y
diag_probe ROM DISK_FOLDER trace 20000000 formatovaci
```

Tokeny sekvencie:

- `kXX` — kód klávesu v šestnástkovej sústave.
- `sXX` — scancode klávesnice PC, stlačenie aj pustenie. **Nie je to to isté
  ako `kXX`:** ten vloží hotový kód do fronty, `sXX` ide doručovacou rutinou
  ROM (`1DDB0` → `1DE47`). Pri Escape sa líšia — `k1B` v aplikácii hodín
  neurobí nič, `s01` povie „ahoj“ a vráti do hlavného menu. A keďže vypínač
  odpovedá len z hlavného menu, sekvencia s `k1B` potom nájde `vypni` bez
  účinku. Keď kláves „nedôjde“, pošli ho druhou cestou skôr, než začneš
  obviňovať firmvér.
- text — napíše sa na klávesnici; `~` je Enter.
- `.` — **čakanie bez klávesu**. Nie je to pohodlie: kláves poslaný len
  preto, aby sa čakalo, je odpoveď na otázku, ktorú stroj ešte nepoložil,
  a mne raz takto `k00` uprostred formátovania podsunulo hlásenie, ktoré
  tam inak nepatrí. Keď meriaš dialóg, čakaj `.`, nie klávesom.
  Pozor, `.` čaká len na ticho **konzoly** (`TryWaitIdle(Quiet::kConsole)`),
  nie reproduktora. Program, ktorý po reči prehráva digitalizovaný zvuk (PCM
  cez ROM `001A5h`, napr. demo EUŠOU), beží ďalej aj po návrate bodky —
  `spin:` potom ukáže čakanie na voľné miesto v kruhu `C6E1h` (ROM `00213h`),
  čo vyzerá ako zaseknutie, ale nie je. Na pokračovanie takého programu
  čakaj `?text` alebo dlhým `spin:` (odmerané 9. 10. 2026 pri rozbore PR 7).
- `?text` — čaká, kým stroj **nepovie** daný text. Reč chodí oneskorene za
  dejom, takže pevné čakanie vymení disketu uprostred kroku namiesto pri
  výzve, ktorá si o ňu povedala. Od 24. 9. 2026 sa diakritika pri
  porovnaní odhodí na oboch stranách, takže `?vlož` aj `?vloz` nájdu
  „vlož cílový disk“, a sonda vypisuje reč s diakritikou (dekóduje
  Kamenických cez `DecodeKamenicky`). Predtým sa porovnávali len ASCII
  kúsky a vo výpise bolo „Pseformatovat“ — stará tabuľka bola posunutá
  (`eureka.md`). Veľké a malé písmená sa rozlišujú ďalej.
- `+wp`, `-wp` — zapne a vypne ochranu diskety proti zápisu.
- `+linka`, `-linka` — pripojí a odpojí vymyslenú telefónnu linku, tú istú
  ako **Stroj → Telefónna linka** v okne: kým je pripojená, `A8h` bit 5
  hlási oznamovací tón a vytáčanie ide ďalej (HANDOFF 6.49).
- `+b1`…`+b6`, `+bs` (medzerník), `+bh` (shift), `+f1`…`+f8`, `+ku`/`+kd`/`+kl`/`+kr`
  (kurzory) a ku každému `-…` — drží alebo pustí **jeden** kláves membránovej
  klávesnice, na rozdiel od `kXX` a `PressBraille`, ktoré posielajú hotový
  akord. `-b` samotné pustí všetko naraz. Toto je jediný spôsob, ako
  vysloviť čiastočný akord (ea4-91z) — pozri `HoldMembrane` v `machine.h`.
- `ram`, `folder`, `mount:CESTA`, `slot1`, `slot2` — výmena diskety tak,
  ako ju robí okno: počká na `DiskSwappable`, flushne a až potom vymení.
  `slot1`/`slot2` idú cez `DiskStash`, teda vrátia **tú istú** disketu.
- `vypni`, `zapni`, `studeno` — vypínač. `vypni` stlačí štyri kurzorové
  klávesy z hlavného menu a dobehne, kým si stroj sám nevypne napájanie,
  `zapni` ho zapne **teplo** (RAM, osem bajtov v hodinách a počítadlo cyklov
  prežijú, ako na hardvéri), `studeno` je `Reset()`, ktorý ich zmaže. Každý
  vypíše, či stroj beží a čo je v `C45Ah`.
- `nova`, `vysun` — nenaformátovaná disketa a prázdna mechanika. Sú to dve
  médiá, ktoré rýchla voľba vyrobiť nevie a firmvér o nich hovorí inak než
  o pokazenej diskete; bez nich sa ten rozdiel nedá zmerať (HANDOFF 6.30).
- `stav` — vypíše, čo je naozaj na diskete v mechanike (médium, počet
  súborov, zámok). Reč hovorí, čo si stroj myslí; toto hovorí, čo je na
  médiu, a práve ten rozdiel odhalil 6.24.
- `mechanika` — čo prežila mechanika od posledného opýtania: presuny hlavičky
  (z cylindra na cylinder, s rýchlosťou kroku), čítania, zápisy
  a formátovania, s odstupom v cykloch. Hlási obe cesty, radič aj obídený
  BIOS, takže aj bežné čítanie súborov. Je to podklad pre zvuk mechaniky
  (HANDOFF 6.54). Čakaj na dokončenie (`?text` alebo viac `.`), inak výpis
  príde prázdny skôr, než firmvér na disketu siahne.
- `zvuk` — koľko vzoriek dostal reproduktor a aký majú rozkmit. **Prepis reči
  nie je dôkaz ticha:** záznam berie `.speak` a `.spconv`, ale kliky a ozvenu
  klávesu cez `.spchar` zámerne nie (HANDOFF sekcia 3). Kým bral len
  `.speak`, bol po F2 prepis prázdny, hoci reproduktor dostal 48 000 vzoriek
  na plný rozkmit. Keď sa zdá, že stroj mlčí, over to týmto.
- `wav:SUBOR` — tie isté vzorky ako WAV 48 kHz mono. `zvuk` odpovie, či sa
  reproduktor pohol; praskanie je **tvar**, a ten sa musí dať pozrieť. Je to
  výstup samotného modelu — bez zariadenia, bez fronty, bez steerovaného
  taktu — takže chyba, ktorá prežije do súboru, je v modeli, a tá, ktorá
  neprežije, je v real-time ceste (HANDOFF 6.38).
- `wavm:SUBOR` — to isté so zvukom mechaniky (`src/drive_sound.*`, HANDOFF
  6.54) a so všetkými udalosťami mechaniky od posledného opýtania. Mechanika
  má vlastný, pomalší čas, takže súbor pokračuje za koncom vzoriek stroja,
  kým sa motor nezastaví (najviac dve minúty). `wav:` zostáva čistý model.
  Šum má pevné semienko: tá istá sekvencia dá bajtovo ten istý súbor, takže
  ladenie zvuku sa dá porovnávať. Premenná `EA4_ZVUKY_MECHANIKY` s cestou
  k priečinku nahrávok (`DriveSound::LoadSamples`) prepne syntézu na ne;
  sonda na začiatku vypíše, ktoré zvuky hrá. Z WSL ju treba pustiť cez
  `WSLENV=EA4_ZVUKY_MECHANIKY/w`, inak ju EXE nedostane.
- `dac:N` — prebehne N inštrukcií a vypíše dva histogramy o tom, ako je DAC
  naozaj poháňaný: rozostupy medzi **zápismi** (pri melódii vždy 540 cyklov;
  dvojnásobok by znamenal stratené prerušenie PRT0) a veľkosti skokov hodnoty
  (skok k 256 by bol pretečený súčet štyroch hlasov). Meria zápisy, **nie
  zmeny hodnoty** — generátor tónov podá vzorku pri každom prerušení aj keď
  sa hodnota nepohla, takže sledovanie zmien ukáže medzery, ktoré nie sú.
- `rychlost:N`, `hlasitost:N` — posuvníky, v tých istých polohách ako okno
  (`src/sliders.h`: rýchlosť 0–31, hlasitosť 0–20). Posuvník rýchlosti firmvér
  sleduje len počas reči (`001BB`), takže v tichu sa nič nestane až do
  ďalšieho slova. Dĺžku vety `zvuk` nezmeria — počíta vzorky za pevné okno;
  vplyv posuvníka ukážu zápisy do `RLDR0L` (port `0Eh` z `0264h`) vo výpise
  sondy (HANDOFF 6.34).
- `+banka4`, `-banka4` — osadí a vyberie druhý modul RAM na 40000h (HANDOFF
  6.51). Okno ho berie z nastavení len pri štarte, sonda ho vie meniť za behu;
  `+banka4 kD6 RAM4B~ . . .` povie „Dobrý večer“ štyrikrát, bez neho dvakrát.
- `cas:+7d`, `budik` — hodiny a budík. `cas:` posunie čas, ktorý hlási RTC
  (`+2h`, `-30m`, holé číslo sú sekundy), `budik` vypíše hodiny vedľa
  alarmových registrov, masky a stavu. Bez nich sa zmeškaný budík odmerať
  nedá: vyčkať skutočný týždeň nie je meranie (HANDOFF 6.15).
  Vypnutý stroj sa na budík **zobudí sám** (HANDOFF 6.32): `cas:` to
  ohlási na tokene, ktorý minútu budíka trafil, a každý ďalší token sa na to
  pred behom spýta. Trafiť treba **do** minúty budíka, nie za ňu — je to
  hrana. Značky `?text` rozlišujú veľké písmená a prepis je veľkými
  (`?DOBR`, nie `?dobr`); nechytená značka prebehne celý rozpočet a meranie
  potom ukazuje päťminútové vypnutie namiesto toho, čo sa meralo.
  Neodkliknutý budík dozvoní a stroj zaspí, lenže `.` sa zastaví na tichu
  medzi zvoneniami — dočkať sa ho dá `spin:`.
- `@TEXT` — čaká, kým sa na **konzole** objaví TEXT (`_` je medzera), a
  vypíše cykly a sekundy od riadku napísaného tesne pred ním, z toho koľko
  bežal samotný program (RAM pod `C000h`). Riadok, za ktorým ide `@`, sa
  odošle bez čakania na ticho — inak by sa odpoveď zjedla alebo zarátala.
  Na stopky zo skutočného stroja sa porovnáva celé číslo: ozvenu riadku
  hovorí ROM aj tam. Púšťa sa z bashu, PowerShell `@` berie ako svoju
  syntax (HANDOFF 6.46).
- `spin:N` — prebehne N inštrukcií a vypíše histogram fyzického PC. Takto
  dostane zaseknutie adresu namiesto dohadu.
- `trace` — od tejto chvíle sleduje porty radiča (`98h`–`9Bh`). Zámerne
  nie `A8h`: ten sa číta v nečinnej slučke a zaplavil by ring buffer.

Pred hádaním, čo firmvér robí, ho radšej spusti a pozri sa. Takto sa
našla chyba `BIT b,(HL)` v jadre aj to, kde presne viazlo formátovanie.

Sondu si pokojne dopĺňaj o dočasnú inštrumentáciu (počítadlá, záznam
udalostí, histogram PC) v kópii zdrojáka v scratchpade — repozitár tým
nešpiň. Takto sa odhalilo, že firmvér povolí DMA skôr, než vydá príkaz
radiču.

## Štýl kódu

Emulátor je C++20, dvojmedzerové odsadenie, `PascalCase` metódy, členy
s podtržníkom na konci. **Komentáre v zdrojákoch po anglicky**,
dokumentácia a používateľské reťazce po slovensky alebo česky.

Komentuj *prečo*, nie *čo*. Pri hardvérových predpokladoch pripíš
adresu v ROM, ktorá ich dokladá — inak ich nikto neskôr neoverí.

Python v `nvda-addon/` sa riadi **štýlom NVDA**, nie štýlom `tools/`:
tabulátory (nie medzery), `camelCase`, riadok do 110 znakov, LF, UTF-8 bez
BOM a každý reťazec pre používateľa cez `_()` s komentárom `# Translators:`
tesne pred ním. Je to vynucované u nich, nie u nás, ale doplnok, ktorý ich
štýl nedodrží, sa nedá poslať ďalej. A licencia je tam iná: **GPL v2+**,
lebo NVDA považuje doplnky za odvodené dielo (`nvda-addon/COPYING.txt`).

## Rozvrstvenie GUI

- `src/win/` je tenká obálka nad Win32 a **o emulátore nevie nič** —
  dá sa vziať do iného projektu tak, ako je. Nech to tak zostane.
- `src/settings.*` je to, čo emulátor vie medzi behmi: súbor
  `nastavenia.txt` v priečinku `config` vedľa EXE, ak taký existuje, inak
  v `%APPDATA%\EurekaA4`. O emulátore nevie nič a nič nehlási — chýbajúci
  súbor znamená defaulty, zlyhaný zápis vráti dôvod volajúcemu, ktorý ho
  ohlási v okamihu úkonu. Viď HANDOFF 6.22.
- **Slovník diskety je zmluva a je jednoslovný.** Disketa buď má **domov**
  (`VirtualDisk::has_home()`, priečinok, z ktorého sa načíta a do ktorého sa
  sama zapisuje), alebo nemá; pre používateľa je tá druhá **„neuložená“**,
  nie „v pamäti“ — v pamäti sú obe, `Mount` priečinok len raz prečíta do
  obrazu. Slovo „RAM“ nepomenúvalo ani jednu z dvoch vecí, na ktorých
  záleží, a dalo sa preto prečítať ako „nedá sa zamknúť“ (6.26, 6.28).
  Jediná výnimka je `FormatTrack`: má rovnakú odpoveď, ale iný dôvod, takže
  má vlastný predikát `formatting_erases()`. **Nezlučuj ich.**
  Značka v `nastavenia.txt` zostáva `*pamat` — je v existujúcich súboroch
  a jej zmena by ticho vyprázdnila každý neuložený slot.
- `src/disk_stash.*` je **zásobník diskiet**: sloty 1 až 9, v ktorých
  diskety **sú**, kým nie sú v mechanike. Disketa je objekt, nie recept na
  jej výrobu — slot, ktorý pri každom vložení vyrobil novú prázdnu, zabil
  Eurekine hromadné kopírovanie a tichou stratou dát (HANDOFF 6.24).
  Odkladajú sa len neuložené diskety; tú s priečinkom drží priečinok. Slot
  označený `*pamat` disketu **má** — vyrobí sa pri jeho založení a znovu pri
  každom štarte (`main.cpp` po `Start()`), nie až pri prvom vložení.
  A `kInsertSlot` sa pýta najprv na to, **čo slot menuje**, a až potom siaha
  na poličku; opačné poradie podávalo disketu z poličky pri slote, ktorý
  medzitým menoval priečinok.
  **Slot 0 zámerne neexistuje** a nie je tu ani polička na disketu bez
  slotu: polička drží jednu, takže druhá odložená by prvú ticho prepísala.
  Neuložená disketa bez slotu je rozhodnutie používateľa, a pýta sa naň
  `MainWindow::ConfirmLosingDiskette` pred **každou** cestou, ktorá by ju
  z mechaniky vytlačila.
- `src/emulator_thread.*` vlastní `EurekaMachine` aj `AudioPlayer` a beží
  na vlastnom vlákne. Vlastní aj zásobník; okno mu posiela číslo slotu
  a späť dostáva v `DiskState`, ktorému slotu disketa v mechanike patrí,
  plus dve atomické masky `stash_holds()` a `stash_locked()` — bez nich sa
  dialóg slotov nemá ako spýtať, či v slote vôbec nejaká disketa je.
  Okno sa stroja **nedotýka**, všetko mu posiela cez
  jednu frontu príkazov — preto tam nie je ani jeden zámok nad strojom.
  Klávesy idú tou istou frontou ako príkazy, aby si prepnutie režimu
  nepredbehlo kláves napísaný po ňom.
  **Sériový kábel do fronty nejde** a nie je to výnimka z pravidla: `TcpLink`
  nie je stroj. Vlákno ho vlastní a pri `Start` zapojí do stroja **zásuvku**
  (`SerialSocket`) a do nej kábel; vymeniť kábel (TCP za COM port, `ea4-7zw.3`)
  tak znamená `Plug` pod zámkom zásuvky, nie prepojenie stroja. Okno volá
  `CableListen`, `CableConnect` a `CableClose` priamo, stroj volá len polovicu
  `SerialLink`, ktorá má vlastný zámok. Nikto z nich nečaká na druhého —
  `Close()` vyhľadávanie mena **zruší** (`GetAddrInfoExCancel`), nečaká naň.
  Udalosti kábla prichádzajú oknu ako `WM_EMU_CABLE` z vlákna kábla, udalosti
  COM portu (`ComLink`: strata, odmietnutý formát) ako `WM_EMU_COM`.
- Vlákno tam nie je kvôli poriadku. Rozbalená ponuka, modálny dialóg aj
  ťahanie okna si spustia **vlastnú správovú slučku**; jednovláknový
  emulátor by v nich stál a pri 22 ms latencie by sa reč zasekla uprostred
  slova. **Nevracaj emulátor do správovej slučky okna.**
- Dialógy sú **skutočné dialógy** zo šablón (`DialogBoxParamW`), nie okná,
  ktoré tak vyzerajú. Rolu „dialóg“ pre NVDA, poradie Tab, Esc, Enter
  a mnemoniky dáva správca dialógov; vlastné `WS_POPUP` okno nedá nič
  z toho. Overiť sa to dá triedou okna — musí byť `#32770`.
- **`WS_GROUP` je to, po čom krúžia šípky, a mýli sa ľahko.** Skupina
  začína prvkom, ktorý ho má, a končí až **ďalším** takým prvkom; čo je
  medzi, patrí do nej, aj keď to fokus prijať nevie. Prepínače
  v `IDD_SETTINGS` preto nekrúžili — skupina pokračovala do `GROUPBOX`
  pod nimi (HANDOFF 6.27). Rovnaká štruktúra v `IDD_NEWDISK` fungovala
  len preto, že **windres dáva `LTEXT` `WS_GROUP` implicitne**, takže
  rozdiel nebol v `.rc` vidieť. Skupinu ukončuj výslovne a overuj
  meraním, nie čítaním: šablónu z hotového EXE vyrobí
  `CreateDialogIndirectParamW` skrytú a `IsDialogMessageW` prijme ručne
  poskladaný `WM_KEYDOWN`, takže na to netreba obrazovku.
- **Aktualizácie sú dve vrstvy** (epic `ea4-hg9`). `src/update.*` sú
  pravidlá bez siete a bez Windows (čo je značka, čo ponúknuť) a drží ich
  `update_test`. `src/updater.*` je WinHTTP, SHA-256 cez BCrypt, výmena EXE
  a dva TaskDialogy; test na to nie je, overené sondou mimo repozitára proti
  skutočnému vydaniu `v2026.9.1` (29. 9. 2026): stiahnuté EXE súhlasí so
  `SHA256SUMS.txt`, bežiaci súbor sa odsunie na `.old` a `.new` nezostane.
  Kontrola beží v `main.cpp` **pred** ROM, disketou aj strojom — preto
  aktualizácia nič neukladá. Automatická má strop tri sekundy aj s DNS
  (`FetchLatestWithin`, WinHTTP sám DNS neobmedzí); ručná strop nemá
  (rozhodnutie majiteľa). Pasca: **`TaskDialogIndirect` je len v Common
  Controls 6**, takže program bez manifestu, ktorý ho linkuje, sa **vôbec
  nenačíta** — v bashi skončí kódom 127 bez jediného slova. Emulátor manifest
  má; sonda alebo test, ktorý linkuje `updater.o`, ho potrebuje tiež.
  Druhá pasca, nájdená skúškou majiteľa: **novú verziu treba spustiť, kým je
  dialóg sťahovania otvorený.** Windows pustí okno dopredu len vtedy, keď ho
  spustil proces, ktorý mal práve fokus; spustená až po zavretí dialógu
  naštartovala za terminálom a hľadala sa Alt+Tabom. Preto overenie, výmena aj
  štart bežia v `Finish` na časovači dialógu, a `main.cpp` si pri štarte fokus
  vypýta aj výslovne (`SetForegroundWindow`).
  Z toho istého dôvodu je ukončovacia cesta v `main.cpp` funkcia `ShutDown`:
  reštart po ručnej aktualizácii (Pomocník, `ea4-hg9.5`) ju spustí **ešte pri
  otvorenom okne** cez `MainWindow::SetUpdateRestart`, spustí novú verziu a až
  potom okno zavrie. Snímku RAM pritom zapíše aj bez vypnutia stroja —
  rovnako ako záchrana pri zavretí konzoly (6.50), lebo reštart kvôli
  aktualizácii nie je rozhodnutie o stroji.
- Súradnice sa nepočítajú nikde. Rozloženie dialógov je v dialógových
  jednotkách v `.rc` a škáluje sa s fontom. Ak by niektorý dialóg pýtal
  layout engine, je príliš zložitý na dialóg.

## Klávesnica a kto ju vlastní

Okno posiela do Eureky **všetko**, takže bežné konvencie Windows sú
v konflikte s hosťom. Platí:

- **Alt neotvára ponuku** — je to modifikátor braillovskej klávesnice
  (`SpecialKey` mu nastavuje bit `0x20`). `WM_SYSKEYDOWN` sa preto
  spracuje a vráti 0. **Ani Alt+F4 nie je výnimka** — Alt+F1 až Alt+F10 je
  rada, ktorá funkciu **pomenuje a nespustí** (Alt+F4 je `E3h` a povie
  „komunikace“; samotné F4 do nej vojde — odmerané, viď nižšie). Je to
  nápoveda, po ktorej sa chodí, a diera v jej strede, ktorá zabije
  emulátor, stojí viac než štandardné zatváranie okna. Okno zatvára
  `F12` → ponuka Súbor → Skončiť — tú cestu Eureke nikdy neberie — alebo
  `F11`, `Ctrl+Q`; a po `F11` či `Shift+F11` funguje aj Alt+F4. Keď je
  zapnuté zachovanie pamäte (`zachovat-ram`) a stroj beží, každá z týchto
  ciest sa najprv spýta, či zavrieť bez uloženia stavu — vypnutý stroj
  ani vypnutý prepínač nie (`MainWindow::ConfirmClosingWithoutPowerDown`,
  obídené len pri chybe disku cez `forceClose_`).
- **F10 ani Shift+F10 nie sú voľné** — Eureka nimi hovorí, kde ste, a robí
  sebakontrolu. Ponuku preto otvára **F12**, uvoľnenie klávesnice **F11**.
- **Voľný kláves neexistuje, ani F11 a F12.** Roky tu stálo, že sú to
  jediné klávesy, ktoré stroj nepozná — z toho, že `KB.H` končí na
  `K_F10`. Hlavička nie je stroj: tabuľka klávesnice PC v ROM (`1DF05`
  indexované scancodom) mapuje `57h` na `CAh` a `58h` na `CBh`. Odmerané
  na bežiacej ROM: **F11 je ROM operačného systému** (`Alt+F11` povie
  „data ROMu“), F12 je nepoužité (samotné mlčí, `Alt+F12` povie
  „nepouzito“). Každá hostiteľská skratka teda niečo hosťovi berie;
  tieto dve berú najmenej z toho, čo bolo v ponuke.
  Späť ich dáva podponuka **Klávesnica → Poslať Eureke kláves**, ktorá
  nestojí žiadny kláves a čítačka ju prečíta.
- **F11 má aj braillovská klávesnica, F12 nie.** Membrána má osem
  funkčných klávesov na riadku 1 a F9, F10 aj **F11** skladá z akordov
  s medzerníkom (`1D541`); F11 je „d-akord“, medzerník + body 1,4,5
  (`9Ch`). Odmerané: povie to isté „ROM operacniho systemu“ ako scancode
  `57h`. Preto `SpecialKey` končí na `VK_F11` a v podponuke je F11
  aktívne v oboch režimoch. Zošedené sú len F12 (akord nemá) a Alt+F11
  s Alt+F12 (Alt je medzerník a ten už akord používa).
- **Tabuľka akordov v `hardware-map.md` je zdroj pravdy, nie zoznam
  nápadov.** `d-akord` = `CAh` v nej stál roky a `PressMembraneKey` ho
  napriek tomu nemal — kód bol dosiahnuteľný bodmi a nedosiahnuteľný
  svojím kódom klávesu, a ten rozdiel bol **tichý**. Keď do tej funkcie
  siahneš, porovnaj ju s tou tabuľkou.
- **Akcelerátorové tabuľky sú dve a to je celý trik.** `IDR_ACCELERATORS`
  platí vždy a je to celá trvalá cena: `F11`, `Shift+F11`, `F12`.
  `IDR_ACCELERATORS_HOST` (`Ctrl+U I M Q R V P K N D H Z`, `Ctrl+0` až `Ctrl+9`
  pre sloty s disketami a `Ctrl+šípka` s `Alt+šípkou` vľavo a vpravo pre
  posuvníky) platí **len keď je
  klávesnica hosťova** — po `F11` alebo `Shift+F11`. Bez toho prefixu idú
  tie klávesy Eureke, takže `Ctrl+H` na exterke naozaj urobí to, čo robí
  na stroji. Bránu vyhodnocuje `MainWindow::HostShortcutsActive()` a pýta
  sa na ňu `win::RunMessageLoop` pri **každej správe**, nie raz na štarte.
- **Text skratky v ponuke sa mení so stavom.** Po `Shift+F11` `F11` nerobí
  nič — `SetPassOnce` ho odmieta a jeho položka je zošedená — takže ponuka,
  ktorá by v tom stave stále písala `F11, Ctrl+R`, radí kláves, po ktorom
  ani nepípne. Prefix nasadzuje a sníma `RefreshShortcutText`
  z `RefreshMenu`. Písmená si číta späť z ponuky, takže ich `.rc` menuje ako
  jediný; keď na to siahneš, zachovaj to. Overiť sa to dá zvonka, ale len
  **po pozíciách** — `MF_BYCOMMAND` cez hranicu procesov vráti −1.
- **Kto pridá položku do tej druhej tabuľky, musí vedieť o jednorazovke.**
  Okno stlačenie nevidí (zje ho `TranslateAccelerator`), takže ho
  `HostKeepsKey` nemá na čom minúť a `F11` by zostalo nachystané navždy —
  presne ten tichý sticky režim. Míňa to `WM_COMMAND` v `main_window.cpp`
  podľa `HIWORD(wParam) == 1`, s výnimkou `ID_KEYBOARD_PASSONCE`
  a `ID_KEYBOARD_RELEASE`, ktoré ten stav vlastnia samy.
- **Zošedená položka `WM_COMMAND` vôbec nepošle.** Odmerané 9. 9. 2026 na
  skrytom okne s ručne poskladaným `MSG`: keď akcelerátor ukazuje na zošedený
  príkaz, `TranslateAccelerator` aj tak vráti 1 — správa je zjedená a slučka
  ide ďalej — ale `WM_COMMAND` nepríde žiadne. Jednorazovku to nezabíja len
  preto, že **každý prvok hostiteľskej tabuľky je `Ctrl` alebo `Alt`
  s niečím**: stlačenie samotného modifikátora nie je akcelerátor, dôjde do
  okna a nastaví `passOnceUsed_`, a pustenie druhého klávesu ju minie. `Alt`
  príde ako `WM_SYSKEYDOWN` a `HostKeepsKey` ho vidí rovnako (posuvníky,
  14. 9. 2026); že jeho pustenie po `Shift+F11` a `Alt+šípke` neotvorí
  ponuku, vyskúšal majiteľ. Preto tam holý kláves nedávaj, ak jeho položku
  `RefreshMenu` niekedy zošedí — `F11` by zostalo nachystané a **nebolo by to
  na čom spozorovať**.
- **Hostiteľské skratky sú `Ctrl` s písmenom, nie `Ctrl+Shift`.** Nie je to
  vec vkusu: do `Ctrl+Shift` vešajú iné programy svoje **globálne** skratky
  (`RegisterHotKey`) a tie vyhrávajú nad akcelerátorovou tabuľkou okna, nech
  ju bráni čokoľvek — kláves do aplikácie nedôjde vôbec a je to **ticho**.
  Na stroji majiteľa takto roky nefungovali `Ctrl+Shift+H` a `Ctrl+Shift+R`.
  Diagnostika: skúsiť si kombináciu zaregistrovať sám; `RegisterHotKey`
  vráti chybu **1409** (`ERROR_HOTKEY_ALREADY_REGISTERED`), keď ju už
  niekto drží.
- **Akcelerátorové tabuľky sú jediný vlastník hostiteľských skratiek.**
  `TranslateAccelerator` ich zje skôr, než ich okno uvidí, takže preklad
  klávesov na vlákne o nich nevie a vedieť nemá. Nepridávaj druhú
  kontrolu skratky do prekladu.
- **Akcelerátor zje stlačenie, ale nie pustenie.** Pustenie príde do
  `WndProc` normálne. Pre stroj je to neškodné (break bez make), ale pre
  čokoľvek so stavom je to pasca: jednorazovka na F11 sa takto míňala sama
  hneď po nachystaní. Preto sa míňa len na klávese, ktorého **stlačenie**
  okno naozaj videlo. Rovnaká pasca zožrala akord v braillovskom režime.
- **Uvoľnenie klávesnice (`released_` v `MainWindow`) je stav okna, nie
  stroja.** Okno kláves jednoducho nepošle a nechá ho `DefWindowProc`.
  Pri každej zmene sa posiela `PostFocusLost()`, inak by hosťovi zostal
  visieť modifikátor, na ktorý už pustenie nikdy nepríde.

## Čítačka obrazovky je tretí hráč o klávesnicu

NVDA sedí nad aplikáciou v nízkoúrovňovom hooku, takže rozhoduje **skôr než
okno**. Nič v `main_window.cpp` preto nevie klávesu vziať čítačke — to sa dá
len dohodou, a tá je v `nvda-addon/`: doplnok uspí NVDA nad oknom triedy
`EurekaA4EmulatorWindow` a nikde inde, takže ponuka a dialógy sa čítajú ďalej.

Emulátor do toho hovorí vlastnosťami okna, ktoré si doplnok číta cez
`GetPropW` z druhého procesu. `EurekaA4.KeyboardReleased`
(`PublishKeyboardState`) hovorí, komu patrí klávesnica — overené na bežiacom
procese: pri štarte je `0`, po `Shift+F11` `1`, po vrátení zase `0`.
`EurekaA4.SpeechRate` a `EurekaA4.Volume` (`PublishSliders`, od 14. 9. 2026)
nesú polohy posuvníkov; doplnok sa po `Ctrl+šípke` alebo `Alt+šípke` pozrie,
či sa zmenili, a novú polohu ohlási.

Tri veci, na ktoré si dať pozor:

- **Názov triedy okna a názvy vlastností sú zmluva medzi dvoma projektmi.**
  Premenovanie ktoréhokoľvek doplnok vypne, a **potichu** — nič nezlyhá,
  NVDA len prestane spať alebo hlásiť posuvníky. Všetky názvy sú
  v `main_window.cpp` aj v `eurekaa4emulator.py` a musia si zodpovedať;
  počty polôh posuvníkov (32 a 21) má doplnok napevno podľa `src/sliders.h`.
- **Klávesy posuvníkov doplnok sleduje, nie berie.** Skript na `Ctrl+šípku`
  v aplikačnom module by mal prednosť pred skriptom zaostreného prvku a vzal
  by editačným poliam v dialógoch emulátora skok po slovách. Doplnok sa preto
  registruje do `inputCore.decide_executeGesture`, ktorý NVDA volá **pred**
  kontrolou spánku, a vždy vráti `True`. O `F11` vedieť nemusí: kláves, ktorý
  išiel Eureke, polohu nezmení a doplnok mlčí.
- **Jednorazovka (F11) sa zámerne nepublikuje.** Vyzerá to logicky — na
  jeden kláves patrí klávesnica hosťovi — ale prebudená čítačka by práve
  ten kláves zjedla ako svoj príkaz, okno by ho nikdy nevidelo a
  jednorazovka by zostala nachystaná navždy. To je ten istý tichý sticky
  režim, na ktorom sa už raz `HostKeepsKey` popálilo.
- **Kláves NVDA si čítačka necháva aj v spánku.** `Insert` je pre Eureku
  platný kláves (`8Dh`), takže sa doň dostane len dvoma rýchlymi
  stlačeniami za sebou (vlastná finta NVDA) alebo cez `Shift+F11`.
- **Ponuková lišta nie je okno**, patrí HWND hlavného okna. Objekty ponuky
  teda nesú triedu `EurekaA4EmulatorWindow` a spánok viazaný na triedu okna
  ich uspí tiež — ponuka je po `F12` ticho a ozve sa až prvá šípka, lebo
  rozbaľovacie menu už vlastné okno (`#32768`) je. Doplnok sa preto pýta aj
  na `GetGUIThreadInfo` a v režime ponuky nespí. Platí to pre čokoľvek
  ďalšie, čo bude žiť na tom istom HWND.

## Konzola je diagnostika, nie výstup

Emulátor je program GUI subsystému, takže **konzolu nemá**, pokiaľ si ju
nevypýta. Nevyžiadané okno konzoly pri štarte zoberie fokus a potom sa
musí hľadať Alt+Tabom — to je šum, nie informácia. `host_console.cpp`:

- `AttachToParentConsole()` na začiatku. Je zadarmo a neotvára okno; robí
  len to, že `--help` a `--diag` spustené zo shellu píšu tam, kam majú.
- `OpenConsole()` konzolu naozaj vyrobí, a preto je len pre výstup, ktorý
  si používateľ vyžiadal menom: `--diag`, `--help`, zapnutie diagnostiky
  v Nastaveniach.
- Štandardné handly sa preberajú **len keď tam nič použiteľné nie je**.
  Inak by `EurekaA4Emulator.exe --help > subor.txt` poslalo nápovedu na
  obrazovku namiesto do súboru.

**Z toho plynie pravidlo: čo je pre používateľa, nesmie ísť cez
`host::Print`.** Padlo by to do konzoly, ktorú nikto neotvoril, a zmizlo
by potichu. Patrí to do `MessageBox` — ten existuje vždy a čítačka ho
ohlási ako dialóg a prečíta. Takto sú riešené chyby pri štarte, zlyhanie
zvuku a hlásenia pri ukladaní diskety.

Toto pravidlo si už raz vybralo daň: `Ctrl+D` pri vypnutej diagnostike
posielal vetu „zapnite ju v Nastaveniach“ cez `host::Print`, teda do
konzoly, ktorá v tej chvíli ešte neexistuje — skratka vyzerala pokazene
namiesto vypnutej (HANDOFF 6.20). Rozhoduje o tom teraz okno, nie vlákno
stroja, a to z dvoch dôvodov: vlákno stroja nesmie otvárať okná a
`MessageBox` si spustí vlastnú správovú slučku, takže by na ten čas
zastavil emuláciu aj zvuk.

**Do textov pre používateľa nepatria implementačné detaily.** Ani návody na
klávesy v popiskách, ani vysvetlenie, prečo je niečo zošedené, ani kedy sa čo
vnútri vyrobí. Každé slovo v popiske, v riadku zoznamu a na tlačidle sa číta
**nahlas pri každom prechode**, takže text navyše nie je pomoc, je to šum — a
keď opisuje náš mechanizmus, býva navyše nepravdivý z pohľadu používateľa.
Zamietnuté 31. 8. 2026: `Neuložená disketa (vznikne pri vložení)` (pravda
o kóde, lož o svete — disketa vzniká pri vytvorení) a popiska
`Sloty — vkladá ich F11 a číslo s Ctrl:` (skratky sú v ponuke, v Pomocníkovi aj
v README). Popiska hovorí, **čo tá vec je**; dôvod patrí do README alebo do
komentára v zdrojáku. Zošedený prvok stojí sám. Je to tá istá chyba ako 6.25,
len z druhej strany.

Druhá polovica toho pravidla: **dialóg je na to, čo sa pokazilo alebo si
žiada rozhodnutie, nie na pravidlá, ktorými disk beží.** Podpriečinky sa
ignorujú a nehlási sa to nijako — hlásili sa a používateľ to zamietol ako
otravovanie pri každom štarte (HANDOFF 6.19). Miesto pre takú vec je
README, nie `MessageBox`.

Na konzolu patrí len: `--diag`, výpis diagnostiky, záznam klávesov,
konzolové zariadenie hosťa (a to sa vypisuje **iba** so zapnutou
diagnostikou) a `--help`.

**Zavretie konzoly je skrytý výpadok batérie a zatiaľ sa mu nedá zabrániť.**
Zavretie konzoly nie je zavretie okna — ukončí **každý proces, ktorý je na
nej**, takže krížik alebo `Alt+F4` na diagnostickom okne zabije emulátor
a neprebehne pri tom nič z ukončovacej cesty: ani
`ConfirmClosingWithoutPowerDown`, ani ponuka uložiť neuloženú disketu
a diskety zo slotov, ani zápis snímky pamäte. Pre používateľa to vyzerá
ako zmiznutá RAM — ďalší štart povie „inicializace eureky“.

Stará sa o to `GuardOwnConsole` v `host_console.cpp` — zavretiu nezabráni,
len vezme `Ctrl+C`, viď nižšie — a je **len**
v tej vetve `OpenConsole`, ktorá volá `AllocConsole`. Konzola prevzatá cez
`AttachConsole` patrí shellu, ktorý nás spustil, a brať Close cudziemu oknu
nám neprislúcha; vetva je celá tá poistka, `OwnsConsole()` sa na to nehodí
— po skončení shellu by bola pravdivá aj pre zdedenú konzolu.

Odmerané 24. 9. 2026 na `-mwindows` stube s `AllocConsole`, lebo ani jeden
test sa `host_console.cpp` nedotýka:

- `CTRL_C_EVENT` proces **zabije** — záznam stubu končí na riadku, ktorý ho
  poslal. S obsluhou, ktorá vráti `TRUE`, beží ďalej. **Táto polovica
  funguje** a je dôležitá: konzola si pri otvorení vezme fokus, takže je to
  okno, do ktorého Ctrl+C spadne.
- `DeleteMenu(SC_CLOSE)` vráti 1 a `GetMenuState` potom `-1`, položka
  naozaj zmizne — a zavretiu to **nezabráni**. `WM_SYSCOMMAND`/`SC_CLOSE`
  poslané tomu oknu ukončí proces rovnako s ňou ako bez nej, šesť riadkov
  záznamu v oboch prípadoch. A to je práve cesta `Alt+F4`: `DefWindowProc`
  ho premení na `SC_CLOSE` bez toho, aby sa systémového menu pýtal. Menu
  rozhoduje o tom, čo sa dá **kliknúť**, takže je z toho zošedený krížik
  a nič viac.

**`Alt+F4` na diagnostickom okne teda emulátor ukončí** a odtiaľto sa to
zastaviť nedá: to okno vlastní conhost v inom procese, nemá mu ako
podstrčiť našu procedúru.

Preto je tam **záchrana namiesto obrany**: `host::SetCloseRescue`, ktorú
`main.cpp` naplní tým, čo robí ukončovacia cesta bez dialógov — `Stop()`,
`FlushDisk` a pri zapnutom `zachovat-ram` aj `SaveSnapshot`. Zavretie dáva
**asi päť sekúnd** (odmerané 4921 ms, ostatné vlákna medzitým bežia ďalej),
čo na to stačí a na dialóg nie — a dialóg by tam aj tak nesmel byť, obsluha
beží na vlákne, ktoré podstrčil systém.

Dve veci, ktoré si pri zásahu do toho treba udržať. Snímka sa tu zapisuje
**aj keď stroj nebol vypnutý**, na rozdiel od 6.15: toto nie je okno
emulátora a jeho zavretie nie je rozhodnutie o stroji. A `shutdownTaken`
v `main.cpp` je tam preto, že `Stop()` joinuje vlákno a podáva stroj ďalej,
takže dve súčasné volania nie sú to, na čo je písaný.

Odmerané na skutočnom emulátore: po zavretí jeho konzoly pribudne
`pamat.bin`, s binárkou bez záchrany nepribudne nič. Viď HANDOFF 6.50.

Dve veci okolo toho, ktoré vyzerajú ako drobnosť a nie sú:

- **Nepripájaj sa k rodičovskej konzole pri štarte.** Vyzerá to zadarmo —
  žiadne okno nevznikne — ale konzola žije, kým je na ňu niekto pripojený.
  Spustené z dávky, ktorá potom skončí, by okno toho shellu zostalo visieť
  prázdne celú reláciu. Pripája sa až tam, kde sa naozaj píše: v
  `OpenConsole()` a v `Fail()` (a tam len preto, že proces hneď skončí).
- **`Spustit-Eureku.bat` musí volať `start`.** `cmd` na program GUI
  subsystému **čaká**, takže bez `start` zostane okno dávky na obrazovke
  celý čas behu — konzola je preč z emulátora a vráti sa zadnými dverami.
  Odskúšané oboje.

## Režim, ktorý nepočuť, je chyba

Klávesnica, ktorá nikam nechodí, a pokazená klávesnica sú **obe ticho** —
to je pasca, do ktorej tento projekt padá dokola. Preto každá zmena toho,
kam idú klávesy, znie: `Beep()` hostiteľa, ktorý sa nedá pomýliť
s Eurekiným hlasom z DAC. Klesajúca dvojica = klávesy Eureku opúšťajú,
stúpajúca = vracajú sa, krátky vysoký = jednorazovka nachystaná, nižší =
minutá. Stav navyše stojí v titulku okna, takže NVDA+T na neho odpovie
kedykoľvek, nie len v okamihu zmeny.

`Beep()` je synchrónny a to je v poriadku **len preto, že stroj beží na
vlastnom vlákne**. Keby sa emulátor niekedy vrátil do správovej slučky,
toto je jedno z miest, ktoré by ho zaseklo.

## Čo znamená hotovo

Kým toto neplatí, nehlás hotovo — a nehlás ani „malo by to fungovať“:

1. `build.bat` prejde bez jediného varovania.
2. `run-tests.bat` dá **dvadsaťštyri** riadkov `PASS` — alebo dvadsaťdva, keď na
   stroji nie je Technical Manual a dávka to ohlási. Že sa to preložilo, nie je
   výsledok merania.
3. Dokumentácia dobehla **v tom istom kroku**, nie „potom“. README, keď sa
   zmenilo správanie; HANDOFF, keď v ňom niečo prestalo platiť — ten odsek sa
   nemaže, pripíše sa pod neho, čo už neplatí a prečo; a komentár v zdrojáku,
   ktorý zmenu zdôvodňoval, lebo komentár s neplatným dôvodom je horší než
   žiadny. HANDOFF je nosič kontextu: zastaraná veta v ňom sa číta ako pravda.
4. Reťazce pre používateľa sa overujú na hotovom EXE v UTF-16, nie na zdrojáku.

Až potom sa pýtaj na commit. Keď niečo z toho nevyšlo, povedz to rovno aj
s výstupom — nedokončená vec ohlásená ako hotová stojí viac než nedokončená
vec.

Rozsah drží zadanie: keď zmena spraví neplatnou vec, ktorá je mimo neho,
vypíš ju, nespravuj ju bez slova. Bod 3 je o tom, čo tou istou zmenou
prestalo platiť, nie povolenie prepisovať okolie.

## Git

Commituj len keď o to používateľ požiada. Nepushuj bez vyzvania.

### Vydanie navrhni, keď je to vhodné

Vydania sú tu **častejšie než v bežnom projekte** a je to zámer: emulátor
používajú ľudia, ktorým sa aktualizácia ponúkne sama, takže opravená chyba
alebo nová funkcia má k nim dôjsť hneď, nie v ročnom balíku. Po commite,
ktorý to spĺňa, preto **sám navrhni vydanie** — jednou vetou pri návrhu
commitu alebo po ňom. Nie každý commit je vydanie.

Vhodné je, keď sa od posledného vydania zmenilo niečo, **čo používateľ
pocíti**: opravená chyba, nová funkcia, zmena správania, zvuku alebo textov,
nový doplnok NVDA. A len keď je to hotové podľa „Čo znamená hotovo“ a
pushnuté — vydanie sa zostavuje z `main` na GitHube, nie z lokálneho stromu.

Nevhodné je vydanie len z dokumentácie, testov, workflowov, beadov, HANDOFF
alebo z vnútorného prerábania bez zmeny správania. A ani uprostred rozrobenej
veci, ktorá má viac krokov — vtedy až po poslednom z nich.

Vydanie **nespúšťaj sám**. Je verejné a ponúkne sa každému používateľovi, takže
rozhoduje majiteľ. Spúšťa sa `./release` (skript pre bash v koreni, bez
prípony, preto má v `.gitattributes` vlastné pravidlo LF): pushne, spustí
`vydanie.yml`, počká naň a vypíše adresu. Číslo si workflow dopočíta sám (epic
`ea4-hg9`). Na „Zostavenie“ spustené pushom **nečaká** (od 1. 10. 2026):
`vydanie.yml` volá ten istý `zostavenie.yml` znova so značkou a zverejnenie má
`needs` na jeho úspech, takže zlyhaný preklad či test vydanie zastaví aj tak.
Artefakt z pushu sa použiť nedá — EXE v ňom nesie vývojovú verziu, nie číslo
vydania. Testy s ROM nepúšťa ani CI, ani skript; stoja na „Čo znamená hotovo“
pred commitom. Skript sa preto pred pushom pozrie do `build\otestovany-strom`:
`run-tests` doň po úspešnom behu všetkých dvadsiatich štyroch zapíše hash
stromu, ktorý testoval, a `./release` ho porovná so stromom `HEAD`. Keď
nesedí alebo chýba, spýta sa, či vydať aj tak. Je to hash **obsahu**, nie
commitu, lebo testuje sa pred commitom; počíta sa cez dočasný index
(`build\otestovany-index`) na **začiatku** behu, nie na konci, a skutočného
indexu sa nedotkne. Overené 1. 10. 2026: značka sa rovnala stromu z
`git stash create` necommitnutých zmien. Priebeh vypisuje po riadkoch
len pri zmene a nie cez `gh run watch` — ten prekresľuje obrazovku, čítačka by
čítala dookola to isté, a bez čísla behu sa pýta, ktorý sledovať. Keď v
skripte meníš sledovanie, over ho na už skončenom behu (`source ./release`
načíta funkcie bez spustenia, potom `find_run` a `watch_run`), nie novým
vydaním. Pozor, `find_run` pri nenájdení čaká dve minúty — na skúšku
„nenašlo sa“ sa nehodí.

Konce riadkov drží `.gitattributes`, nie ty: `* text=auto` ukladá do
repozitára LF, `*.bat` zostáva CRLF (`cmd.exe` na LF-only dávkach vie
zlyhať na `if/else` a `goto`, a až za behu) a `*.py` LF kvôli štýlu NVDA.
Pravidlo `eurekatech/** -text` tam stálo do 20. 9. 2026, kým bol manuál
v strome; teraz je mimo neho, takže konverzia sa ho netýka a pravidlo je
preč. V súbore po ňom zostal komentár — keby sa priečinok vrátil, musí sa
vrátiť aj ono.

Keby si tam niekedy pridával pravidlo pre binárky, musí byť **posledné** —
pri zhode viacerých vzorov vyhráva to nižšie, takže len tak prebije
`* text=auto` nad sebou. A keď uvidíš diff, v ktorom je prepísaný celý
súbor namiesto zmenených riadkov, nie je to tvoja zmena, sú to konce
riadkov.
