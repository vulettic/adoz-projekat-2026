# Projektni zadatak 2026: uklanjanje šuma iz audio signala

**Predmet:** Algoritmi digitalne obrade zvuka (ADOZ)
**Student:** Aleksa Vuletić, RA192/2023
**Signal:** [`9.wav`](9.wav)

---

## Sadržaj
1. [Uvod](#1-uvod)
2. [Zadatak 1: Analiza signala](#2-zadatak-1-analiza-signala)
3. [Zadatak 2: FIR filter sa 35 koeficijenata](#3-zadatak-2-fir-filter-sa-35-koeficijenata)
4. [Zadatak 3: Notch filter (IIR filter drugog reda)](#4-zadatak-3-notch-filter-iir-filter-drugog-reda)
5. [Zadatak 4: Filteri višeg reda](#5-zadatak-4-filteri-višeg-reda)
6. [Struktura rešenja](#6-struktura-rešenja)
7. [Zaključak](#7-zaključak)

---

## 1. Uvod

Ulazni signal `9.wav` je 16-bitni PCM stereo snimak sample-ovan na **fs = 48 000 Hz**, dužine oko **10.09 s** (484 176 odbiraka po kanalu). Levi i desni kanal nisu u potpunosti isti (najveća razlika u odbircima je oko 4600), tako da su oba kanala filtirana, svaki sa sopstvenom filter memorijom .

Kao što je utvrđeno u postavci projekta, zadati signal sadrži dva "realna" zvuka i dva generisana sinusa. Cilj je ugušiti sve nepoželjne komponente, pritom minimizirati gubitak ili promenu željenog dela signala.

Korišćeni alati: **Audacity** (za spektralnu i subjektivnu slušnu analizu), **pyFDA** (FIR dizajn, provera notch-a preko nuli i polova), **programski jezik C** (gcc + CMake, VS Code) za samo filtriranje. Većina izvornog koda je uzeta sa računarskih vežbi 6 (FIR, kružni bafer) i 7 (IIR, WAV I/O).

---

## 2. Zadatak 1: Analiza signala

### 2.1 Spektar

Prvi korak je bio **Analyze → Plot Spectrum** nad celim signalom, sa sledećim podešavanjima: *Spectrum, Hann Window, Size 16384, Log Frequency.* Uz size = 16384, frekventna rezolucija postaje 48000 / 16384 ≈ 2.9Hz, što je sasvim dovoljno da se primete uski sinusni pikovi.

Primećujemo dva uska, oštra pika, iz čega lako zaključujemo da su u pitanju čisti sinusi.

| Pik | Nivo |
|---|---|
| **300 Hz** | −16.6 dB |
| **2000 Hz** | −16.5 dB |

![Najviši pik: 300 Hz](slike/prvi_spectrum_najvisi.png)
*Slika 1: Spektrum ulaznog signala 9.wav, najviši pik na 300 Hz.*

![Drugi najviši pik: 2000 Hz](slike/prvi_spectrum_drugi_najvisi.png)
*Slika 2: Drugi najviši pik na 2000 Hz.*

Pored pikova, spektrum ima široko "brdo" energije ispod 1.5kHz i veliku količinu sadržaja između 2 i 16 kHz koji se ponavlja u nepravilnim intervalima.

### 2.2 Spektrogram

Spektrogram (drop down meni izabranog signala → Spectrogram) predstavlja ponašanje svake komponente u vremenu.

- dva sinusa se pojavljuju kao **tanke horizontalne linije** kroz ceo snimak (300Hz i 2000Hz),
- preko ~2kHz pojavljuju se **kratki, nepravilni oblici nalik flekama**: cvrkut ptica i zvukovi cvrčaka
- na dnu je moguće primetiti **zrnastu teksturu, jednako raspoređenu dužinom trake**: ona predstavlja nepoželjni zvuk, za koju je (subjektivnom analizom) zaključeno da zvuči kao mašina za pranje veša.

![Spectrogram before filtering](slike/spectrogram_before.png)
*Slika 3: Spektogram ulaznog signala.*

### 2.3 Slušanje frekventnog pojasa

Da bi identifikovali komponentu preko sluha, delovi spektra su izolovani preko **Effect → EQ and Filters** (48 dB/octave):

- **High-pass 2500 Hz:** ptice i cvrčci, uz jedan visok ton (sinus na 2000Hz curi zato što je ispod granice za samo ~0.3 oktave, tako da je oslabljen samo za ~15dB).
- **Low-pass 1500 Hz:** prigušeni zvukovi veš mašine, plus sinus na 300Hz.
- **Low-pass 200 Hz:** najniži deo mašine, jedva čujno brujanje.

### 2.4 Pronalaženje f1 i f2

**f1 - (donja ivica željenog signala)**: High-pass filter je primenjen na različitim frekvencijama, povećavajući se svaki put (1500, 1600, 1700, 1800Hz) dok nije pronađena frekvencija gde mašina nestaje, a gde je cvrkut ptica i dalje prisutan. Ovo se dešava negde između 1700 i 1800 Hz. Sa tim na umu, **1750Hz je uzeto kao f1.**

![Finding f1](slike/trazenje_f1.png)
*Slika 4: Pronalaženje donje ivice f1.*

**f2 (gornja ivica).** High pass filter je bio primenjen na više frekvencija, na isti način kao i kod f1. Ovaj put je takođe korištena i Normalize funkcija, da bi se tihi delovi signala na visokim frekvencijama i dalje mogli čuti.

- Oko 10kHz cvrkut ptica je počeo da zvuči kao zvukovi miševa ili nekog drugog glodara: u pitanju su viši harmonici istih ptica (zvukovi imaju isti ritam kao cvrkuti ptica).
- Na 17kHz, sa osetljivim slušalicama je i dalje bilo moguće čuti neki vid cvrkuta, međutim, ispostavlja se da je to bilo curenje sadržaja koji se nalazi između 12 i 16kHz. Primenjivanje istog filtera još dva puta je uklonilo curenje (jer je ivica od prolaza filtera postala strmija).
- Izmereno po pojasu: do 16kHz nivo je pratio cvrkute (promene nivoa od ~20dB prate cvrkute); iznad 16kHz postoji samo ravan zvuk, odnosno šum proizveden tokom samog snimanja ili kvantizacije.

**f2 = 16 000 Hz** je usvojeno.

![Finding f2](slike/trazenje_f2.png)
*Slika 5: Pronalaženje gornje ivice f2.*

Takođe je prisutan zvuk koji podseća na doboš, ili na stariji motor od traktora, i on se može čuti čak i iznad 5kHz. U pitanju je više brzih "klikova" koje proizvode **cvrčci**, što se može zaključiti činjenicom da taj nivo ne prati mašinu (korelacija je ~0.04), tako da se može reći da je ovo deo poželjnog signala.

### 2.5 Rezultati analize

| Komponenta | Pojas / frekvencija | Rešenje |
|---|---|---|
| Poželjni signal (ptice, cvrčci) | **f1 = 1750 Hz … f2 = 16 000 Hz** | zadržati |
| Nepoželjni "realni" signal (mašina) | ~40 … ~1750 Hz | FIR band-pass |
| Sinus van opsega | 300 Hz | FIR band-pass |
| Sinus unutar opsega, **f3** | **2000 Hz** | notch filter |

Mašina i sinus od 300Hz nalaze se van opsega [f1, f2], tako da će ih band-pass filter (koji zadržava isključivo sadržaj između f1 i f2) ukloniti. Sinus od 2000Hz nalazi se unutar poželjnog opsega, stoga ne može biti uklonjen od strane band-pass filtera, jer bi to naudilo zvukovima ptica. Za njega nam je potreban uski notch filter.

---

## 3. Zadatak 2: FIR filter sa 35 koeficijenata

### 3.1 Dizajn u pyFDA.

FIR filter predstavlja **band-pass** sa ivicama na f1 i f2. Podešavanja u pyFDA:

| Parametri | Vrednost |
|---|---|
| Response type | Bandpass |
| Filter type | FIR, Windowed FIR |
| Window | **Rectangular** |
| Order | manual, **N = 35** koeficijenata (Minimum ugašen) |
| Frequency unit | kHz, **fs = 48** |
| F_C, F_C2 | **1.75**, **16** |

Dodatne informacije za ovu metodu:

- Metoda prozorne funkcije kreće od idealnog impulsnog odziva, seče ga na N odbiraka i množi ga sa prozorom. Metoda rectangular window bi ga jednostavno zarubio.
- U pyFDA, F_C je ** tačka od -6dB** (pola amplitude), ne -3dB.
- pyFDA normalizuje koeficijente da bi pojačanje bilo tačno 1 (0 dB) u centru propusnog opsega (8,875kHz).
### 3.2 Kvantizacija i export

Koeficijenti su eksportovani iz **b, a** tabele, uz sledeća podešavanja: *Integer, 16 (15), Dec*, gde je **Formatted Data** upaljeno, u [`fir35.csv`](koeficijenti/fir35.csv). U Q0.15, realna vrednost x ∈ [−1, 1) se čuva kao int round(x · 2¹⁵) = round(x · 32768)

```c
int16_t fir_bandpass_35[FIR35_LENGTH] = {
    -109, 860, 194, -577, 544, -322, -1327, 115, -988, -2307, -193, -1647,
    -3580, 183, -2131, -6590, 6436, 18789, 6436, -6590, -2131, 183, -3580,
    -1647, -193, -2307, -988, 115, -1327, -322, 544, -577, 194, 860, -109 };
```

Koeficijenti su **simetrični**, h[k] =  h[34-k], što znači da filter ima **linearnu fazu**: sve frekvencije podjednako kasne, za (N - 1)/2 = 17 odbiraka ≈ 0,35 ms, tako da talasni oblici nisu izobličeni. 

![FIR35 magnitude response](slike/pyfda_Hf.png)
*Slika 6: Amplitudni odziv FIR filtera od 35 koeficijenata.*

![FIR35 impulse response](slike/pyfda_yn.png)
*Slika 7: Impulsni odziv FIR filtera od 35 koeficijenata.*

### 3.3 Karakteristike (izračunato iz kvantizovanih koeficijenata)

| f | 300 Hz | 1000 Hz | 1500 Hz | 1750 Hz | 2000 Hz | 3–9 kHz | 16 kHz | 20 kHz |
|---|---|---|---|---|---|---|---|---|
| \|H\| (dB) | −19.5 | −21.1 | −9.4 | −6.3 | −3.9 | ≈ 0 | −6.5 | −31.6 |

Dve karakteristike pravougaonog prozora ograničavaju ovaj filter:

- **Širok tranzicioni opseg:** oko 0.9 · fs / N = 0.9 · 48000 / 35 ≈ 1.2 kHz. Filter nije u mogućnosti da brže prelazi iz "pass" u "stop". 

- **Slab opseg zaustavljanja :** prvi bočni luk pravougaonog prozora je oko -21dB, bez obzira na N.


### 3.4 Implementacija

Filter je implementiran preko funkcije `fir_circular`, sa računarskih vežbi 6 (fajl u pitanju: `fir.c`) :


- Poslednjih N ulaznih odbiraka se čuvaju u **kružnom baferu** (`history`). Svaki nov odbirak zauzima mesto najstarijeg, gubeći potrebu za shift-ovanjem.
- Pozicija u baferu (`state`) se prosleđuje **preko pokazivača**, a ne čuva kao `static` promenljiva, jer levi i desni kanal moraju imati svoju poziciju i svoju istoriju. `static` promenljiva bi bila zajednička za oba kanala, pa bi se kanali mešali.
- Izlaz se računa kao y[n] = Σ h[i] · x[n − i]. Svaki proizvod je Q15 × Q15 = Q30; MAC funkcija iz `conv.h` ga pomera u Q31, sabira sa **saturacijom** (bez prebacivanja na suprotan znak pri prekoračenju), a rezultat se na kraju vraća u Q15 sa `>> 16`.

### 3.5 Rezultat

| Komponenta | Slabljenje |
|---|---|
| Mašina (40–1500 Hz) | −18.7 dB |
| Sinus 300 Hz | −19.5 dB |
| Sinus 2000 Hz | −3.9 dB |
| Ptice (3–12 kHz) | −0.2 dB |

Mašina i sinus od 300 Hz su oko 10 puta tiši, ali se i dalje čuju. To je i očekivano za kratak filter sa pravougaonim prozorom (široka prelazna zona, nepropusni opseg od samo ~20 dB). Sinus od 2000 Hz je praktično netaknut, jer se nalazi u propusnom opsegu → za njega je potreban notch filter iz Zadatka 3.

![Spektar posle Zadatka 2](slike/spectrum_after_z2.png)
*Slika 8: Spektar signala `Output1.wav` (FIR35). Sinus na 2000 Hz je i dalje prisutan. Duboko udubljenje na ~770 Hz je jedna od nula FIR filtera.*

Izlaz: **`Output1.wav`**.

---

## 4. Zadatak 3: Notch filter (IIR filter drugog reda)

### 4.1 Ideja i formula

Notch filter uklanja jednu frekvenciju, a sve ostale propušta. Pravi se tako što se postave:

- **konjugovano-kompleksni par nula na jediničnom krugu**, pod uglom ±Ω₀ koji odgovara frekvenciji f3. Nula na jediničnom krugu znači da je |H| = 0 tačno na toj frekvenciji.
- **konjugovano-kompleksni par polova pod istim uglom**, unutar kruga, na poluprečniku r < 1. Polovi „poništavaju” uticaj nula svuda osim u neposrednoj blizini f3, pa je udubljenje usko. Uslov r < 1 obezbeđuje stabilnost filtera.

$$H(z) = \frac{1 - 2\cos\Omega_0\, z^{-1} + z^{-2}}{1 - 2r\cos\Omega_0\, z^{-1} + r^2 z^{-2}}$$

Za f3 = 2000 Hz:

$$\Omega_0 = 2\pi \frac{f_3}{f_s} = 2\pi \frac{2000}{48000} = 0.261799 \text{ rad} = 15^\circ, \qquad \cos\Omega_0 = 0.965926$$

Koeficijenti:

| b0 | b1 | b2 | a0 | a1 | a2 |
|---|---|---|---|---|---|
| 1 | −2cos Ω₀ | 1 | 1 | −2r cos Ω₀ | r² |

Širina udubljenja na −3 dB je približno **(1 − r) · fs / π**, dakle što je r bliže jedinici, to je udubljenje uže.

### 4.2 Prevođenje u cele brojeve

Funkcija `second_order_IIR` (računarska vežba 7) očekuje niz **[b0, b1/2, b2, a0, a1/2, a2]** u formatu Q15, gde je ceo broj = round(vrednost · 32767).

- b1 i a1 su u opsegu (−2, 2), što ne staje u Q15 ([−1, 1)). Zato se čuva **polovina** vrednosti, a u `iir.c` se MAC za taj koeficijent poziva **dva puta**.
- 1.0 ne može da se predstavi u Q15, pa je b0 = b2 = a0 = 32767 (≈ 0.99997). a0 se ne koristi u računanju.

b1 = −2 · 0.965926 = −1.931852 → b1/2 = −0.965926 → **−31650** (isto za svako r).

| r | a1 = −2r cos Ω₀ | a1/2 | ceo broj | a2 = r² | ceo broj | niz |
|---|---|---|---|---|---|---|
| 0.90 | −1.738666 | −0.869333 | −28485 | 0.8100 | 26541 | {32767, −31650, 32767, 32767, −28485, 26541} |
| 0.95 | −1.835259 | −0.917630 | −30068 | 0.9025 | 29572 | {32767, −31650, 32767, 32767, −30068, 29572} |
| 0.98 | −1.893215 | −0.946607 | −31017 | 0.9604 | 31469 | {32767, −31650, 32767, 32767, −31017, 31469} |
| 0.99 | −1.912533 | −0.956267 | −31334 | 0.9801 | 32115 | {32767, −31650, 32767, 32767, −31334, 32115} |

### 4.3 Karakteristika za različito r

Izračunato iz kvantizovanih koeficijenata:

| r | opseg na −3 dB | širina | slabljenje na 2000 Hz |
|---|---|---|---|
| 0.90 | 1302 – 2682 Hz | ~1380 Hz | −64.5 dB |
| 0.95 | 1642 – 2358 Hz | ~716 Hz | −58.5 dB |
| 0.98 | 1852 – 2148 Hz | ~296 Hz | −50.7 dB |
| 0.99 | 1926 – 2075 Hz | ~149 Hz | −44.7 dB |

- Slabljenje nije beskonačno jer je b0 = b2 = 32767/32768, pa se posle kvantizacije nula nalazi za dlaku unutar jediničnog kruga. 45–65 dB je i dalje više nego dovoljno.
- Van ureza pojačanje je ≈ 0 dB.
- **Kompromis:** manje r daje širi urez, koji seče i ptice oko 2 kHz; veće r daje uzak urez koji ptice ostavlja netaknutim.

### 4.4 Provera u pyFDA

Izračunati filter je unet u **P/Z** karticu u pyFDA (fs = 48 kHz): nule na `1∠±15°`, polovi na `0.99∠±15°`. Kartica **b, a** tada prikazuje b = [1, −1.931852, 1], a = [1, −1.912533, 0.9801], isto kao ručni proračun.

(Napomena: u pyFDA ugao mora da se upiše kao `<15o`. Bez slova `o` ugao se čita u radijanima, pa urez završi na 18.6 kHz umesto na 2 kHz.)

![Polovi i nule notch filtera](slike/pyfda_notch_pz.png)
*Slika 9: Polovi i nule notch filtera (r = 0.99). Nule leže na jediničnom krugu u tačkama (0.966, ±0.259), polovi malo unutar kruga.*

![Amplitudni odziv notch filtera](slike/pyfda_notch_Hf.png)
*Slika 10: Amplitudni odziv notch filtera: uzak urez na 2 kHz, svuda drugde 0 dB. (Dno ureza izgleda kao ~−20 dB samo zato što tačke grafika ne padaju tačno na 2000 Hz; teorijski je |H| = 0 na f3.)*

![Impulsni odziv notch filtera](slike/pyfda_notch_yn.png)
*Slika 11: Impulsni odziv notch filtera: h[0] = 1, zatim prigušeno oscilovanje na 2 kHz (perioda 0.5 ms) koje zamire za nekoliko ms. Za razliku od FIR-a, impulsni odziv je beskonačan (IIR) zbog povratne sprege.*

### 4.5 Izbor r

Pre pisanja koda, uticaj različitih širina ureza je proveren slušno u Audacity-ju (Notch Filter na 2000 Hz, Q = f3 / širina). Zatim je C kodom napravljen `Output2.wav` za r = 0.90, 0.95, 0.98 i 0.99 (fajlovi `Output2_r090.wav` … `Output2_r099.wav`).

Sinus je uklonjen za svako r; razlika je u tome koliko ptica oko 2 kHz nestane zajedno sa njim. **r = 0.99** zvuči najbolje i ima najuži urez (~150 Hz), pa je ono usvojeno:

```c
static int16_t notch_2000Hz_r099[6] = { 32767, -31650, 32767,
                                        32767, -31334, 32115 };
```

### 4.6 Implementacija

Notch se primenjuje na izlaz FIR filtera (FIR35 → notch) preko funkcije `second_order_IIR`, koja računa jednačinu diferencija:

$$y[n] = b_0 x[n] + b_1 x[n-1] + b_2 x[n-2] - a_1 y[n-1] - a_2 y[n-2]$$

Svaki kanal ima svoje `x_history[2]` i `y_history[2]` (dva prethodna ulaza i dva prethodna izlaza).

### 4.7 Rezultat

| Komponenta | Ulaz | Output2 | Promena |
|---|---|---|---|
| Sinus 2000 Hz (Audacity, Peak) | −16.5 dB | −64.5 dB | **−48 dB** |

![Spektar pre filtriranja](slike/spectrum_before.png)
*Slika 12: Spektar ulaznog signala.*

![Spektar posle Zadatka 3](slike/spectrum_after_z3.png)
*Slika 13: Spektar signala `Output2.wav` (FIR35 + notch, r = 0.99). Pik na 2000 Hz je nestao.*

Sinus se više ne čuje. Mašina se i dalje čuje, ali to nije posao notch filtera: to je posledica kratkog FIR filtera → Zadatak 4.

Izlaz: **`Output2.wav`**.

---

## 5. Zadatak 4: Filteri višeg reda

### 5.1 FIR filteri sa 77 i 129 koeficijenata

Filteri su projektovani u pyFDA sa istim podešavanjima kao u Zadatku 2, samo sa N = 77 i N = 129, i izvezeni u [`fir77.csv`](koeficijenti/fir77.csv) i [`fir129.csv`](koeficijenti/fir129.csv). Oba su simetrična (linearna faza). Kod FIR129 su prvi i poslednji koeficijent jednaki 0 (idealni odziv tu prolazi kroz nulu); ostaju u nizu zbog dužine i simetrije.

<details>
<summary>Koeficijenti FIR filtera sa 77 koeficijenata</summary>

```c
int16_t fir_bandpass_77[FIR77_LENGTH] = {
    -422, 15, -270, -556, -41, -305, -568, 46, -195, -441, 275, 38, -220,
    585, 309, -8, 864, 497, 65, 995, 484, -113, 895, 203, -601, 567, -335,
    -1382, 119, -1029, -2403, -201, -1716, -3729, 190, -2219, -6864, 6703,
    19570, 6703, -6864, -2219, 190, -3729, -1716, -201, -2403, -1029, 119,
    -1382, -335, 567, -601, 203, 895, -113, 484, 995, 65, 497, 864, -8, 309,
    585, -220, 38, 275, -441, -195, 46, -568, -305, -41, -556, -270, 15,
    -422 };
```
</details>

<details>
<summary>Koeficijenti FIR filtera sa 129 koeficijenata</summary>

```c
int16_t fir_bandpass_129[FIR129_LENGTH] = {
    0, -157, -311, -21, -159, -294, 36, -86, -208, 156, 37, -89, 292, 156,
    6, 387, 214, 23, 395, 177, -61, 306, 47, -227, 156, -125, -414, 14,
    -265, -546, -40, -300, -559, 45, -191, -434, 270, 37, -216, 575, 303,
    -8, 849, 488, 64, 977, 476, -111, 880, 199, -590, 557, -329, -1358, 117,
    -1011, -2362, -197, -1686, -3665, 187, -2181, -6746, 6588, 19235, 6588,
    -6746, -2181, 187, -3665, -1686, -197, -2362, -1011, 117, -1358, -329,
    557, -590, 199, 880, -111, 476, 977, 64, 488, 849, -8, 303, 575, -216,
    37, 270, -434, -191, 45, -559, -300, -40, -546, -265, 14, -414, -125,
    156, -227, 47, 306, -61, 177, 395, 23, 214, 387, 6, 156, 292, -89, 37,
    156, -208, -86, 36, -294, -159, -21, -311, -157, 0 };
```
</details>

![Amplitudni odziv FIR77](slike/pyfda_zad4_Hf77.png)
*Slika 14: Amplitudni odziv FIR filtera sa 77 koeficijenata.*

![Impulsni odziv FIR77](slike/pyfda_zad4_yn77.png)
*Slika 15: Impulsni odziv FIR filtera sa 77 koeficijenata, simetričan oko odbirka 38 (0.79 ms).*

![Amplitudni odziv FIR129](slike/pyfda_zad4_Hf129.png)
*Slika 16: Amplitudni odziv FIR filtera sa 129 koeficijenata.*

![Impulsni odziv FIR129](slike/pyfda_zad4_yn129.png)
*Slika 17: Impulsni odziv FIR filtera sa 129 koeficijenata, simetričan oko odbirka 64 (1.33 ms).*

Poređenje tri FIR filtera (karakteristika iz kvantizovanih koeficijenata, dB):

| | 300 Hz | 1000 Hz | 1500 Hz | 1750 Hz | 2000 Hz | 3–9 kHz | 16 kHz | prelazna zona ≈ 0.9·fs/N |
|---|---|---|---|---|---|---|---|---|
| FIR35 | −19.5 | −21.1 | −9.4 | −6.3 | −3.9 | ≈ 0 | −6.5 | ~1230 Hz |
| FIR77 | −46.6 | −23.6 | −18.7 | −5.8 | −1.0 | ≈ 0 | −5.8 | ~560 Hz |
| FIR129 | −34.9 | −28.1 | −31.2 | −6.2 | +0.2 | ≈ 0 | −6.2 | ~335 Hz |

Izmereno na signalu:

| | mašina 40–1500 Hz | sinus 300 Hz | ptice 3–12 kHz |
|---|---|---|---|
| FIR35 | −18.7 dB | −19.5 dB | −0.2 dB |
| FIR77 | −28.4 dB | −46.6 dB | 0.0 dB |
| FIR129 | −34.9 dB | −34.9 dB | −0.1 dB |

**Komentari:**

- **Duži filter ima užu prelaznu zonu** (≈ 0.9 · fs / N), pa je ivica na f1 strmija: više mašine ispod 1750 Hz se odseca, a ptice iznad ostaju. Mašina ide sa −19 dB (35) na −28 dB (77) i −35 dB (129), što se jasno čuje.
- **Prvi bočni luk ostaje na oko −20 dB bez obzira na N.** To je osobina pravougaonog prozora: duži filter pomera bočne lukove bliže ivici i smanjuje one dalje, ali prvi ne može da spusti. Neki drugi prozor (npr. Hamming) bi dao mnogo dublji nepropusni opseg, ali zadatak propisuje pravougaoni.
- **300 Hz je bolje potisnut kod FIR77 (−46.6 dB) nego kod FIR129 (−34.9 dB).** To zavisi od toga da li 300 Hz padne blizu nule karakteristike ili na vrh bočnog luka, a ne samo od dužine.
- **Cena dužeg filtera:** više množenja po odbirku (129 umesto 35) i veće kašnjenje (64 odbirka = 1.33 ms umesto 17 odbiraka = 0.35 ms). Raste i zbir |h| (2.3 → 2.8 → 3.0), pa je teorijski rizik od prekoračenja veći; MAC iz `conv.h` saturira, a na ovom signalu nijedan odbirak nije odsečen.

FIR129 daje najbolji rezultat i koristi se kao osnova konačnog rešenja.

Izlazi: **`Output_FIR77.wav`**, **`Output_FIR129.wav`**.

### 5.2 Notch filteri 4. i 6. reda

Notch višeg reda se pravi **kaskadnom (rednom) vezom** iste sekcije drugog reda, 2 ili 3 puta: izlaz jedne sekcije je ulaz sledeće. Ukupna prenosna funkcija je H(z)², odnosno H(z)³. Svaka sekcija koristi koeficijente za r = 0.99:

```c
static int16_t notch_2000Hz_r099_4th[2][6] = {
    { 32767, -31650, 32767, 32767, -31334, 32115 },
    { 32767, -31650, 32767, 32767, -31334, 32115 } };

static int16_t notch_2000Hz_r099_6th[3][6] = {
    { 32767, -31650, 32767, 32767, -31334, 32115 },
    { 32767, -31650, 32767, 32767, -31334, 32115 },
    { 32767, -31650, 32767, 32767, -31334, 32115 } };
```

Kaskada se računa funkcijom `Nth_order_IIR` iz računarske vežbe 7. Njen poslednji argument je **broj sekcija** (2 za 4. red, 3 za 6. red). Svaka sekcija ima svoju istoriju, zato su nizovi memorije oblika `[broj_sekcija][2]`. Svi notch filteri se primenjuju na izlaz FIR129.

| Notch | teorijsko slabljenje na 2000 Hz | širina na −3 dB | izmereno na 2000 Hz |
|---|---|---|---|
| 2. red | −44.7 dB | ~151 Hz (1925–2076 Hz) | −44.5 dB |
| 4. red | −89.4 dB | ~231 Hz (1886–2117 Hz) | −75.1 dB |
| 6. red | −134.1 dB | ~288 Hz (1858–2146 Hz) | −72.6 dB |

(izmereno u odnosu na ulazni signal, sa FIR129 ispred notch-a)

Kaskada je proverena i u pyFDA: u P/Z kartici su unete iste nule i polovi kao za 2. red, ponovljeni 2 odnosno 3 puta (redna veza množi prenosne funkcije, pa se nule i polovi ponavljaju). Kartica b, a tada daje:

- 4. red: b = [1, −3.863703, 5.732051, −3.863703, 1], a = [1, −3.825066, 5.617983, −3.748947, 0.960596]
- 6. red: b = [1, −5.795555, 14.196152, −18.800878, 14.196152, −5.795555, 1], a = [1, −5.737599, 13.913649, −18.242474, 13.636767, −5.511515, 0.94148]

![Polovi i nule notch filtera 4. reda](slike/pyfda_notch4_pz.png)
*Slika 18: Polovi i nule notch filtera 4. reda. Oznaka (2) pored svake nule i pola znači dvostruku nulu odnosno dvostruki pol.*

![Amplitudni odziv notch filtera 4. reda](slike/pyfda_notch4_Hf.png)
*Slika 19: Amplitudni odziv notch filtera 4. reda.*

![Impulsni odziv notch filtera 4. reda](slike/pyfda_notch4_yn.png)
*Slika 20: Impulsni odziv notch filtera 4. reda.*

![Polovi i nule notch filtera 6. reda](slike/pyfda_notch6_pz.png)
*Slika 21: Polovi i nule notch filtera 6. reda. Oznaka (3) znači trostruku nulu odnosno trostruki pol.*

![Amplitudni odziv notch filtera 6. reda](slike/pyfda_notch6_Hf.png)
*Slika 22: Amplitudni odziv notch filtera 6. reda.*

![Impulsni odziv notch filtera 6. reda](slike/pyfda_notch6_yn.png)
*Slika 23: Impulsni odziv notch filtera 6. reda.*

Na graficima amplitudnog odziva dno ureza je na oko −20 dB (2. red), −40 dB (4. red) i −60 dB (6. red). Teorijski je na tačno 2000 Hz |H| = 0, a dno izgleda konačno samo zato što tačka grafika ne pada tačno na f3. Ipak se jasno vidi da se slabljenje u decibelima množi brojem sekcija: |H|² u dB je 2 · |H| u dB. Impulsni odziv počinje sa h[0] = 1, zatim osciluje na 2 kHz (perioda 0.5 ms) i zamire za oko 2–3 ms; sa svakom dodatnom sekcijom amplituda te oscilacije raste (≈ 0.02 → 0.04 → 0.06), jer svaka sekcija dodaje svoj „odziv” na 2 kHz.

**Komentari:**

- Teorijski, svaka dodatna sekcija dodaje još −44.7 dB na f3. U praksi **4. red** daje oko 30 dB jače slabljenje od 2. reda.
- **6. red** nije merljivo bolji od 4. U tom trenutku je preostali sinus već ispod **šuma kvantizacije**: svaka sekcija zaokružuje svoj rezultat na 16 bita, i taj šum zaokruživanja postaje granica. Polovi na r = 0.99 su veoma blizu jediničnog kruga, pa se greška zaokruživanja u povratnoj sprezi pojačava (izlaz iz C koda se od tačnog proračuna u pokretnom zarezu razlikuje do ~40 LSB, oko 50 dB ispod nivoa signala).
- Kaskada takođe **širi urez** (151 → 231 → 288 Hz), jer svaka sekcija dodaje svoje slabljenje i na ivicama ureza. Dakle viši red nije „besplatan”: uklanja i malo više željenog signala oko 2 kHz.
- Nijedan notch filter ne menja mašinu ni ptice (merenja u ostalim opsezima ostaju ista); deluju samo oko 2000 Hz.

Izlazi: **`Output_notch2.wav`**, **`Output_notch4.wav`**.

### 5.3 Konačno rešenje

Konačni lanac je **FIR129 → notch 6. reda (r = 0.99)**, koji je zvučao najbolje kada su preslušane sve verzije.

Posle filtriranja se i dalje čuju kratka, nepravilna „kuckanja” (oko 39 u 10 s). Analizom je utvrđeno:

- njihova energija je na **2–3.5 kHz**, unutar željenog opsega f1…f2,
- javljaju se u nepravilnim razmacima (za razliku od mašine),
- postojala su i u ulaznom signalu, ali ih je **maskirao** sinus od 2000 Hz; kada se sinus ukloni, postaju čujna,
- kod ih ne proizvodi (izlaz FIR-a se poklapa sa nezavisnim proračunom do ±1 LSB).

Ona su, dakle, deo prirodnog zvuka (ptice/insekti) i ne mogu se ukloniti linearnim filterom, a da se ne uklone i ptice u istom opsegu.

**Pre / posle** (Audacity, Plot Spectrum, ista podešavanja; za sinuse vrednost *Peak*, za širokopojasni sadržaj vrednost *Cursor*):

| | ulaz `9.wav` | `OutputFinal.wav` | promena |
|---|---|---|---|
| 150 Hz (mašina) | −35 dB | −83 dB | −48 dB |
| 300 Hz (sinus) | −16.6 dB | −51.3 dB | −34.7 dB |
| 2000 Hz (sinus f3) | −16.5 dB | −85.9 dB | −69.4 dB |
| 3000 Hz (ptice) | −43.2 dB | −43.0 dB | ≈ 0 dB |

Na 150 Hz slabljenje je veće od proseka za mašinu (−35 dB na celom opsegu 40–1500 Hz), jer FIR129 ima nulu blizu 150 Hz.

Put sinusa od 2000 Hz kroz zadatke: ulaz −16.5 dB → posle FIR35 (Zadatak 2) −20.4 dB → posle notch-a 2. reda (Zadatak 3) −64.5 dB → posle FIR129 + notch-a 6. reda (Zadatak 4) −85.9 dB.

![Spektar pre](slike/spectrum_before.png)
*Slika 24: Spektar ulaznog signala.*

![Spektar posle](slike/spectrum_final.png)
*Slika 25: Spektar signala `OutputFinal.wav`. Sve ispod ~1.5 kHz je ispod dna grafika. Visok, tanak pik je preostali sinus od 300 Hz (−51 dB); izgleda visoko samo zato što Audacity skalira grafik prema najglasnijoj tački fajla (ptice na −33.5 dB). Iznad f1 oblik je isti kao kod ulaza.*

<details>
<summary>Očitavanja kursorom (slike)</summary>

| | ulaz | konačno |
|---|---|---|
| 150 Hz | ![](slike/spectrum_before_150Hz.png) | ![](slike/spectrum_final_150Hz.png) |
| 300 Hz | ![](slike/spectrum_before_300Hz.png) | ![](slike/spectrum_final_300Hz.png) |
| 2000 Hz | ![](slike/spectrum_before_2000Hz.png) | ![](slike/spectrum_final_2000Hz.png) |
| 3000 Hz | ![](slike/spectrum_before_3000Hz.png) | ![](slike/spectrum_final_3000Hz.png) |
</details>

Izlaz: **`OutputFinal.wav`**.

---

## 6. Struktura rešenja

### 6.1 Fajlovi

| Fajl | Poreklo | Uloga |
|---|---|---|
| `main.c` | vežba 7, prilagođen | čita `9.wav`, provlači signal kroz sve lance filtera, upisuje sve izlaze |
| `fir.c`, `fir.h` | vežba 6 | `fir_circular`: FIR filter sa kružnim baferom |
| `iir.c`, `iir.h` | vežba 7 | `second_order_IIR`, `Nth_order_IIR`: IIR sekcije i kaskade |
| `conv.h` | vežba 7 | MAC funkcije (množenje i sabiranje) sa saturacijom |
| `wav.c`, `wav.h` | vežba 7 | čitanje WAV zaglavlja |
| `fir_coeffs.h` | novo | FIR koeficijenti (35, 77, 129) iz pyFDA |
| `notch_coeffs.h` | novo | notch koeficijenti (r = 0.90 … 0.99, 4. i 6. red) |
| `CMakeLists.txt` | vežba 7 | prevođenje; `fir.c` dodat u listu izvornih fajlova |

Funkcije filtera, koeficijenti i rad sa fajlovima su u odvojenim fajlovima; `main.c` ih samo povezuje.

### 6.2 Tok programa

1. Otvara se `9.wav`, čita se i proverava zaglavlje (16 bita, stereo, PCM).
2. Otvaraju se svi izlazni fajlovi i u svaki se upisuje privremeno zaglavlje (`open_wav`).
3. Signal se čita u blokovima od 256 frejmova. Za svaki blok:
   - isprepletani odbirci (L R L R …) se razdvajaju u niz za levi i niz za desni kanal,
   - oba kanala prolaze kroz tri FIR filtera,
   - izlazi FIR filtera prolaze kroz notch filtere,
   - svaki rezultat se ponovo prepliće i upisuje u svoj fajl (`write_stereo`).
4. Na kraju se u svako zaglavlje upisuje stvarna veličina podataka i fajlovi se zatvaraju (`finish_wav`).

Svaki filter i svaki kanal ima **svoju memoriju** (FIR: `history` + `state`; IIR: `x_history` + `y_history`), jer stanje filtera zavisi od svih prethodnih odbiraka *tog* signala.

### 6.3 Izlazi

| Fajl | Lanac | Zadatak |
|---|---|---|
| [`Output1.wav`](izlazi/Output1.wav) | FIR35 | 2 |
| [`Output2.wav`](izlazi/Output2.wav) | FIR35 → notch 2. reda, r = 0.99 | 3 |
| [`Output2_r090.wav`](izlazi/Output2_r090.wav), [`Output2_r095.wav`](izlazi/Output2_r095.wav), [`Output2_r098.wav`](izlazi/Output2_r098.wav), [`Output2_r099.wav`](izlazi/Output2_r099.wav) | FIR35 → notch za svako r | 3 (izbor r) |
| [`Output_FIR77.wav`](izlazi/Output_FIR77.wav) | FIR77 | 4 |
| [`Output_FIR129.wav`](izlazi/Output_FIR129.wav) | FIR129 | 4 |
| [`Output_notch2.wav`](izlazi/Output_notch2.wav) | FIR129 → notch 2. reda | 4 |
| [`Output_notch4.wav`](izlazi/Output_notch4.wav) | FIR129 → notch 4. reda | 4 |
| **[`OutputFinal.wav`](izlazi/OutputFinal.wav)** | **FIR129 → notch 6. reda** | **4 (konačno rešenje)** |

### 6.4 Provera

- Impulsni test: izlaz funkcije `fir_circular` za jedinični impuls je tačno niz koeficijenata.
- Svi FIR izlazi se poklapaju sa nezavisnom konvolucijom (numpy) do ±1 LSB.
- Notch izlazi se poklapaju sa jednačinom diferencija u pokretnom zarezu sa istim koeficijentima (mala razlika potiče od zaokruživanja u povratnoj sprezi).
- Svi izlazi su iste dužine kao ulaz; nijedan odbirak nije odsečen.

### 6.5 Prevođenje i pokretanje

Potrebni su `gcc` i `cmake` (verzija 3.10 ili novija). Iz korena projekta:

```bash
cd kod
mkdir -p build && cd build
cmake ..
make
./iir_filter
```

- Program mora da se pokrene **iz direktorijuma `kod/build/`**, jer su putanje relativne u odnosu na trenutni direktorijum: ulaz se čita sa `../../9.wav` (dakle `9.wav` mora biti u korenu projekta), a izlazi se upisuju u `kod/build/output/` (direktorijum se pravi automatski ako ne postoji).
- Jedno pokretanje pravi 7 izlaznih fajlova iz tabele 6.3 (sve osim `Output2_r090.wav` … `Output2_r099.wav`).
- Izlaz za drugo r se dobija promenom `#define NOTCH` u `main.c` (npr. `notch_2000Hz_r090`), ponovnim prevođenjem (`make`) i pokretanjem; `Output2.wav` je tada notch sa izabranim r. Fajlovi `Output2_r0xx.wav` su napravljeni na taj način i ručno preimenovani.
- Fajlovi u direktorijumu `izlazi/` su kopije izlaza iz `kod/build/output/`.

---

## 7. Zaključak

Analiza je pokazala da se željeni signal (ptice i cvrčci) nalazi između **f1 = 1750 Hz** i **f2 = 16 000 Hz**, da je ispod njega nepoželjna mašina, da je sinus od 300 Hz van opsega, a sinus od **f3 = 2000 Hz** unutar opsega.

Band-pass FIR filter uklanja sve van opsega f1…f2. Njegov kvalitet zavisi od dužine: 35 koeficijenata daje samo ~19 dB, a 129 koeficijenata ~35 dB slabljenja mašine. Pravougaoni prozor ograničava nepropusni opseg na oko −20 dB kod prvog bočnog luka.

Sinus unutar opsega uklonjen je notch filterom čiji su koeficijenti izračunati ručno. Veće r daje uži urez koji ostavlja više željenog signala; izabrano je r = 0.99. Kaskadna veza do 4. reda dodaje ~30 dB slabljenja, dok 6. red ne donosi dalje poboljšanje zbog 16-bitnog šuma kvantizacije.

Konačno rešenje, **FIR129 + notch 6. reda**, slabi mašinu za oko 35 dB i sinus od 2000 Hz za oko 70 dB, dok željeni signal iznad f1 ostaje nepromenjen.
