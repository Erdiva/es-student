# es-student
Задания курса "Встраиваемые системы" от ant-lab, осень 2026

![](https://github.com/Erdiva/es-student/actions/workflows/check-1-1-1.yml/badge.svg)
![](https://github.com/Erdiva/es-student/actions/workflows/check-1-1-2.yml/badge.svg)
![](https://github.com/Erdiva/es-student/actions/workflows/check-1-1-3.yml/badge.svg)
![](https://github.com/Erdiva/es-student/actions/workflows/check-1-1-4.yml/badge.svg)
![](https://github.com/Erdiva/es-student/actions/workflows/check-1-1-5.yml/badge.svg)


## Подготовленные задания 1.2–3.3

Локально подготовлены 49 заданий. Порядок прошивки, соединения и сбора результатов описан в [BOARD_GUIDE.txt](BOARD_GUIDE.txt). Полный перечень требований — в [assignments.json](assignments.json).

## Новые задания модуля 4

Подготовлены задания 4.1.1–4.1.5 (`411-i2c-spi`) и 4.2.1–4.2.4 (`421-bme`), драйвер BME280 и официальные модельные тесты. Подключение платы, сборка и снятие логов: [MODULE4_GUIDE.txt](MODULE4_GUIDE.txt).

[![Модуль 4 — сборка и тесты драйвера](https://github.com/Erdiva/es-student/actions/workflows/module-4-validation.yml/badge.svg)](https://github.com/Erdiva/es-student/actions/workflows/module-4-validation.yml)

Сборка и 12 тестов драйвера проверяются автоматически. Для отправки результатов каждого задания доступны отдельные ручные workflows; перед их запуском необходимо получить и добавить логи с платы. Аппаратные измерения для модуля 4 ещё не выполнены.

Использованы фрагменты и скрипты официального учебника ant-lab (MIT, см. LICENSE-course.txt). Инструкции модуля 5 в текущей версии учебника пока отсутствуют.


## Дисплей: задания 4.3.1–4.3.4

Добавлен проект `431-display`, драйверы ILI9341, геометрии и текста, расширенный USB-протокол и проверки. Подключение, сборка, запись и повторение опытов: [DISPLAY_GUIDE.txt](DISPLAY_GUIDE.txt).

[![Дисплей — сборка и тесты](https://github.com/Erdiva/es-student/actions/workflows/display-validation.yml/badge.svg)](https://github.com/Erdiva/es-student/actions/workflows/display-validation.yml)
