# 05. Mapowanie Domeny na Strukturę Kodu (Hexagonal / Ports & Adapters)

Struktura katalogów w kodzie źródłowym powinna odzwierciedlać granice domenowe:

src/
├── core/                   # Czysta logika domenowa (niezależna od I/O i Linux system calls)
│   ├── query_parser/       # Parser GraphQL + DDL
│   └── schema/             # Obiekty domenowe tabel i schematów
├── infrastructure/         # Porty i Adaptery (niskopoziomowy I/O)
│   ├── storage/            # Zapis/odczyt pliku .tbd, POSIX I/O
│   └── memory/             # Własny alokator pamięci RAM
└── api/                    # Interfejs wejściowy dla aplikacji klienckich