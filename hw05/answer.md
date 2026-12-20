# Свои тесты hw05

Вариант XOR-DE9A-6 (7748).

## 01. CLONE поверх существующего draft и APPEND

Беру B = 4, C = 10. Первая транзакция: `PUT base ABC`, `PUT draft OLD`. Получается 3 + 3 = 6 байт, статус OK.

Во второй:

1. `CLONE base draft` заменяет OLD на ABC, старый блок OLD освобождается.
2. `PUT src DEFG`, `PUT full ABCD`.
3. `APPEND draft src` даёт ABCDEFG. Делим заново от первого байта: ABCD и EFG. В draft короткий ABC больше не отдельный блок, а ABCD совпадает с блоком файла full.
4. `DROP src` освобождает DEFG.

Перед COMMIT остаются ABC, ABCD и EFG, всего 3 + 4 + 3 = 10. Поэтому ожидал `TX 2 OK`. Без пересборки блоков было бы 3 + 4 + 4 = 11 и FULL. Фактический вывод:

```text
TX 1 OK
TX 2 OK
ARCHIVE 3 3 10
base ABC
draft ABCDEFG
full ABCD
```

## 02 и 03. Один CLONE, разные источники

В обоих случаях B = 3, C = 10. Первая транзакция одинаковая: `PUT alpha AAABBB`, `PUT beta AAACCC`. Получаются блоки AAA, BBB и CCC, всего 3 + 3 + 3 = 9, поэтому TX 1 OK.

Дальше в обоих файлах идёт `CLONE ... snapshot`, а затем `PUT alpha DDD`.

В `02.in` клонирую alpha, так что snapshot получает AAA и BBB. После замены alpha на DDD блок BBB всё ещё держит snapshot. Перед последним COMMIT достижимы AAA, BBB, CCC и DDD: 4·3 = 12 больше 10, значит FULL и откат. Вывод:

```text
TX 1 OK
TX 2 FULL
ARCHIVE 2 3 9
alpha AAABBB
beta AAACCC
```

В `03.in` клонирую beta, snapshot получает AAA и CCC. Блок BBB был только в перезаписываемой alpha и после `PUT alpha DDD` освобождается. Перед COMMIT остаются AAA, CCC и DDD: 3·3 = 9, значит OK. Вывод:

```text
TX 1 OK
TX 2 OK
ARCHIVE 3 3 9
alpha DDD
beta AAACCC
snapshot AAACCC
```

Из за этого и разный статус: в первом запуске снимок держит лишний BBB и получаеться 12 байт, а во втором лишнего блока нет и выходит 9.
