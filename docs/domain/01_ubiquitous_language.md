# 01. Wszechobecny Język (Ubiquitous Language) - TempleDB

Plik definiuje jednolite pojęcia używane w kodzie, dokumentacji i komunikacji zespołu Terry.

| Pojęcie (PL/EN) | Definicja | Kontekst / Przykład |
| :--- | :--- | :--- |
| **TempleDB Engine** | Główny silnik bazy danych wykonujący zapytania w pamięci RAM i na pliku. | Serwer/proces procesujący zapytania. |
| **.tbd File (Storage File)** | Pojedynczy plik bazy danych na dysku zawierający strukturę i dane. | Zastępuje bazy wieloplikowe lub serwerowe. |
| **GraphQL DDL Extension** | Dialekt zapytań oparty na GraphQL rozszerzony o operacje definiowania struktury (DDL). | `createTable`, `dropTable` rozszerzające GraphQL. |
| **Page / Block** | Niskopoziomowa jednostka alokacji pamięci na dysku w pliku `.tbd`. | Warstwa Storage Engine. |
| **Query AST (Abstract Syntax Tree)** | Drzewo Składniowe wygenerowane z zapytania GraphQL po walidacji. | Przekazywane z Parser do Execution Engine. |