# Symulacja przewodnictwa cieplnego (heat-simulation-gui)

Aplikacja desktopowa w Qt 6 do wizualizacji przewodzenia ciepła w prostokątnej płytce
złożonej z dwóch materiałów. Jest rozwinięciem projektu badającego problem
**Volume-to-point Heat Transfer**: szuka się takiego ułożenia materiałów, które najlepiej
odprowadza ciepło z płytki do jednego odpływu.

Płytka składa się z komórek dwóch rodzajów:

- **źródła ciepła**: słabo przewodzą, ale generują ciepło,
- **dobre przewodniki**: nie generują ciepła, ale dobrze je przewodzą.

Ciepło opuszcza układ wyłącznie przez **odpływ** na środku dolnej krawędzi; pozostałe
krawędzie są izolowane (adiabatyczne). Symulacja trwa, aż rozkład temperatury się
ustabilizuje albo użytkownik ją zatrzyma.

## Funkcje

- Mapa cieplna na żywo (paleta *inferno*) z pasekiem skali kolorów.
- Podgląd temperatury komórki po najechaniu kursorem.
- Konfigurowalny rozmiar siatki (10–1000 × 10–1000) i proporcja źródeł ciepła (0–1).
- Regulacja szybkości animacji (co który krok jest rysowany), także w trakcie symulacji.
- Wstępne oszacowanie maksymalnej temperatury (OpenCL) do dobrania skali kolorów.
  Wynik jest zapamiętywany: kolejny Start z tymi samymi parametrami pomija to szacowanie.
- Ekran startowy z animowanym tłem i wbudowana strona pomocy (F1).

## Struktura repozytorium

```
.
├── main.cpp, mainwindow.*            # Okno główne, ekran symulacji
├── gui/
│   ├── headers/, src/                # Biblioteka gui_logic
│   │   ├── HeatFieldView             # Widżet mapy cieplnej
│   │   ├── SimulationRunner          # Uruchamianie symulacji w osobnym wątku
│   │   ├── ColorMap.h                # Palety kolorów (LUT 256 wpisów)
│   │   ├── WelcomeScreen, HelpScreen # Ekran startowy i pomoc
│   │   └── LoadingSpinner            # Wskaźnik ładowania
├── tests/                            # Testy GUI (Qt Test)
└── thermal-conductivity-evaluators-main/
    ├── include/, src/                # Silnik symulacji (FDM/FEM, sekwencyjnie/OpenCL)
    ├── kernels/                      # Kernele OpenCL (wbudowywane w kod przy budowaniu)
    └── tests/                        # Testy silnika (GoogleTest)
```

### Silnik symulacji

Biblioteka `thermal_conductivity_evaluators` udostępnia symulacje w dwóch wariantach
dyskretyzacji (`FDM`: metoda różnic skończonych, `FEM`: metoda elementów skończonych)
i dwóch backendach wykonania (`Sequential`: jeden wątek CPU, `Parallel`: OpenCL).
Obiekty tworzy się przez `SimulationFactory` (`makeSimulation`, `makeSequentialSimulation`,
`makeParallelSimulation`).

GUI używa:

- `ParallelFDMHeatSimulation` do szybkiego oszacowania maksymalnej temperatury,
- `SequentialFEMHeatSimulation` do właściwej symulacji, która co krok przekazuje
  klatkę przez callback do widoku.

## Wymagania

- CMake ≥ 3.30 (wymaganie biblioteki silnika)
- Kompilator C++20 (GCC, Clang lub MSVC)
- Qt 6: `Core`, `Widgets`, `OpenGL` (oraz `Test` dla testów)
- OpenCL: nagłówki, biblioteka ICD i działający sterownik (GPU lub CPU, np. PoCL)

Przykład dla Ubuntu/Debiana:

```shell
sudo apt install cmake g++ qt6-base-dev ocl-icd-opencl-dev opencl-headers pocl-opencl-icd
```

## Budowanie i uruchamianie

```shell
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/heat-simulation-gui
```

Jeśli CMake nie znajduje Qt, wskaż instalację: `-DCMAKE_PREFIX_PATH=/ścieżka/do/Qt/6.x/gcc_64`.

## Testy

Testy GUI (Qt Test) budują się domyślnie (`BUILD_GUI_TESTS=ON`) i działają bez ekranu
(`QT_QPA_PLATFORM=offscreen`):

```shell
ctest --test-dir build --output-on-failure
```

| Test | Zakres |
|------|--------|
| `tst_colormap` | Interpolacja i skrajne wartości palet kolorów |
| `tst_heatfieldview` | Renderowanie mapy cieplnej i typów komórek |
| `tst_simulationrunner` | Generowanie układu, emitowanie klatek, zatrzymywanie |
| `tst_sequential_stop` | Przerywanie symulacji sekwencyjnej przez callback |

Testy silnika (GoogleTest, pobierany automatycznie przez `FetchContent`) włącza się opcją
`BUILD_TESTS`:

```shell
cmake -B build -S . -DBUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Obsługa

1. Na ekranie startowym kliknij **Rozpocznij**.
2. W górnym pasku ustaw **Szerokość**, **Wysokość** i **Proporcję** źródeł ciepła.
3. Kliknij **Start**. Przy nowym układzie pojawi się wskaźnik ładowania na czas
   szacowania maksymalnej temperatury.
4. Suwakiem **Szybkość** zmieniasz, co który krok jest rysowany.

| Przycisk | Działanie |
|----------|-----------|
| **Start** | Uruchamia symulację; przy niezmienionych parametrach używa poprzedniego układu |
| **Stop** | Zatrzymuje symulację, zachowując układ materiałów |
| **Clear** | Czyści widok i porzuca układ; następny Start wylosuje nowy |
| **Menu** | Powrót do ekranu startowego (niedostępny w trakcie symulacji) |
| **Pomoc** / **F1** | Otwiera stronę pomocy (Esc wraca) |

### Legenda kolorów

- od czarnego przez fiolet i pomarańcz do jasnożółtego: temperatura od najniższej do najwyższej na skali,
- **szary**: izolator (krawędź adiabatyczna),
- **turkusowy**: odpływ ciepła.
