# Bitcoin duomenu analize

3-ioji papildoma praktine uzduotis. Darbas sudarytas is triju savarankisku daliu;
sioje repozitorijoje kiekviena gyvena atskirame kataloge.

| Dalis | Katalogas | Zyma | Bukle |
|---|---|---|---|
| 1. Merkle medis su Libbitcoin | `merkle/` | `a3-merkle` | padaryta |
| 2. Savo Bitcoin Core mazgas | `node/` | `a3-node` | padaryta |
| 3. Bitcoin duomenu analize su Python | `rpc/` | `a3-rpc` | padaryta |

Aplinka: Windows 10, Visual Studio 2022 Community, Bitcoin Core 32.1.0, Python 3.12.8,
python-bitcoinlib 0.12.2.

---

## 1 dalis. Merkle medis su Libbitcoin

Paskaitos `create_merkle( )` pavyzdys pritaikytas pasirinktai Libbitcoin versijai ir
patikrintas pagal mainnet bloka 100000.

### Pasirinkta aplinka

| | |
|---|---|
| Biblioteka | `libbitcoin-system`, zyma **v3.8.0** |
| Commit | `b60f86ff4ea5ee2c83b2b2cabb4aeed86bb4e69d` (2023-08-17) |
| Kompiliatorius | MSVC 19.42.34436, toolset v143 (Visual Studio 2022 Community) |
| Standartas | C++14 |
| Paketu tvarkykle | vcpkg 2025-07-21, manifestas `merkle/vcpkg.json`, triplet `x64-windows-static` |
| vcpkg baseline | `ec12d917a85839741f8345905f71b3e7f56d9ddc` |
| Boost | 1.86.0 (is baseline) |
| secp256k1 | vcpkg `secp256k1` 2022-07-11, bitcoin-core commit `3efeb9da` |

**Kodel ne `master`.** Dabartinis `master` (v4) yra C++20 ir turi tik `builds/msvc/vs2026`
sprendima, o aplinkoje yra Visual Studio 2022. `v3.8.0` yra C++11/14 kodas ir kompiliuojasi
su VS 2022.

**Kodel Boost 1.86.** vcpkg neturi libbitcoin porto, o naujausia vcpkg Boost versija (1.88)
nebeturi `boost::asio::io_service` ir `tcp::resolver::query` - jie pasalinti 1.87 versijoje,
o v3.8.0 juos naudoja (`include/bitcoin/system/utility/asio.hpp`). Todel manifeste prisegtas
`builtin-baseline` - paskutinis vcpkg commit pries Boost 1.87 atnaujinima. Taip visi Boost
portai yra tos pacios 1.86.0 versijos.

### Kaip gaunama biblioteka

`merkle/vcpkg-ports/libbitcoin-system` yra vietinis vcpkg overlay portas, ijungtas
`merkle/vcpkg-configuration.json`:

| Failas | Paskirtis |
|---|---|
| `vcpkg.json` | versija 3.8.0, Boost moduliai ir `secp256k1` kaip priklausomybes |
| `portfile.cmake` | `vcpkg_from_git` parsiuncia tikslu commit `b60f86ff...` ir uzdeda du patch |
| `CMakeLists.txt` | statine biblioteka is visu `src/*.cpp` ir `src/*.c` |
| `boost-log-1.77-collector.patch` | `log/file_collector` pritaikytas Boost.Log 1.77+ sasajai |
| `boost-interprocess-file-lock.patch` | `unicode/file_lock.hpp` pritaikytas Boost.Interprocess 1.86 |

v3.8.0 rasyta Boost 1.72 laikais, o Boost 1.86 du dalykai pasikeite. Patch tik pritaiko
sasajas, Merkle skaiciavimo kodo neliecia:

| Patch | Kas pasikeite Boost | Kas pakeista |
|---|---|---|
| collector | 1.77: `collector::scan_for_files( method, pattern )` grazina `scan_result`, atsirado grynai virtualus `is_in_storage( )` | perrasomo metodo signatura, `scan_result` uzpildomas is tu paciu skaiciavimu, pridetas `is_in_storage( )` |
| file_lock | pasalinta vidine antraste `detail/posix_time_types_wrk.hpp`; `interprocess_security_attributes` tapo `typedef` | antraste pakeista viesomis, pasalinta pasikartojanti `CreateFileW` deklaracija (ja jau duoda `windows.h`) |

Savas `CMakeLists.txt` naudojamas, nes v3.8.0 `builds/cmake` priklausomybes iesko per
`pkg-config`, kurio Windows aplinkoje nera. Nustatymai paimti is v3.8.0 `builds/msvc`:
C++14, be `/permissive-` (`src/unicode/unicode.cpp:668` priskiria `char` i `char*`),
`BC_STATIC`, `UNICODE`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN`, `/Zc:__cplusplus`.
`WITH_ICU` neapibreziamas: ICU reikalingas tik BIP39 slaptafrazes normalizavimui, ne Merkle medziui.

### API pritaikymas

Paskaitos pavyzdys yra legacy Libbitcoin. Realus skirtumas v3.8.0 atveju yra **vienas**:

| | Legacy | v3.8.0 |
|---|---|---|
| Antraste | `<bitcoin/bitcoin.hpp>` | `<bitcoin/system.hpp>` |
| Erdve | `bc::` | `bc::` (nepakito) |

Katalogai perkelti i `include/bitcoin/system/`, bet vardu erdve liko `libbitcoin`;
`bc::system::` atsiranda tik v4. Todel `bc::hash_list`, `bc::hash_digest`, `bc::null_hash`,
`bc::hash_size`, `bc::data_chunk`, `bc::serializer`, `bc::bitcoin_hash`,
`bc::encode_base16` veikia be pakeitimu.

Papildomai naudojami `bc::decode_hash` ir `bc::encode_hash` - jie dekoduoja ir koduoja
hex su baitu apvertimu, t. y. vercia tarp RPC rodymo ir vidines tvarkos.

### Realizuotos taisykles

1. **Lapai yra txid baitu tvarka.** RPC rodomas hex dekoduojamas i 32 baitus ir
   apverciamas (`bc::decode_hash`). ASCII hex tekstas nejungiamas.
2. **Tevas** - du 32 baitu vaikai jungiami serializatoriumi i tikslius 64 baitus ir
   maisomi SHA256d (`bc::bitcoin_hash`); saknis yra 32 baitai.
3. **Neporinis mazgas dubliuojamas kiekviename lygyje**, ne tik paskutiniame.
   Vienas lapas jau yra saknis.
4. **Galutine saknis apverciama** palyginimui su RPC `merkleroot` (`bc::encode_hash`).

Tuscias sarasas grazina `bc::null_hash`. Tai mokomoji reiksme: tikras Bitcoin blokas
visada turi coinbase. Skaiciuojama is `txid`, ne is `wtxid`.

### Kompiliavimas

Reikia vcpkg su `vcpkg integrate install` (sioje aplinkoje `C:\vcpkg`). Projekte ijungtas
manifesto rezimas, todel pirmas Build pats paleidzia `vcpkg install` ir priklausomybes
sudeda i `merkle/vcpkg_installed/`. Pirmas kartas trunka ilgai, nes kompiliuojami Boost
moduliai ir libbitcoin; veliau naudojamas vcpkg dvejetainis podelis.

Tas pats be Visual Studio:

```
cd merkle
vcpkg install --triplet x64-windows-static --x-install-root=vcpkg_installed\x64-windows-static
```

Programa: Visual Studio 2022 atidaryti `merkle/merkle.sln`, pasirinkti `Debug|x64` arba
`Release|x64` ir Build. Rezultatas: `merkle/build/x64/<konfiguracija>/merkle.exe`.

| Konfiguracija | Paskirtis |
|---|---|
| `Debug` | `/Od` ir pilna derinimo informacija: galima statyti breakpoint `merkle.cpp` ir zingsniuoti per `create( )` lygius. |
| `Release` | `/O2`, galutiniai rezultatai. |

vcpkg kiekvienai konfiguracijai susieja atitinkama bibliotekos varianta: `Debug` - `/MTd`
derinimo versija, todel galima zingsniuoti ir i libbitcoin funkcijas; `Release` - `/MT`.
Libbitcoin ir Boost antrastes itrauktos kaip isorines (`/external:W0`), todel `/W4` ispejimai
rodomi tik programos kodui.

### Paleidimas

Is `merkle/build/x64/Release/` arba Visual Studio (Debugging -> Command Arguments):

```
merkle.exe            mainnet blokas 100000 su tarpiniais lygiais
merkle.exe --test     testu rinkinys
merkle.exe --txid <hex> --txid <hex> ...
```

### Rezultatas

```
Lygis ( 2 mazgu ):
  15b88c5107195bf09eb9da89b83d95b3d070079a3c5c5d3d17d0dcd873fbdacc
  49aef42d78e3e9999c9e6ec9e1dddd6cb880bf3b076a03be1318ca789089308e

Lygis ( 1 mazgu ):
  6657a9252aacd5c0b2940996ecff952228c3067cc38d4885efb5a4ac4247e9f3

Saknis, vidine baitu tvarka : 6657a9252aacd5c0b2940996ecff952228c3067cc38d4885efb5a4ac4247e9f3
Saknis, RPC merkleroot      : f3e94742aca4b5ef85488dc37c06c3282295ffec960994b2c0d5ac2a25a95766
Sutampa                     : TAIP
```

Patikra: `bitcoin-cli -chain=main getblockhash 100000`, tada `getblockheader` lauko
`merkleroot` reiksme.

### Testai

```
[ OK ]   1 lapas yra pats saknis
[ OK ]   2 lapai: SHA256d( a || b )
[ OK ]   3 lapai: neporinis poruojamas su kopija
[ OK ]   5 lapu: sutampa su atskaita
[ OK ]   netinkamas hex ilgis atmetamas
[ OK ]   ne hex simboliai atmetami
[ OK ]   sukeitus lapu tvarka saknis pasikeicia
[ OK ]   pakeitus lapa saknis pasikeicia
[ OK ]   blokas 100000: vidine tvarka
[ OK ]   blokas 100000: RPC merkleroot
[ OK ]   regtest blokas 102: coinbase + mokejimas

Is viso: 11 | praejo: 11 | nepraejo: 0
```

Papildomas testas `regtest blokas 102: coinbase + mokejimas` skaiciuoja 2 dalyje sukurto
bloko sakni is jo dvieju txid (coinbase `a30d10fc...` ir mokejimas `7d5dc082...`) ir lygina
su `getblock` lauku `merkleroot` = `7f73e4e7fecc53148fcef7ec5997e360d03c25ad8dd1959ae2bc7b4a3627a6a9`.

2 ir 3 lapu atvejai isvesti ranka tiesiogiai is `bc::bitcoin_hash`. 5 lapu atvejis
lyginamas su **nepriklausoma rekursyvia realizacija** (`main.cpp`, `reference_root`) -
ta pati klaida dviejose skirtingose realizacijose vienodai pasikartoti negali.

### Sandara

```
merkle/
  src/
    includes.hpp                 bendros antrastes ir <bitcoin/system.hpp>
    impl/merkle/merkle.hpp|cpp   c_merkle: create, leaves_from_display, to_display
    app/main/main.cpp            CLI, testai, nepriklausoma atskaita
  merkle.sln                     Visual Studio 2022 sprendimas
  vcpkg.json                     priklausomybes ir vcpkg baseline
  vcpkg-configuration.json       overlay portu katalogas
  vcpkg-ports/libbitcoin-system  vcpkg overlay portas v3.8.0
  vs/merkle/merkle.vcxproj       projektas: Debug|x64, Release|x64
```

### Integracija i 2 darba

2-ojo darbo repozitorijoje pridetas atskiras rezimas `grandine.exe --bitcoin`
(`src/impl/bitcoin/`, zyma `a3-merkle`). Jis skaiciuoja Merkle sakni su SHA256d ir Bitcoin baitu
tvarka bloko 100000 ir savo regtest bloko 102 txid, o tuos pacius txid per savo maisa parodo,
kad mokomosios maisos saknis yra visai kita. Savos maisos rezimas ir zymos `v0.1`-`v0.4`
nepakeisti, o esami 2 darbo testai po pakeitimo praeina 73 / 73.

```
Bitcoin SHA256d Merkle saknis

mainnet blokas 100000 : f3e94742aca4b5ef85488dc37c06c3282295ffec960994b2c0d5ac2a25a95766  sutampa
regtest blokas 102    : 7f73e4e7fecc53148fcef7ec5997e360d03c25ad8dd1959ae2bc7b4a3627a6a9  sutampa

tie patys 100000 txid su myhash v0.2 : a22c878e34d932cbe732a9db08813db365fb9c584821b36f9a311297a4667295
```

### Apribojimai

Tai saknies skaiciuotuvas, ne validatorius. Tikras konsenso kodas papildomai aptinka
CVE-2012-2459 tipo mutacijas (dubliuotu lapu poras, kurios duoda ta pacia sakni).
Skaiciuojama is `txid`, todel witness saknis (`wtxid`) cia neapimama.

---

## 2 dalis. Savo Bitcoin Core mazgas

### Diegimas ir patikra

Oficialus `bitcoin-32.1-win64.zip` is `https://bitcoincore.org/bin/bitcoin-core-32.1/`
(32.2 tuo metu buvo tik kandidatas `rc1`).

| Patikra | Rezultatas |
|---|---|
| `sha256sum --check SHA256SUMS` | `bitcoin-32.1-win64.zip: OK` (`b5b0c2cd...95b45d`) |
| `gpg --verify SHA256SUMS.asc SHA256SUMS` su raktais is `bitcoin-core/guix.sigs/builder-keys` | 8 geri parasai, 0 blogu |
| `bitcoind --version` | `Bitcoin Core daemon version v32.1.0` |
| `bitcoin-cli --version` | `Bitcoin Core RPC client version v32.1.0` |

### Paleidimas

Windows aplinkoje `-daemon` netaikomas, todel mazgas paleidziamas atskirame lange:

```
bitcoind -regtest -datadir=%USERPROFILE%\bitcoin-regtest-mif
```

Laboratorijos zingsniai yra `node/regtest.sh` (Git Bash). Jis naudoja ta pati kataloga,
numatytaji RPC 18443 ir `regtest/.cookie`, kiekvieno atsakymo pradzioje iraso stebejimo laika,
o rezultatus padeda i `node/results/`:

```
bash node/regtest.sh
```

| Failas | Kas jame |
|---|---|
| `01-getblockchaininfo.txt` | `chain: regtest`, `blocks: 0`, `initialblockdownload: true` |
| `02-getnetworkinfo.txt` | `version: 320100`, `subversion: /Satoshi:32.1.0/` |
| `03-getconnectioncount.txt` | `0` |
| `04-MIF-getbalances.txt` | po 101 bloko `trusted 50`, `immature 5000` |
| `prevouts.json` | MIF neisleistos isvestys pries mokejima |
| `05-mempool-pries.txt`, `06-student-pries.txt` | mempool `size 1`, `confirmations 0` |
| `07-mempool-po.txt`, `08-student-po.txt` | mempool `size 0`, `confirmations 1` |
| `09-MIF-po.txt` | `amount -1`, `fee -0.00000282` |
| `10-decoderawtransaction.txt` | mokejimas is bloko `labblock` |
| `lab.json` | `txid` ir `labblock`, kuriuos naudoja 3 dalis |

Mokejimas `7d5dc082354e142a9b761a111cf7e5acecddb6ed14be423f7aa243c316e16f78`, blokas
`3ecdc6d6fdf60108085c999ff9f56198fc7ec04301fa53ef2ddb6c323c5d0744` (aukstis 102).

Busenu palyginimas: kol mokejimas tik mempool, jis turi 0 patvirtinimu, o mempool dydis 1.
Sukasus viena bloka mokejimas yra bloke, turi 1 patvirtinima, mempool tampa tuscias. Priemimas
i mempool reiskia tik tai, kad mazgas transakcija laiko galiojancia; patvirtinimas atsiranda tik
ja itraukus i bloka.

Po 101 bloko MIF turi 50 BTC naudojamu ir 5000 BTC nesubrendusiu: coinbase atlygi galima
isleisti tik po 100 bloku, todel subrendes tik pirmojo bloko atlygis.

Gavejas gauna 1 BTC; mokesti (282 sat, 2 sat/vB x 141 vB) moka siuntejas, o graza
(48.99999718 BTC) grizta jam i kita isvesti. Gavejo isvestis yra `n=1`, ne `n=0`: isvesciu
tvarka nera fiksuota.

Jei truksta RPC prisijungimo: patikrinti, ar `bitcoind` veikia ir ar `bitcoin-cli` naudoja ta pati
`-datadir`; zurnalas `%USERPROFILE%\bitcoin-regtest-mif\regtest\debug.log`. Mazgas stabdomas
`bitcoin-cli -regtest -datadir=... stop` tik baigus 3 dali.

## 3 dalis. Bitcoin duomenu analize su Python

### Aplinka

```
cd rpc
python -m venv .venv
.venv\Scripts\python -m pip install python-bitcoinlib==0.12.2
.venv\Scripts\python -m pip freeze > requirements.txt
```

`python-bitcoinlib` 0.12.2 modulis `bitcoin.rpc` Windows su Python 3.12 nepasileidzia: importuojant
`bitcoin.core.key` per ctypes ieskoma senos OpenSSL bibliotekos (`libeay32`), ir importas meta
`TypeError`. Todel RPC klientas `rpc/common.py` yra savas (apie 20 eiluciu su `urllib`): tas pats
tinklas, tas pats katalogas, tas pats `127.0.0.1:18443` ir tas pats `regtest/.cookie`, JSON
skaiciai skaitomi kaip `Decimal`. Is `python-bitcoinlib` naudojamas `bitcoin.core.CTransaction`,
kuris veikia ir reikalingas serializacijai be witness.

`common.run( )` klaidas pavercia aiskiu pranesimu: mazgas nepasiekiamas, timeout, RPC klaida
(pvz. `getrawtransaction: No such mempool transaction...`), truksta failo, truksta lauko.

### 1. `rpc_example.py`

```
.venv\Scripts\python rpc_example.py
```

Rezultatas `rpc/results/rpc_example.txt`: `chain regtest`, `blocks 102`, `headers 102`,
`initialblockdownload False`, programos versija `320100 /Satoshi:32.1.0/`, 0 rysiu.

`getnetworkinfo.version` yra programos versija, o tinkla rodo `getblockchaininfo.chain`. Izoliuotas
regtest neturi kitu mazgu, todel 0 rysiu yra normalu. Naujame kataloge `initialblockdownload`
buvo `true`, nes vienintelis blokas yra 2011 m. genesis; po kasimo naujausias blokas yra sviezias,
ir mazgas laiko save sinchronizuotu. Senas paskutinis blokas regtest reiskia tik tai, kad niekas
nekasa, o ne gedima.

### 2. `rpc_transaction.py`

```
.venv\Scripts\python rpc_transaction.py
```

Mokejimas skaitomas `getrawtransaction(txid, 1, labblock)`, todel `txindex` nereikia.

| | Reiksme |
|---|---|
| Ivestis | `9d55fda9...88b8971b:0` = 5 000 000 000 sat (is `prevouts.json`, susieta pagal `txid` ir `vout`) |
| Isvestis n=0 | 4 899 999 718 sat, `witness_v0_keyhash`, `bcrt1qc3mp...me75x8c` (graza) |
| Isvestis n=1 | 100 000 000 sat, `witness_v0_keyhash`, `bcrt1q3lxm...t89zd` (student) |
| Mokestis | 5 000 000 000 - 4 999 999 718 = 282 sat |
| MIF `gettransaction` `fee` | -0.00000282 BTC, pagal absoliucia verte sutampa |
| Tarifas | 282 / 141 vB = 2.00 sat/vB |

Ivestis savo sumos neturi: pora `(txid, vout)` tik nurodo, kuria ankstesne isvesti reikia rasti.
Visos sumos skaiciuojamos sveikais satoshi. Adresas spausdinamas tik jei skriptas ji turi.

Legacy ir SegWit palyginimas (paskaitos transakcija `0627052b...` paimta is
`https://blockstream.info/api/tx/<txid>/hex` ir patikrinta: jos baitu SHA256d lygus tam paciam txid):

| | Mano regtest mokejimas | Legacy `0627052b...` |
|---|---|---|
| txid | `7d5dc082...16f78` | `0627052b...5c2f2` |
| hash (wtxid) | `777e69e7...02472` (kitas) | lygus txid |
| size | 222 | 258 |
| base_size | 113 | 258 |
| weight | 3 x 113 + 222 = 561 | 3 x 258 + 258 = 1032 = 4 x size |
| vsize | ceil(561 / 4) = 141 | 258 |
| scriptSig | 0 baitu | 139 baitai |
| txinwitness | 2 elementai (parasas, viesas raktas) | nera |

`base_size` gautas serializuojant `CTransaction` be witness; formule sutampa su RPC abiem
atvejais. txid skaiciuojamas be witness, todel SegWit parasas jo nekeicia (nera malleability),
o `hash` (wtxid) apima ir witness. Pasirasomas pranesimas nera nei txid, nei wtxid: SegWit
(BIP 143) parasas apima ir isleidziamos isvesties suma. Bloko riba yra 4 000 000 WU.

### 3. `rpc_block.py`

```
.venv\Scripts\python rpc_block.py
```

`getblock(labblock, 2)` grazina visas transakcijas su isvestimis, todel atskiro
`getrawtransaction` kiekvienam txid nereikia.

| Transakcija | Isvestys |
|---|---|
| coinbase `a30d10fc...86834` | 5 000 000 282 sat (50 BTC atlygis + 282 sat mokestis) |
| mokejimas `7d5dc082...16f78` | 4 999 999 718 sat (1 BTC + graza) |
| Is viso | 10 000 000 000 sat = 100 BTC |

Si suma apima graza ir coinbase, todel ji nera nei nauju monetu kiekis, nei ekonominiu mokejimu
apimtis. Mainnet bloko 277316 palyginimas neatliktas: mainnet istorijos mazgo nera.

Antraste surenkama is `getblock` lauku: `version` 4 baitai LE, `previousblockhash` ir
`merkleroot` po 32 baitus apversti, `time`, `bits` (hex skaicius) ir `nonce` po 4 baitus LE.

| Patikra | Rezultatas |
|---|---|
| Mano 80 baitu == `getblockheader(hash, false)` | sutampa |
| SHA256d, apverstas == `hash` | `3ecdc6d6...5d0744`, sutampa |
| `nonce + 1` | `c0cc50f8...f4f21e`, visai kitas hash |

Tai rodo tik, kad hash atkurtas is antrastes; tai nera viso bloko galiojimo patikra (ji dar
reikalautu tikrinti PoW pagal `bits`, transakcijas ir grandines busena).
