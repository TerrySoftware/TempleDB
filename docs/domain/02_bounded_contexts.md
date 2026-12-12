# 02. Konteksty Graniczne (Bounded Contexts)

System TempleDB został podzielony na następujące poddomeny i konteksty graniczne:

## 1. Query Processing Context (Kontekst Przetwarzania Zapytań)
* **Odpowiedzialność:** Parsowanie GraphQL + DDL, walidacja składni, generowanie AST i planu zapytania.
* **Główne pojęcia:** Lexer, Parser, AST Node, Query Plan.

## 2. Storage & Memory Context (Kontekst Pamięci i Zapisu)
* **Odpowiedzialność:** Zarządzanie buforem pamięci RAM, stronicowanie pliku `.tbd`, transakcyjność i spójność plików na dysku Linux.
* **Główne pojęcia:** Page Manager, Buffer Pool, Disk Allocator, `.tbd` File Header.

## 3. Execution Engine Context (Kontekst Wykonawczy)
* **Odpowiedzialność:** Wykonywanie instrukcji z AST na danych wyciągniętych przez Storage Engine, filtrowanie, złączanie i zwracanie wyniku w formacie JSON/GraphQL response.
* **Główne pojęcia:** Executor, Result Set, Data Stream.

## Mapa Kontekstów (Context Map)
[Query Processing] ---> (AST) ---> [Execution Engine] <---> [Storage & Memory]