# IFJ26 – Překladač jazyka IFJ26

Implementace překladače imperativního jazyka **IFJ26** do cílového mezikódu **IFJcode26** (týmový projekt do předmětu IFJ na FIT VUT v Brně).

## O projektu
Program funguje jako překladač. Na standardním vstupu (`stdin`) načte zdrojový kód v jazyce IFJ26, provede jeho analýzu a na standardní výstup (`stdout`) vygeneruje odpovídající instrukce cílového kódu IFJcode26.

Překladač realizuje všechny fáze překladu:
* **Lexikální analýza (`scanner`)** – tokenizace vstupního zdrojového textu.
* **Syntaktická analýza (`parser`, `expression`)** – rekurzivní sestup pro příkazy a precedenční analýza pro výrazy, tvorba abstraktního syntaktického stromu (`ast`).
* **Sémantická analýza (`semantic`, `symtable`)** – kontrola datových typů, definic proměnných a funkcí pomocí tabulky symbolů.
* **Generování kódu (`generator`, `builtin`)** – překlad AST do instrukcí IFJcode26 včetně podpory vestavěných funkcí.

V případě chyby ve vstupním programu vypíše diagnostiku na `stderr` a ukončí se s příslušným návratovým kódem.

## Implementovaná rozšíření
* `BOOLTHEN` – rozšíření podmínek a logických výrazů
* `CONTROL` – rozšířené řídicí konstrukce
* `FUNEXP` – volání funkcí ve výrazech

## Tým (xmachoa00)
* **xmachoa00** (282808) – 25 %
* **xpaterm00** (280423) – 25 %
* **xsubrtj00** (281781) – 25 %
* **xtovarp00** (281843) – 25 %

## Překlad a spuštění
```bash
make
./ifj26 < zdrojovy_kod.txt > vystup.ifjcode