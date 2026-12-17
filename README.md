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

Paskaitos `create_merkle( )` pavyzdys pritaikytas Libbitcoin versijai v3.8.0 ir patikrintas
pagal mainnet bloka 100000.

### Aplinka

| | |
|---|---|
| Biblioteka | `libbitcoin-system` v3.8.0, commit `b60f86ff4ea5ee2c83b2b2cabb4aeed86bb4e69d` |
| Kompiliatorius | Visual Studio 2022 (MSVC v143), C++14 |
| Priklausomybes | vcpkg is `C:\vcpkg`: Boost 1.86, secp256k1 |

Pasirinkta v3.8.0, nes naujausia Libbitcoin versija reikalauja C++20 ir Visual Studio 2026.
Paskaitos pavyzdys su ja veikia beveik be pakeitimu: skiriasi tik antraste
(`<bitcoin/system.hpp>` vietoje `<bitcoin/bitcoin.hpp>`).

vcpkg neturi Libbitcoin paketo, todel projekte yra jo receptas `merkle/vcpkg-ports/libbitcoin-system`.
Pagal ji vcpkg pats parsiuncia oficialu Libbitcoin koda is GitHub ir sukompiliuoja. Du mazi
pataisymai (`.patch`) tik pritaiko sena Libbitcoin koda prie naujesnio Boost; Merkle skaiciavimo
jie neliecia.

### Kompiliavimas ir paleidimas

Visual Studio atidaryti `merkle/merkle.sln`, pasirinkti `Release|x64` ir Build. Pirma karta
vcpkg pats idiegia priklausomybes, tai uztrunka. Programa atsiranda
`merkle/build/x64/Release/merkle.exe`.

```
merkle.exe                    mainnet blokas 100000 su tarpiniais lygiais
merkle.exe --test             testai
merkle.exe --txid <hex> ...   savas txid sarasas
```

### Kaip skaiciuojama

1. Kiekvienas txid is RPC rodomo hex paverciamas i 32 baitus ir apverciamas: RPC maisas rodo
   atvirkstine tvarka.
2. Du gretimi mazgai sujungiami i 64 baitus ir maisomi SHA256d (du kartus SHA256).
3. Jei lygyje nelyginis mazgu skaicius, paskutinis dubliuojamas. Tai daroma kiekviename lygyje.
4. Galutine saknis vel apverciama, kad butu galima palyginti su RPC `merkleroot`.

Vienas lapas jau yra saknis. Tuscias sarasas grazina nulius (tikras blokas visada turi coinbase).

Kodas: `merkle/src/impl/merkle/merkle.cpp`, testai: `merkle/src/app/main/main.cpp`.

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

Laukiama reiksme is `bitcoin-cli -chain=main getblockheader <bloko 100000 hash>` lauko `merkleroot`.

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

| Ka tikrina | Testas | Eilute |
|---|---|---|
| 1 lapas | "1 lapas yra pats saknis" | [77](merkle/src/app/main/main.cpp#L77) |
| 2 lapai | "2 lapai: SHA256d( a \|\| b )", palyginama su `bc::bitcoin_hash` tiesiogiai | [84](merkle/src/app/main/main.cpp#L84) |
| 3 lapai | "3 lapai: neporinis poruojamas su kopija" | [95](merkle/src/app/main/main.cpp#L95) |
| 5 lapai | "5 lapu: sutampa su atskaita", palyginama su atskira funkcija `reference_root` | [105](merkle/src/app/main/main.cpp#L105) |
| Netinkamas hex ilgis | "netinkamas hex ilgis atmetamas" | [121](merkle/src/app/main/main.cpp#L121) |
| Ne hex simboliai | "ne hex simboliai atmetami" | [136](merkle/src/app/main/main.cpp#L136) |
| Lapu sukeitimas | "sukeitus lapu tvarka saknis pasikeicia" | [143](merkle/src/app/main/main.cpp#L143) |
| Pakeistas lapas | "pakeitus lapa saknis pasikeicia" | [151](merkle/src/app/main/main.cpp#L151) |
| Blokas 100000 | "vidine tvarka" ir "RPC merkleroot" | [158](merkle/src/app/main/main.cpp#L158), [161](merkle/src/app/main/main.cpp#L161) |
| Savas regtest blokas su coinbase ir mokejimu | "regtest blokas 102: coinbase + mokejimas", saknis `7f73e4e7...` sutampa su `getblock` `merkleroot` | [171](merkle/src/app/main/main.cpp#L171) |

5 lapu atvejis lyginamas su atskirai parasyta paprasta realizacija (`reference_root`), kad klaida
nepasisleptu: ta pati klaida dviejose skirtingose realizacijose vienodai nepasikartotu.

### Integracija i 2 darba

2 darbe pridetas atskiras rezimas `grandine.exe --bitcoin` (zyma `a3-merkle`). Jis skaiciuoja
tikra Bitcoin Merkle sakni ir parodo, kad su mano mokomaja maisa ta pati saknis yra visai kita.
Senas rezimas ir zymos `v0.1`-`v0.4` nepakeisti, 2 darbo testai praeina 73 / 73.

```
mainnet blokas 100000 : f3e94742aca4b5ef85488dc37c06c3282295ffec960994b2c0d5ac2a25a95766  sutampa
regtest blokas 102    : 7f73e4e7fecc53148fcef7ec5997e360d03c25ad8dd1959ae2bc7b4a3627a6a9  sutampa

tie patys 100000 txid su myhash v0.2 : a22c878e34d932cbe732a9db08813db365fb9c584821b36f9a311297a4667295
```

### Apribojimai

Programa tik skaiciuoja sakni, bet netikrina, ar blokas galioja. Saknis skaiciuojama is `txid`,
todel witness duomenys (`wtxid`) cia neitraukiami.

---

## 2 dalis. Savo Bitcoin Core mazgas

### Diegimas ir patikra

Oficialus `bitcoin-32.1-win64.zip` is `https://bitcoincore.org/bin/bitcoin-core-32.1/`.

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

`python-bitcoinlib` 0.12.2 RPC dalis Windows su Python 3.12 nepasileidzia (iesko senos OpenSSL
bibliotekos). Todel prisijungimas prie mazgo `rpc/common.py` parasytas savas, apie 20 eiluciu: tas
pats adresas `127.0.0.1:18443` ir tas pats `regtest/.cookie` slaptazodis, sumos skaitomos tiksliai
(`Decimal`). Is `python-bitcoinlib` naudojama transakciju serializacija.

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
