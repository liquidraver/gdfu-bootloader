# GDFU rádiós frissítés (magyar profil): lépésről lépésre

[English version](COMMUNITY_GUIDE.md)

Ez a leírás a GDFU bootloadert telepíti egy MeshCore/ZephCore repeaterre és egy companionre, hogy a repeater
firmware-ét később **rádión** frissíthesd, és ne kelljen hozzá felmászni.

> **Állapot.** A bootloaderek USB-s telepítését valódi eszközökön próbáltuk ki: egy RAK3401 + RAK13302 1 W repeateren
> és egy Wio Tracker L1 companionön. Mindkettőn OTAFIX volt előtte, és mindkettő megtartotta a beállításait. A proxy
> módba lépés és a kilépés is működik. **Egy rádiós firmware-frissítés már sikerült** (350 KB kb. 2 perc alatt,
> rálátással): a 4. rész még friss, ezért egyelőre maradjon USB-s hozzáférésed a repeaterhez.

## Hogyan kapcsolódik össze

```
Telefonos app ──BLE──> Proxy (a companion proxy módban) ──869,250 MHz rádió──> Repeater (frissítési módban)
```

- **Repeater bootloader** (`<board>_repeater-<verzió>_868_…`): a repeater bootloaderét cseréli. A repeater ugyanúgy
  MeshCore/ZephCore-t futtat; kérésre viszont nem Bluetooth-on, hanem rádión várja az új firmware-t.
- **Companion Bootloader** (`<board>_companion-<verzió>_…`): egy meglévő companion bootloaderét cseréli (Wio Tracker
  L1, Heltec T114, RAK3401). A companion firmware marad; kérésre a board rádiós proxyvá válik.
- **App**: „GFSK DFU Firmware Updater” (Google Play / App Store). Ebben választod ki a célt és küldöd a firmware-fájlt.

A magyar profil (az appban „868” néven) **869,250 MHz, GFSK 125 kbps, 250 kHz-es csatorna**. Csak ebből a forkból
épített bootloaderekkel működik: a repeater és a proxy is innen kell, hogy származzon. Hogy ez a frekvencia, teljesítmény
és kitöltési tényező (duty cycle) ott, ahol adsz, jogszerű-e, azt neked kell ellenőrizned. Egy frissítés alatt a proxy
nagyjából fél percig ad.

## Mire lesz szükséged

- A repeater, a telepítéshez USB-n elérhetően (közvetlenül, vagy egy mellette lévő gépen át, pl. Raspberry Pi).
- Egy companion board a proxyhoz: Wio Tracker L1 (a **Pro 1W** nem), Heltec T114 vagy RAK3401.
- Egy gép Python 3-mal és `adafruit-nrfutil`-lal: `pip install adafruit-nrfutil`.
- A fájlok:
  - repeater bootloader: `<board>_repeater-<verzió>_868_nosd.zip` (RAK3401-hez: `wiscore_rak3401_repeater-…`);
  - Companion Bootloader: `<board>_companion-<verzió>_nosd.zip`;
  - **az egyes boardokon jelenleg futó firmware `.zip`-je** (MeshCore/ZephCore). A telepítés közben szükség lesz rá.

## Beállítások és identitás

Ebben a leírásban semmi nem törli a node identitását, kontaktjait és beállításait: ezek a flash olyan részén vannak,
amihez egyik lépés sem nyúl. Magát a firmware-t az első telepítés (1. rész) egyszer letörli, és rögtön vissza is teszed.

## 1. Miért kell két parancs az első telepítéshez

A legtöbb board Adafruit-alapú bootloaderrel érkezik (gyári Adafruit vagy OTAFIX). Ha egy ilyen bootloader új
bootloadert kap, azt a firmware elejére írja, bármilyen eszközzel küldöd is. Az első parancs után tehát a firmware
eltűnik.

A GDFU bootloader ezt kezeli: ha nem talál firmware-t és az USB-portnak van tápja, **60 másodpercig** USB-s frissítési
módot kínál. Ebben az ablakban ugyanarra a portra elküldöd a firmware-t, és a board visszaáll az eredeti állapotába,
csak már GDFU bootloaderrel. A későbbi, USB-s bootloader-frissítések már megtartják a firmware-t.

Hogy most mi van a boardon: `get bootloader.ver` a CLI-n, vagy a board USB-meghajtóján az `INFO_UF2.TXT` fájl.
Ha már `gdfu-`-val kezdődik, a második parancs nem kell, de nem is árt.

## 2. A repeater bootloader telepítése (USB)

1. Zárj be mindent, ami a repeater soros portját fogja (MeshCore appok, MQTT-hidak, terminálok).
2. Keresd meg a portot: Linuxon / Raspberry Pi-n `/dev/ttyACM0`, Windowson `COMx` (Eszközkezelő → Portok).
3. Futtasd a két parancsot **közvetlenül egymás után**:

   ```bash
   adafruit-nrfutil dfu serial --package <board>_repeater-<verzió>_868_nosd.zip -p /dev/ttyACM0 -b 115200 --singlebank --touch 1200
   sleep 4
   adafruit-nrfutil dfu serial --package <a-repeater-firmware-je>.zip -p /dev/ttyACM0 -b 115200 --singlebank
   ```

   Az első a boardot a bootloaderébe indítja újra (`--touch 1200`), és kb. 5 másodperc alatt felteszi az új
   bootloadert. Pár másodperc múlva a board ugyanazon a porton visszajön, USB-meghajtó nélkül: ez a 60 másodperces
   ablak. A második, `--touch` **nélkül**, visszateszi a firmware-t (kb. 30 másodperc).
4. Ellenőrzés a CLI-n: a `ver` a firmware-edet mutatja, a `get bootloader.ver` azt, hogy `gdfu-<verzió>`, a
   `get radio` és a `get tx` pedig változatlan.

Referencia (RAK3401 + RAK13302, OTAFIX-ről, Raspberry Pi-n keresztül): bootloader 5 s, a port 3 s múlva visszajött,
firmware 29 s, a node 85 s kiesés után újra a hálón volt.

**Lemaradtál az ablakról?** 60 másodperc után a firmware nélküli repeater rádiós frissítési módba vált, és az USB-port
eltűnik. Vagy rádión küldöd el a firmware-t (4. rész), vagy kétszer gyorsan megnyomod a reset gombot: ez időkorlát
nélkül visszahozza az USB-s frissítési módot, és újra futtatod a második parancsot.

## 3. A Companion Bootloader telepítése (USB)

Ugyanaz a két parancs, a companion fájljaival. Windowson például:

```powershell
adafruit-nrfutil dfu serial --package wio_tracker_l1_companion-<verzió>_nosd.zip -p COM5 -b 115200 --singlebank --touch 1200
adafruit-nrfutil dfu serial --package <a-companion-firmware-je>.zip -p COM5 -b 115200 --singlebank
```

A port száma a bootloader és a firmware között megváltozhat: ha a második parancs nem találja a portot, nézd meg újra,
és a 60 másodpercen belül ismételd meg. Referencia (Wio Tracker L1, OTAFIX-ről): bootloader 3 s, a port 4 s múlva
visszajött, firmware 33 s, mind a 351 kontakt megmaradt.

Ami a companionön változik: **eltűnik az UF2-meghajtó** (már nem fér el a proxy mellett). A firmware-t ezentúl a
`.zip`-jéből, `adafruit-nrfutil`-lal flasheld; a `--touch 1200` és a dupla reset továbbra is működik.

## 4. Repeater frissítése rádión (kísérleti)

1. **Tedd a repeatert frissítési módba**: `start ota` a CLI-jén (USB-n, vagy távoli adminnal a hálón át). A firmware
   továbbra is „BLE DFU”-t ír, de a GDFU bootloader rádión figyel. A repeater ettől kezdve nem ismétel. Ha 10 percen
   belül nem indul frissítés, magától visszatér a firmware-hez.
2. **Indítsd el a proxyt** a companionön, az alábbiak egyikével:
   - `start gdfu.proxy` a CLI-n (azokban a ZephCore buildekben, amelyekben megvan ez a parancs);
   - ZephCore menü: System → Device → **GDFU proxy**;
   - tartsd nyomva a user gombot a board resetelése közben.

   A kijelzőn megjelenik a proxy oldal. Amíg a proxy fut, az USB ki van kapcsolva.
3. **Nyisd meg az appot**, és csatlakozz a `GDFU 0x…` eszközhöz. A proxy a **868** profilon indul (869,250 MHz); nézd meg, hogy az app ezt mutatja-e, és ha nem, válaszd ki.
4. Kb. 5 másodpercen belül megjelenik a repeater beaconje (a board nevével). Válaszd ki.
5. Küldd el a repeater **firmware** `.zip`-jét (application csomag). Egy 350 KB-os image kb. egy perc.
6. A frissítés után a repeater az új firmware-rel indul. Ellenőrizd a `ver`-rel.

**Kilépés a proxyból:** tartsd nyomva egy pillanatra a user gombot, amíg nem fut frissítés, vagy várj: 10 perc után
csatlakozott app nélkül, illetve egy befejezett frissítés után 1 perccel visszatér a companion firmware-hez. A reset
is működik.

## 5. A bootloader későbbi frissítése

- **USB-n (ajánlott):** a repeater `_nosd.zip`-je a 2. rész első parancsával, egymagában. A firmware megmarad, nem
  kell második parancs.
- **Rádión:** csak az `_s140_….zip` csomagot fogadja el (a `_nosd.zip`-et még törlés előtt elutasítja). Ez **törli a
  firmware-t**: rögtön utána küldd el rádión a firmware-t is, egy második menetben. Csak akkor használd, ha USB nem
  lehetséges, és soha ne más boardhoz vagy sávhoz készült csomaggal: a rossz sávra került repeatert többé nem lehet
  hallani, és csak helyben, USB-n vagy SWD-vel lehet helyrehozni.

## Hibaelhárítás

| Amit látsz | Teendő |
|---|---|
| A 2. rész után nincs `gdfu-` a `get bootloader.ver`-ben | Az első parancs nem futott le: ellenőrizd a portot, és hogy más nem fogta-e |
| Második parancs: nem találja a portot | Nézd meg újra a portot (változhat), 60 s-on belül próbáld újra; különben dupla reset |
| Telepítés után a repeater néma, USB-n nem látszik | Rádión várja a firmware-t: 4. rész, vagy dupla reset helyben |
| `start ota` kiadva, de nincs mit frissíteni | Várj 10 percet: a repeater visszatér a firmware-hez |
| `start ota` után a repeater eltűnt: nincs beacon, nincs USB, 10 perc után sem jön vissza | A 2026-12-18-i javítás előtti buildek lefagyhattak, ha a rádió nem indult el: reseteld vagy áramtalanítsd; a firmware-rel indul |
| A frissítés félúton megállt | A repeater tovább vár: indítsd újra a frissítést az appból |
| A companion a proxyban ragadt | Nyomd meg röviden a gombot, vagy várj 10 percet, vagy reset |
| A 3. rész után a companionön nincs firmware | Dupla reset, aztán flasheld a firmware `.zip`-et |
| Maga a bootloader sérült | SWD programozó helyben |

## Megjegyzések egyes boardokhoz

- **Minden board** alapból 22 dBm-mel ad; RAK3401 + RAK13302 (1 W) esetén ez a modul teljes kimenete. Az app
  csökkentheti. Ellenőrizd, hogy ez a teljesítmény ott, ahol adsz, jogszerű-e.
- **RAK3401 + RAK13302 (1 W):** a bootloader maga kapcsolja be a modul PA-tápját.
- **Wio Tracker L1 Pro 1W:** ez az image nem támogatja.
