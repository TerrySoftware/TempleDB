# 04. Zdarzenia Domenowe (Domain Events)

Lista zdarzeń emitowanych wewnątrz systemu TempleDB:

* `QueryReceived` – Otrzymano surowy ciąg znaków z zapytaniem GraphQL.
* `ASTGenerated` – Parser pomyślnie utworzył drzewo zapytania.
* `SchemaModified` – Wykonano zapytanie DDL, zmieniono strukturę tabeli.
* `PageFlushed` – Zapisano zmienioną stronę z pamięci RAM do pliku `.tbd`.
* `StorageCorruptedDetected` – Wykryto niespójność nagłówka lub sumy kontrolnej w pliku `.tbd`.