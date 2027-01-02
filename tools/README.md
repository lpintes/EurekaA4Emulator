# Nástroje na analýzu ROM

Čistý Python 3, bez závislostí. ROM sa hľadá cez premennú `A4ROM`,
inak na `C:\b\a4rom.dmp`.

| nástroj | čo robí |
|---|---|
| `z180dis.py` | disassembler Z80/Z180 (knižnica, importuje sa) |
| `z180len.py` | dĺžky inštrukcií (knižnica) |
| `dis.py LO:HI [LO:HI …]` | disassembluje rozsahy fyzických adries |
| `pasinline.py ZDROJ.PAS [-o VYSTUP] [-i] [--strip]` | k bajtom v `inline(...)` v zdrojáku Turbo Pascalu pripíše disassembler ako komentáre `{LD BC,0901h ;}`, každú inštrukciu zvlášť, takže text medzi zátvorkami sa dá rovno preložiť. Koncové ` ;` (prázdny komentár assemblera) je značka nástroja: opakovaný beh nahradí a `--strip` odstráni len také komentáre, nikdy autorove. Konštanty z `const` v tom istom súbore pozná a meria podľa hodnoty ako Turbo Pascal; konštantu z iného súboru berie ako premennú (slovo). Prvok, ktorý nevie prečítať, ohlási s číslom riadku a nezapíše nič. ROM nepotrebuje |
| `strings_kam.py MIN LO HI` | reťazce s dekódovaním Kamenických/KEYBCS2 |
| `rommap.py` | entropia a zloženie ROM po 4 KB blokoch |
| `ports.py` | mapa I/O portov lineárnym rozmetaním inštrukcií |
| `latches.py` | odkazy na tiene riadiacich latchov + súhrn po bitoch |
| `melodies.py` | vyrenderuje melódie z ROM do `../audio/melodie/` |
| `speech_wav.py [ROM] [LO] [HI] [RATE]` | dáta reči (`20000h–40000h`) do `../audio/` ako 8-bit WAV pri φ/(20·41) ≈ 7493 Hz |
| `drive_steps.py IN OUT T0 T1 KROK…` | vystrihne kroky hlavičky z nahrávky mechaniky a odčíta z nich šum točenia (HANDOFF 6.54); ROM nepotrebuje. Patril k sade z cudzích mechaník, ktorú od 24. 10. 2026 nahradili nahrávky Eureky |
| `sada-mechaniky.sh NAHRÁVKY CIEĽ [ZISK]` | z nahrávok skutočnej Eureky (Luboš Krejča) zostaví sadu `src/res/zvuky-mechaniky` cez `ffmpeg`, bajtovo rovnakú ako v strome (HANDOFF 6.54); nahrávky v strome nie sú |

## `dumprom/` — program, ktorý ROM vyčíta zo skutočnej Eureky

`dumprom.s` je zdroják `DUMPROM.COM` v assembleri Z180, `DUMPROM.COM` je
hotový program, ktorý ide do vydania; ako ho majiteľ stroja použije, hovorí
README. Je v ňom len náš kód — volania BDOS a registre HD64180 sú rozhranie
(`PRAVNE.md`, bod 5).

`build.sh` ho zostaví GNU binutils pre Z80 (`apt install binutils-z80`)
a skontroluje, že program končí pod svojím bufferom na `2000h`. Treba ho len
po zmene zdrojáka.

Ten istý skript zapíše aj `DUMPROM.IMG`, obraz diskety Eureky (819 200
bajtov) len s `DUMPROM.COM`, ktorý SAMdisk zapíše na skutočnú disketu.
Poradie je surový obraz SAMdisku: všetky stopy hlavy 0, potom hlavy 1,
v každej stope sektory podľa ID; logické sektory sú v nich preložené ako
v `SectorOffset` v `src/virtual_disk.cpp`. Overené raz proti obrazu
z iného nástroja (HANDOFF 6.55).

Oba súbory sú commitnuté a vydanie ich balí tak, ako sú. Preto ich workflow
„Zostavenie“ pri každom pushi a pull requeste zostaví nanovo a zlyhá, keď sa
nezhodujú s repozitárom bajt na bajt — po zmene `dumprom.s` treba `build.sh`
spustiť a commitnúť aj výsledok. `disk_test` (`DumpromImageHoldsTheProgram`)
zase prečíta obraz cez prekladanie emulátora a overí, že nesie práve
`DUMPROM.COM`; tak sa tabuľka v `build.sh` a v `SectorOffset` nemôže ticho
rozísť.

Overené v emulátore (HANDOFF 6.55): na našej ROM zapíše `A4ROM.DMP` s MD5
`9aa101ab69fc367e114e1a84b08feea1`, aj s osadenou rozšírenou RAM. Vetvy pre
27C256, Advanced English, neznáme rozloženie a nečakanú mapu pamäte
emulátor nemodeluje; overené sú mutáciou.

## `clktest/` — ako sa správa obvod hodín na skutočnej Eurece

`CLKTEST.COM` (zdroják `clktest.s`, zostaví `build.sh` ako pri `dumprom`)
zisťuje to, v čom sa datasheet ICM7170 a model emulátora líšia (HANDOFF
6.63). Na skutočnej Eurece bežal 30. 12. 2026; výsledky a čo z nich platí sú
v HANDOFF 6.63. Model je odvtedy upravený a dáva to, čo skutočný stroj.
`NAVOD.txt` je český návod pre toho, kto ho na stroji púšťa; posiela sa spolu s COM.

Spustenie: skopírovať na disketu Eureky, Shift+F7, `CLKTEST`. Trvá asi pol
minúty, medzitým nič nestláčať. Výsledok zapíše do `CLK00.TXT` (ďalší beh
`CLK01.TXT`, nič neprepíše). Keby Eureka povedala, aby sa vypla, stačí ju
vypnúť a zapnúť: zapnutie rukou naplánuje budík znova. Keby sa zasekla bez
slova, prerušenia sú zakázané a štyri šípky nezaberú — treba ju vypnúť
vypínačom stroja.

Do počítadiel času nepíše. Mení masku, príkaz a alarmové registre a potom ich
vracia cez `schedule_alarm`. Testy `B2` a `B3` povolia na zlomok sekundy
prerušovací výstup hodín; ROM ho s budíkom povoľuje tiež, s udalosťou stotín
sa to na skutočnom stroji prvý raz skúsilo týmto programom. Na anglickej Advanced sa program odmietne spustiť.

Každý riadok je jeden test: `C` príkaz, `M` maska, `A` alarmové registre
prečítané späť (stotiny, hodina, minúta, sekunda, mesiac, deň, rok, deň
v týždni), `ST` logický súčet všetkých prečítaných stavov, `N` počet čítaní
s bitom budíka a za ním sekunda a stotiny každého z prvých ôsmich,
šestnástkovo (rovnaký čas sa vypíše len raz). `OLD` a `NEW` sú alarmové
registre pred testom a po obnovení. Nižšie sú očakávania spred merania:
„my“ je model pred úpravou, „datasheet“ kópia prerobená podľa neho. Skutočný
stroj vyšiel podľa „datasheet“ okrem `M1` (`N` je 1). Presné sekundy a počty `N` sa medzi behmi líšia,
a v `ST` pribúda `08` alebo `10`, keď sa počas testu zmení sekunda či minúta.
Rozhodujú preto len uvedené bity:

- `F0` — bity 1 až 3 pri nulovej maske. My žiaden, datasheet áno.
- `F1` — bit 0 pri nulovej maske a zhodnom budíku. My nie, datasheet áno.
- `B1`, `B2`, `B3` — bit 7 stavu. My je nastavený v `B1` a `B2`, v `B3` nie;
  datasheet len v `B2`.
- `H1` správna hodina, `H2` zlá, `H3` zlá s bitom 6, `H4` zlá s bitom 7. Budík
  sa ohlási (`N` nad nulou) u nás pri `H1` a `H4`, podľa datasheetu pri `H1`
  a `H3`.
- `M1` stotiny zamaskované, `M2` stotiny `00`, `M3` stotiny `50`. My `M1`
  `N=00`; datasheet `N` okolo 3, vždy pri stotinách `00`. `M2` a `M3` sú
  kontroly a vyjdú oboma spôsobmi rovnako.

## `eutest/` — merania rýchlosti zo skutočnej Eureky

Autor je Jiří Zadražil (balík opráv z 23. 10. 2026, HANDOFF 6.58 až 6.60).
`EUTEST10.COM` a `EUTEST13.COM` sú programy pre CP/M, ktoré hodinami stroja
odmerajú tri slučky po 1 048 576 obehoch (výpočet, čítanie a zápis pamäte),
medzi meraniami menia porty 50, 54 a 62 a všetko zapíšu na disketu do
`EUTEST10.TXT` a `EUTEST13.TXT`. Na nich stoja modely čakania a obnovovania.

- `build_eutest10.py`, `build_eutest13.py` — generátory. Program poskladajú
  bajt po bajte, ROM ani assembler nepotrebujú:
  `python build_eutest13.py --out PRIECINOK`. Sú prevzaté doslova, nie
  v štýle ostatných nástrojov, aby z nich vychádzal ten istý program, aký
  bežal na stroji — SHA-256 `3e7d8cd7…` pre EUTEST10 a `14817f66…` pre
  EUTEST13, overené 25. 10. 2026.
- `stroj/EUTEST10.TXT`, `stroj/EUTEST13.TXT` — výpisy zo skutočnej Eureky.
  Súbory CP/M, CRLF v 128-bajtových záznamoch; `.gitattributes` ich chráni
  pred konverziou koncov riadkov.
- `compare_measurements.py STROJ.TXT INY.TXT --out VYSLEDOK.json` —
  porovná dva výpisy EUTEST13 meranie po meraní, v stotinách sekundy.

Časy sú binárne čísla vypísané šestnástkovo, nie BCD: `0D:49` je 13 s
a 73 stotín. EUTEST13 píše hodiny, minúty, sekundy a stotiny, EUTEST10 len
sekundy a stotiny.

**Časy z emulátora majú zmysel len v okne.** Hodiny stroja idú podľa
hodín hostiteľa, a okno beží v skutočnom čase. Sonda beží bez brzdy, takže
jej časy neznamenajú nič; dobehnutie programu a prečítané registre áno:

```
diag_probe ROM DISK seq 6000000000 kD6 . EUTEST13~ @TEST_COMPLETE . . ram
```

`kD6` je Shift+F7, spustenie programu z diskety. `ram` na konci disketu
zapíše do priečinka a až potom vymení; bez neho výpis v priečinku nebude.

## `eucpu2/` — inštrukcie procesora na skutočnej Eurece

Autor je Jiří Zadražil (balík z 11. 11. 2026, licencia MIT, HANDOFF 6.64).
`EUCPU2.COM` prejde CCF, DAA, RLD a RRD, zapíše surové príznaky a počty
nezhôd voči pravidlám Z80 a Z180 a odmeria tri slučky hodinami stroja.

- `build_eucpu2.py`, `cpu_module.py`, `raw_module.py`, `asm.py` — zdroje,
  prevzaté doslova. `python build_eucpu2.py --out PRIECINOK` postaví program
  bajt na bajt (SHA-256 `ab51e9aa…`, overené 31. 12. 2026).
- `EUCPU2.COM` a český `NAVOD.txt` pre toho, kto ho na stroji púšťa.
- `stroj/ECPU00.TXT` — výpis z Eureky Luboša Krejču z 30. 12. 2026. Druhý beh
  v ten deň sa líšil len v čítaniach hodín. Jeho riadky `CCF RAW` a `DAA8`
  dávajú tie isté hodnoty, aké drží kontrola `alu=` v `integration_test dc`
  (tá vznikla zo skoršieho výpisu z balíka Jiřího).

Adresy sú vždy **fyzické** (offset v dumpe), nie logické. Prepočet na
logické závisí od stavu MMU: pri common area 1 s CBR=0Bh platí
fyzická = logická + B000h.

```
set A4ROM=C:\b\a4rom.dmp
python dis.py 19837:19880
python strings_kam.py 8 0xd000 0xe000
python latches.py
```
