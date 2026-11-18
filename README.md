# Bitcoin duomenu analize

3-ioji papildoma praktine uzduotis. Darbas sudarytas is triju savarankisku daliu;
sioje repozitorijoje kiekviena gyvena atskirame kataloge.

| Dalis | Katalogas | Zyma | Bukle |
|---|---|---|---|
| 1. Merkle medis su Libbitcoin | `merkle/` | `a3-merkle` | padaryta |
| 2. Savo Bitcoin Core mazgas | `node/` | `a3-node` | ruosiama |
| 3. Bitcoin duomenu analize su Python | `rpc/` | `a3-rpc` | ruosiama |

Aplinka: Windows 10, Visual Studio 2022 Community, Python 3.12.8.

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
| Boost | 1.72.0, NuGet paketai `boost*-vc141` |
| secp256k1 | NuGet `secp256k1_vc141` 0.1.0.19 |

**Kodel ne `master`.** Dabartinis `master` (v4) yra C++20 ir turi tik `builds/msvc/vs2026`
sprendima, o aplinkoje yra Visual Studio 2022. `v3.8.0` turi `builds/msvc/vs2022` ir
priklausomybes, pasiekiamas per NuGet.

### Kas pakeista bibliotekoje

Bibliotekos saltinis nekeistas. Pakeisti **du build nustatymai**
`builds/msvc/properties/Common.props`, abu - toolset v143 eilutese:

| Nustatymas | Buvo | Tapo | Kodel |
|---|---|---|---|
| `LanguageStandard` | `stdcpp20` | `stdcpp14` | Boost 1.72 `asio/async_result.hpp` nesikompiliuoja su MSVC C++20 concepts keliu (87 klaidos). v3.8.0 yra C++11/14 kodas; v141 eilute ir taip nurodo `stdcpp14`. |
| `ConformanceMode` | `true` | `false` | `src/unicode/unicode.cpp:668` priskiria `arguments[argc] = '\0';`, t. y. `char` i `char*`. Su `/permissive-` tai klaida. v141 eilute ir taip nurodo `false`. |

Abu pakeitimai tik suvienodina v143 nustatymus su v141, kuriam sis kodas buvo rasytas.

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

Pirma - biblioteka:

```
git clone --depth 1 --branch v3.8.0 https://github.com/libbitcoin/libbitcoin-system.git deps/lbs-v3
nuget restore deps/lbs-v3/builds/msvc/vs2022/libbitcoin-system.sln -PackagesDirectory deps/packages
```

Tada `deps/lbs-v3/builds/msvc/properties/Common.props` abu pakeitimai is lenteles auksciau, ir:

```
msbuild libbitcoin-system\libbitcoin-system.vcxproj /p:Configuration=ReleaseLIB /p:Platform=x64 ^
        /p:PlatformToolset=v143 /p:NuGetPackageRoot=<kelias>\deps\packages\
```

Rezultatas: `deps/lbs-v3/bin/x64/Release/v143/static/libbitcoin-system.lib`.

**Susiejimo niuansas.** `libbitcoin-system.lib` objektuose liko Boost automatinio
susiejimo direktyvos su vardu `vc142` (Boost 1.72 is `_MSC_VER` taip atpazista v143),
o NuGet pateikia `vc141` failus. Jie ABI suderinami, todel `deps/boost-link` kataloge
sukurtos kietosios nuorodos `vc141` -> `vc142` vardais. Programa kompiliuojama su
`/MT`, nes `ReleaseLIB` naudoja statine vykdymo bibliotekaa.

Programa:

```
cd merkle
scripts\build.bat
```

### Paleidimas

```
build\merkle.exe            mainnet blokas 100000 su tarpiniais lygiais
build\merkle.exe --test     testu rinkinys
build\merkle.exe --txid <hex> --txid <hex> ...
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

Is viso: 10 | praejo: 10 | nepraejo: 0
```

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
  scripts/build.bat
```

### Apribojimai

Tai saknies skaiciuotuvas, ne validatorius. Tikras konsenso kodas papildomai aptinka
CVE-2012-2459 tipo mutacijas (dubliuotu lapu poras, kurios duoda ta pacia sakni).
Skaiciuojama is `txid`, todel witness saknis (`wtxid`) cia neapimama.

---

## 2 dalis. Savo Bitcoin Core mazgas

Ruosiama.

## 3 dalis. Bitcoin duomenu analize su Python

Ruosiama.
