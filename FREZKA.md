# FluidNC pro domácí frézku

Vlastní větev `frezka` nad oficiálním vydáním **v4.1.1** ([bdring/FluidNC](https://github.com/bdring/FluidNC), GPLv3).
Účel: opravy, které v 4.1.1 ještě nejsou, a několik pojistek pro stroj ovládaný displejem po sériové lince.
Formát `config.yaml` se nemění, dosavadní konfigurace platí beze změny.

## Co je jinak než ve v4.1.1

### Převzaté opravy (autoři a čísla PR jsou v historii)

| Oblast | Opravy |
|---|---|
| STOP, reset, pauza | reset se neztratí při plné frontě událostí (#1987), zrušení pojezdu v klidu nic nezablokuje (#1986), reset zastaví i přerušení kroků (#1894), kontrola dvířek po resetu (#1977) |
| Najetí na nulu a osy | neúspěšné najetí neotráví další hlášení spínačů (#1893), `$X` uvolní i druhý motor zdvojené osy (#1892), směr pojezdu mimo meze (#1889), blokování G-kódu v kritickém stavu (#1891) |
| Dráha | oblouky: počet úseků, malé celé kružnice, falešný alarm mezí (#1960, #1967, #1968, #1979), změna směru (#1962), čtení čísel (#1970) |
| Výstupy a linka | nedělitelný zápis výstupů I2S (#1896), vysílací fronta UART (#1939, #1945) |
| Karta a web | rychlost při rozpoznání karty (#1924), nahrávání souborů (#1873, #1876, #1916, #1925), WebSocket (#1938), text `PRINT` bez přetečení (#1942) |

### Vlastní změny

| Změna | Chování |
|---|---|
| Zahozený řádek se ohlásí | Když je vstupní fronta plná, odesílatel dostane `[MSG:ERR: …]`. Dřív řádek zmizel potichu. |
| Aktualizace jen v klidu | Firmware přes web nejde nahrát za pohybu, v pauze, při otevřených dvířkách, za běhu programu ani s točícím se vřetenem. Kontroluje se po celou dobu nahrávání i před restartem. |
| Zastavení se neztratí | Pauza, zrušení pojezdu, dvířka, koncový spínač, porucha, alarm a konec pohybu platí i při plné frontě událostí. |
| Vstupy desky se neztratí | Změna stavu vstupu GPIO, která se nevejde do fronty, se zkouší znovu, dokud neprojde. |
| Hlídač zaseknuté úlohy | Zaseknutý program se restartuje (a tím vypne vřeteno) po 30 s místo 5 s, aby restart nevyvolalo jen dlouhé čekání. Oficiální vývojová verze už nerestartuje vůbec (#1881), tady restart zůstává. |
| Start při resetu | Pokračování (`~`) přijaté během probíhajícího resetu se ignoruje. |
| Nahrávání souborů | Po přerušeném nahrání projde hned další pokus. Dřív první pokus po přerušení vždy selhal a soubor se neuložil. |
| Příkazy přes HTTP | Kanál se registruje z obslužné úlohy, ne souběžně s ní; při přetížení web odpoví 503. |
| Hlídač ručního pojezdu | Volba `jog_timeout_ms` u `uart_channelN`: když zařízení, které pojezd spustilo, zmlkne, pojezd se zruší. |

Hlídač je ve výchozím stavu vypnutý (`0`). Zapnutí v konfiguraci:

```yaml
uart_channel1:
  uart_num: 1
  jog_timeout_ms: 1000
```

Hlídač ruší jen ruční pojezd (`$J=`), program ani běžný G-kód nezastaví. Zařízení musí během pojezdu posílat `?` nebo řádky
častěji, než je nastavená doba. Doporučeno 1000 ms; pod 600 ms hrozí zbytečné rušení.
Hlídá se jen zařízení na UART, ne připojení přes Wi-Fi. Když zařízení zmlkne krátce po vlastním pojezdu, může se zrušit i pojezd
spuštěný mezitím odjinud (z webu).

**Není to náhrada nouzového zastavení.** Tlačítko STOP a koncové spínače musí fungovat bez firmwaru.
Známé meze: změna vstupu na rozšiřující desce po UART se při plné frontě událostí stále může ztratit. Z více zmeškaných událostí
téhož druhu platí poslední.

### Změna, se kterou počítat

V kritickém stavu (například sepnutý koncový spínač nebo STOP při startu) se odmítne i běžný G-kód včetně `M3` (#1891).
Ve 4.1.1 ještě prošel.

## Sestavení

```
pio test -e tests     # jednotkové testy na PC
pio run -e wifi       # výsledek .pio/build/wifi/firmware.bin
```

Soubor musí být menší než 1 966 080 B (velikost oddílu na desce se 4 MB).

## Nahrání a návrat

1. Zálohovat `config.yaml` a nastavení (`$S`).
2. Stroj v klidu, vřeteno vypnuté; nahrát `firmware.bin` přes web.
3. Po restartu ověřit `$I` (verze) a `$SS` (hlášení při startu).
4. Zkoušky bez materiálu: STOP, pauza a zrušení pojezdu, najetí na nulu, koncové spínače, teprve potom program.

Návrat: stejným způsobem nahrát oficiální `firmware.bin` 4.1.1. Pokud je v konfiguraci `jog_timeout_ms`,
nejdřív ho smazat, oficiální verze tuto volbu nezná.
Aktualizaci přes web program odmítne, dokud platí `M3` nebo běží program; po alarmu nejdřív reset.
Když web neběží: přidržet BOOT, krátce EN a nahrát po sériové lince přes `esptool` (`--no-stub --baud 115200`).

## Aktualizace z oficiálního projektu

```
git fetch upstream --tags
git rebase --onto vX.Y.Z v4.1.1 frezka
```

Převzaté opravy, které už nové vydání obsahuje, při tom odpadnou. Potom testy, sestavení, kontrola velikosti a zkoušky na stroji.
