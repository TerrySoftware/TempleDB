# 03. Modele Domenowe (Aggregates, Entities, Value Objects)

## Kontekst: Storage Engine

### Agregaty (Aggregates)
* **DatabaseFile (`.tbd`)**: Zarządza spójnością całego pliku bazy. Pilnuje nagłówka pliku i alokacji stron.

### Encje (Entities)
* **Table Schema**: Posiada identyfikator, nazwę, listę pól oraz typów. Jest modyfikowana przez zapytania DDL.

### Obiekty Wartości (Value Objects)
* **PageAddress**: Określa dokładne przesunięcie (offset) i rozmiar danych w pliku `.tbd`. Klasa immutable.
* **GraphQLType**: Reprezentuje typ danych (np. Int, String, Boolean, Custom DDL Type).