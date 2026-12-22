/*
 @licstart  The following is the entire license notice for the JavaScript code in this file.

 The MIT License (MIT)

 Copyright (C) 1997-2020 by Dimitri van Heesch

 Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 and associated documentation files (the "Software"), to deal in the Software without restriction,
 including without limitation the rights to use, copy, modify, merge, publish, distribute,
 sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all copies or
 substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

 @licend  The above is the entire license notice for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "NASFS", "index.html", [
    [ "Why NASFS?", "index.html#why-nasfs", null ],
    [ "Quick start", "index.html#quick-start", null ],
    [ "Documentation", "index.html#documentation", null ],
    [ "Contributing to NASFS", "md_CONTRIBUTING.html", null ],
    [ "NASFS", "md_AGENTS.html", [
      [ "Точка входа", "md_AGENTS.html#точка-входа", null ],
      [ "Источник истины", "md_AGENTS.html#источник-истины", null ],
      [ "Навигация и изменения", "md_AGENTS.html#навигация-и-изменения", null ],
      [ "Безопасность C", "md_AGENTS.html#безопасность-c", null ]
    ] ],
    [ "Анализ C-кода NASFS", "md_ANALYSIS.html", [
      [ "База компиляции и навигация в Codex", "md_ANALYSIS.html#база-компиляции-и-навигация-в-codex", null ],
      [ "Повторяемые прогоны", "md_ANALYSIS.html#повторяемые-прогоны", null ],
      [ "Граф кода Joern", "md_ANALYSIS.html#граф-кода-joern", null ],
      [ "Периодический анализ CodeQL", "md_ANALYSIS.html#периодический-анализ-codeql", null ],
      [ "Версии и происхождение инструментов", "md_ANALYSIS.html#версии-и-происхождение-инструментов", null ],
      [ "Проверки сборки", "md_ANALYSIS.html#проверки-сборки", null ]
    ] ],
    [ "План рефакторинга NASFS", "md_REFACTOR__PLAN.html", [
      [ "Точка продолжения", "md_REFACTOR__PLAN.html#точка-продолжения", null ],
      [ "Критерий производительности", "md_REFACTOR__PLAN.html#критерий-производительности", null ],
      [ "Будущий многопользовательский доступ", "md_REFACTOR__PLAN.html#будущий-многопользовательский-доступ", null ],
      [ "Приёмка", "md_REFACTOR__PLAN.html#приёмка", null ]
    ] ],
    [ "Карта кода NASFS", "md_docs_2ARCHITECTURE.html", null ],
    [ "Открытые замечания NASFS", "md_docs_2AUDIT.html", null ],
    [ "Справка Doxygen и публикация Pages", "md_docs_2DOXYGEN.html", [
      [ "Источники версий", "md_docs_2DOXYGEN.html#источники-версий", null ]
    ] ],
    [ "Сборка, запуск и эксплуатация NASFS", "md_docs_2OPERATIONS.html", [
      [ "Варианты сборки", "md_docs_2OPERATIONS.html#варианты-сборки", null ],
      [ "Серверный конфиг", "md_docs_2OPERATIONS.html#серверный-конфиг", null ],
      [ "Локальная настройка", "md_docs_2OPERATIONS.html#локальная-настройка", [
        [ "Вход по ключу", "md_docs_2OPERATIONS.html#вход-по-ключу", null ]
      ] ],
      [ "Границы доступа", "md_docs_2OPERATIONS.html#границы-доступа", null ],
      [ "Запуск и остановка", "md_docs_2OPERATIONS.html#запуск-и-остановка", null ],
      [ "Ключевой материал и окружение", "md_docs_2OPERATIONS.html#ключевой-материал-и-окружение", [
        [ "Выбор CLI", "md_docs_2OPERATIONS.html#выбор-cli", null ]
      ] ],
      [ "Проверки, CI и измерения", "md_docs_2OPERATIONS.html#проверки-ci-и-измерения", null ],
      [ "Локальные проверки", "md_docs_2OPERATIONS.html#локальные-проверки", null ],
      [ "Где искать причину сбоя", "md_docs_2OPERATIONS.html#где-искать-причину-сбоя", null ]
    ] ],
    [ "Протокол, защищённый канал и вход", "md_docs_2PROTOCOL.html", [
      [ "Фрейминг поверх TCP", "md_docs_2PROTOCOL.html#фрейминг-поверх-tcp", null ],
      [ "Установление соединения", "md_docs_2PROTOCOL.html#установление-соединения", null ],
      [ "Справочник команд", "md_docs_2PROTOCOL.html#справочник-команд", [
        [ "Порядок файловых кадров", "md_docs_2PROTOCOL.html#порядок-файловых-кадров", null ]
      ] ],
      [ "AUTH и состояние сервера", "md_docs_2PROTOCOL.html#auth-и-состояние-сервера", null ]
    ] ],
    [ "Передача и хранение файлов", "md_docs_2TRANSFERS.html", [
      [ "PUT от локального файла до опубликованной версии", "md_docs_2TRANSFERS.html#put-от-локального-файла-до-опубликованной-версии", null ],
      [ "GET до появления локального файла", "md_docs_2TRANSFERS.html#get-до-появления-локального-файла", [
        [ "Локальная публикация GET", "md_docs_2TRANSFERS.html#локальная-публикация-get", null ]
      ] ],
      [ "Пакетные операции в одном соединении", "md_docs_2TRANSFERS.html#пакетные-операции-в-одном-соединении", null ],
      [ "Формат контейнера", "md_docs_2TRANSFERS.html#формат-контейнера", null ],
      [ "Серверная публикация и восстановление", "md_docs_2TRANSFERS.html#серверная-публикация-и-восстановление", [
        [ "Жизненный цикл staging", "md_docs_2TRANSFERS.html#жизненный-цикл-staging", null ]
      ] ],
      [ "Владение и завершение", "md_docs_2TRANSFERS.html#владение-и-завершение", null ]
    ] ],
    [ "Версионные передачи NASFS", "md_docs_2VERSIONED__TRANSFERS.html", [
      [ "PUT", "md_docs_2VERSIONED__TRANSFERS.html#put", null ],
      [ "GET и очистка", "md_docs_2VERSIONED__TRANSFERS.html#get-и-очистка", null ],
      [ "Восстановление ECC", "md_docs_2VERSIONED__TRANSFERS.html#восстановление-ecc", null ],
      [ "Возобновление", "md_docs_2VERSIONED__TRANSFERS.html#возобновление", null ],
      [ "Замер на целевом NAS", "md_docs_2VERSIONED__TRANSFERS.html#замер-на-целевом-nas", null ]
    ] ],
    [ "Data Structures", "annotated.html", [
      [ "Data Structures", "annotated.html", "annotated_dup" ],
      [ "Data Structure Index", "classes.html", null ],
      [ "Data Fields", "functions.html", [
        [ "All", "functions.html", "functions_dup" ],
        [ "Variables", "functions_vars.html", "functions_vars" ],
        [ "Enumerator", "functions_eval.html", null ]
      ] ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ],
      [ "Globals", "globals.html", [
        [ "All", "globals.html", "globals_dup" ],
        [ "Functions", "globals_func.html", "globals_func" ],
        [ "Variables", "globals_vars.html", null ],
        [ "Typedefs", "globals_type.html", null ],
        [ "Enumerations", "globals_enum.html", null ],
        [ "Enumerator", "globals_eval.html", null ],
        [ "Macros", "globals_defs.html", null ]
      ] ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"annotated.html",
"handshake_8c.html#a2d0398406bbdb7fb748aa78a7aecf8e5",
"session_8c.html#a80d849ff64b270f9cdd0789f36250a8c",
"structnasfs__file__service__t.html#a2d85605af48d986e71396155e5f45d04"
];

const SYNCONMSG = 'click to disable panel synchronization';
const SYNCOFFMSG = 'click to enable panel synchronization';
const LISTOFALLMEMBERS = 'List of all members';