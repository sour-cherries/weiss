```
__        __ _____ ___ ____  ____
\ \      / /| ____|_ _/ ___|/ ___|
 \ \ /\ / / |  _|  | |\___ \\___ \
  \ V  V /  | |___ | | ___) |___) |
   \_/\_/   |_____|___|____/|____/
    find your words with Weiss  


        .-"""-.
       /  o o  \
      |    O    |  ,---.
      |         | / ?_? \    <- "psst... its on the line 42, column 7"
      '~\/\/\/~'  \_____/\
                          \
```

Weiss e un motor de căutare în documente text, scris în C++ pentru cursul de OOP. Îi dai un folder cu fișiere, le indexează, iar tu cauți cuvinte, fraze sau combinații cu `and` / `or` / `not` și paranteze. Greșelile de scriere se corectează automat, iar rezultatele sunt ordonate după relevanță.

Structura proiectului e din template (de asta are CMake, AGENTS.md, GitHub Actions și licența AGPL).

Încă nu are interfață în terminal, doar linie de comandă, iar indexul se face de la zero la fiecare pornire.

## Build și rulare

Ai nevoie de CMake 3.28+ și un compilator cu C++23.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug --parallel 6
./build/oop_main assets < tastatura.txt
```

Fără `< tastatura.txt` poți scrie căutările tu. Pentru teste: `ctest --test-dir build -C Debug --output-on-failure`.

După folder poți da și un fișier cu stop words, altfel le găsește programul singur. Cu `--scorer <nume>` alegi formula de scor de la început, cu `--config <fisier>` folosești alt fișier de setări, iar `--help` arată toate opțiunile.

Setările (câte greșeli tolerează, câte apariții arată, culorile și așa mai departe) sunt în `config.json`, în folderul cu documente.

## Exemple

```
cauta> algorithm and data
cauta> data not java
cauta> (algorithm or java) and not data
cauta> "binary search"           <- fraza exacta
cauta> algo* and not java        <- toate cuvintele care incep cu algo
cauta> algoritm                  <- greseala, se corecteaza singur
```

`and` și `not` se aplică înaintea lui `or`, ca înmulțirea înaintea adunării: `a or b and c` înseamnă `a or (b and c)`. Două cuvinte fără nimic între ele înseamnă `or`. Când cauți ceva cu operatori, programul îți arată și cum a înțeles căutarea.

Între ghilimele cuvintele trebuie să fie unul după altul, în ordinea asta (stop words-urile din frază sunt sărite, dar contează ca loc). Cu `*` se iau cele mai dese 20 de cuvinte care încep așa.

Diacriticele nu contează la căutare: `țară`, `Țara` și `tara` dau aceleași rezultate.

## Comenzi

- `:help` lista de comenzi
- `:stats` statistici despre index și documente
- `:index` afișează tot indexul
- `:demo` demonstrație pentru clasele proiectului
- `:complete <prefix>` completează un prefix cu cuvinte din index
- `:phrase <w1> <w2>` w1 urmat direct de w2
- `:near <w1> <w2> <n>` w1 și w2 la cel mult n cuvinte distanță
- `:scorers` formulele de scor (`bm25`, `tfidf`, `freq`, `pozitie`, `densitate`)
- `:set scorer <nume>` schimbă formula de scor
- `:compare <cuvinte>` compară clasamentul făcut de toate formulele
- `:set typo|raza|pozitii|culori|limita <valoare>` schimbă setările
- `:history` căutările de până acum
- `:again <nr>` repetă o căutare din istoric
- `:quit` ieșire

## Resurse

Bibliotecile din `ext/` (doar headere, luate de la versiunile de mai jos):

- [nlohmann/json.hpp v3.12.0](https://github.com/nlohmann/json/blob/v3.12.0/single_include/nlohmann/json.hpp): citește fișierul de setări
- [cxxopts.hpp v3.2.0](https://github.com/jarro2783/cxxopts/blob/v3.2.0/include/cxxopts.hpp): argumentele din linia de comandă
- [utf8.h v4.0.5](https://github.com/nemtrif/utfcpp/blob/v4.0.5/source/utf8.h): m-a ajutat să merg pe litere, nu pe octeți, ca să meargă diacriticele

Restul:

- [Introduction to Information Retrieval](https://www.cis.lmu.de/publications/introduction-to-information-retrieval.html): indexul inversat, tf-idf și căutarea de fraze cu pozițiile cuvintelor
- [Okapi BM25](https://en.wikipedia.org/wiki/Okapi_BM25): formula de scor din `Entry::getBM25`
- [Levenshtein distance](https://en.wikipedia.org/wiki/Levenshtein_distance): corectarea greșelilor, în `src/index.cpp`
- [Shunting yard algorithm](https://en.wikipedia.org/wiki/Shunting_yard_algorithm): cum transform căutarea cu paranteze în ordinea de calcul, în clasa `Query`
- [learncpp.com](https://www.learncpp.com/)
- [cppreference.com](https://en.cppreference.com/)
- [C++ Core Guidelines](https://github.com/isocpp/CppCoreGuidelines)
- [Refactoring Guru](https://refactoring.guru/design-patterns)
- [CMake Documentation](https://cmake.org/cmake/help/latest/)

## Licență

The project is licensed under [AGPLv3](https://github.com/sour-cherries/weiss/blob/main/LICENSE).

The [template repository](https://github.com/mcmarius/oop-template) itself is licensed under [Unlicense](https://github.com/sour-cherries/weiss/blob/main/LICENSE.template).