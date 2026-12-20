<div align="center">

# TEexp

### Terminal Editor Express

**Лёгкий консольный текстовый редактор для Android и Linux**

![Version](https://img.shields.io/badge/version-1.0.0-blue?style=for-the-badge)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus)
![Android](https://img.shields.io/badge/Android-Termux-3DDC84?style=for-the-badge&logo=android&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-FCC624?style=for-the-badge&logo=linux&logoColor=black)

### 🌐 Language / Язык

[🇷🇺 Русский](#russian) | [🇬🇧 English](#english)

</div>

---

<a id="russian"></a>

# 🇷🇺 Русский

## О проекте

TEexp (Terminal Editor Express) — консольный текстовый редактор,
написанный на C++17 с использованием библиотеки ncurses.

Редактор ориентирован на работу в Termux и Linux.
Интерфейс вдохновлён классическими консольными редакторами
и FAR Manager.

TEexp не требует графической оболочки, root-прав или
подключения к интернету во время работы.

## Возможности

- 🔹 Консольный интерфейс
- 🔹 Встроенный файловый менеджер
- 🔹 Поддержка русского языка и UTF-8
- 🔹 Нумерация строк
- 🔹 Создание и редактирование файлов
- 🔹 Поиск по тексту
- 🔹 Переход к определённой строке
- 🔹 Отмена и повтор действий
- 🔹 Горизонтальная и вертикальная прокрутка
- 🔹 Поддержка скрытых файлов
- 🔹 Предупреждение о несохранённых изменениях
- 🔹 Поддержка LF и CRLF
- 🔹 Адаптация под размер терминала
- 🔹 Управление с телефона

## Предварительный вид

```text
 TEexp | main.cpp *
────────────────────────────────────────────
 1  #include <iostream>
 2
 3  int main() {
 4      std::cout << "Hello, World!";
 5      return 0;
 6  }
 7  █
 ~
 ~
 ~
────────────────────────────────────────────
 Ln 7/7  Col 1  UTF-8  LF
 ^S Save   ^O Open   ^F Find   ^Q Exit
```

## Установка на Android (Termux)

### 1. Обновление пакетов

```bash
pkg update -y
```

### 2. Установка зависимостей

```bash
pkg install git clang make ncurses -y
```

### 3. Скачивание исходного кода

```bash
git clone https://github.com/AllTogetherLinux/TEexp.git
```

### 4. Компиляция и установка

```bash
cd TEexp
make
make install PREFIX="$PREFIX"
```

### 5. Запуск

```bash
teexp
```

## Быстрая установка в Termux

```bash
pkg update -y && pkg install git clang make ncurses -y && git clone https://github.com/AllTogetherLinux/TEexp.git && cd TEexp && make && make install PREFIX="$PREFIX"
```

## Установка на Linux (Debian / Ubuntu)

```bash
sudo apt update
sudo apt install git clang make libncurses-dev
git clone https://github.com/AllTogetherLinux/TEexp.git
cd TEexp
make
sudo make install
```

## Использование

Запустить редактор:

```bash
teexp
```

Открыть файл:

```bash
teexp main.cpp
```

Создать текстовый файл:

```bash
teexp notes.txt
```

Открыть файловый менеджер:

```bash
teexp .
```

Открыть папку загрузок телефона:

```bash
teexp ~/storage/downloads
```

Проверить версию:

```bash
teexp --version
```

Получить справку:

```bash
teexp --help
```

## Управление

| Комбинация | Действие |
|:-----------|:---------|
| `Ctrl + S` | Сохранить |
| `Ctrl + T` | Сохранить как |
| `Ctrl + O` | Файловый менеджер |
| `Ctrl + N` | Новый файл |
| `Ctrl + F` | Найти текст |
| `Ctrl + R` | Следующее совпадение |
| `Ctrl + G` | Перейти к строке |
| `Ctrl + Z` | Отменить действие |
| `Ctrl + Y` | Повторить действие |
| `Ctrl + K` | Удалить строку |
| `Ctrl + A` | Начало строки |
| `Ctrl + E` | Конец строки |
| `Ctrl + P` | Страница вверх |
| `Ctrl + D` | Страница вниз |
| `Ctrl + L` | Перерисовать экран |
| `Ctrl + W` | Справка |
| `Ctrl + Q` | Выход |
| `Esc` | Отмена |

## Функциональные клавиши

| Клавиша | Действие |
|:--------|:---------|
| F1 | Справка |
| F2 | Сохранение |
| F3 | Следующее совпадение |
| F4 | Файловый менеджер |
| F10 | Выход |

## Файловый менеджер

| Клавиша | Действие |
|:--------|:---------|
| Enter | Открыть файл или директорию |
| Backspace | Родительская директория |
| ↑ | Перемещение вверх |
| ↓ | Перемещение вниз |
| ← | Назад |
| → | Открыть |
| . | Показать скрытые файлы |
| / | Ввести путь |
| Esc | Вернуться в редактор |

## Управление на телефоне

В Termux кнопка уменьшения громкости работает как Ctrl.

| Комбинация | Действие |
|:-----------|:---------|
| Громкость вниз + S | Сохранить |
| Громкость вниз + O | Открыть файл |
| Громкость вниз + F | Поиск |
| Громкость вниз + Z | Отменить |
| Громкость вниз + Q | Выход |

Для доступа к внутренней памяти Android выполните:

```bash
termux-setup-storage
```

## Обновление

В директории исходного кода:

```bash
git pull
make clean
make
make install PREFIX="$PREFIX"
```

## Удаление

В директории исходного кода:

```bash
make uninstall PREFIX="$PREFIX"
```

## Техническая информация

| Параметр | Значение |
|:---------|:---------|
| Название | TEexp |
| Версия | 1.0.0 |
| Язык программирования | C++17 |
| Интерфейс | TUI |
| Библиотека | ncursesw |
| Система сборки | GNU Make |
| Кодировка | UTF-8 |
| История изменений | 5000 операций |
| Root-права | Не требуются |
| Графическая оболочка | Не требуется |

## Планы развития

- [x] Консольный интерфейс
- [x] Файловый менеджер
- [x] Поддержка UTF-8
- [x] Нумерация строк
- [x] Поиск по тексту
- [x] Отмена и повтор действий
- [ ] Подсветка синтаксиса
- [ ] Выделение текста
- [ ] Интеграция с буфером обмена
- [ ] Вкладки
- [ ] Автосохранение
- [ ] Настраиваемые темы
- [ ] Русский интерфейс редактора
- [ ] Встроенный терминал
- [ ] Интеграция с Git
- [ ] Оптимизация больших файлов

## Статус проекта

Проект находится в стадии разработки.
Возможны ошибки и изменения функциональности.

---

<a id="english"></a>

# 🇬🇧 English

<div align="center">

# TEexp

**Terminal Editor Express**

A lightweight, terminal-based text editor built for Android and Linux.

![Version](https://img.shields.io/badge/version-1.0.0-blue?style=for-the-badge)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus)
![Platform](https://img.shields.io/badge/platform-Termux-green?style=for-the-badge&logo=android)
![Linux](https://img.shields.io/badge/Linux-compatible-FCC624?style=for-the-badge&logo=linux&logoColor=black)
![Status](https://img.shields.io/badge/status-development-orange?style=for-the-badge)

**Simple. Lightweight. Native.**

[Features](#features) •
[Installation](#installation) •
[Usage](#usage) •
[Shortcuts](#keyboard-shortcuts) •
[Roadmap](#roadmap)

</div>

---

## Overview

TEexp is a terminal-based text editor written in C++17,
designed for mobile development environments and Unix-like systems.

Inspired by classic console editors, TEexp provides a familiar
interface with integrated file navigation and keyboard-driven
editing.

No graphical environment required.

## Preview

```text
 TEexp | main.cpp *
────────────────────────────────────────────
 1  #include <iostream>
 2
 3  int main() {
 4      std::cout << "Hello, World!";
 5      return 0;
 6  }
 7  █
 ~
 ~
 ~
────────────────────────────────────────────
 Ln 7/7  Col 1  UTF-8  LF
 ^S Save   ^O Open   ^F Find   ^Q Exit
```

## Features

- Lightweight terminal interface
- Integrated file browser
- UTF-8 support
- Line numbering
- Undo and redo history
- Text search
- Go to line
- Horizontal and vertical scrolling
- Dynamic terminal resizing
- Hidden file navigation
- Unsaved changes protection
- Temporary-file-based saving
- LF and CRLF support
- Mobile-friendly keyboard shortcuts

## Installation

### Android (Termux)

```bash
pkg update
pkg install git clang make ncurses -y
git clone https://github.com/AllTogetherLinux/TEexp.git
cd TEexp
make
make install PREFIX="$PREFIX"
```

### Linux (Debian / Ubuntu)

```bash
sudo apt update
sudo apt install git clang make libncurses-dev
git clone https://github.com/AllTogetherLinux/TEexp.git
cd TEexp
make
sudo make install
```

## Usage

Start the editor:

```bash
teexp
```

Open an existing file:

```bash
teexp main.cpp
```

Create a new file:

```bash
teexp notes.txt
```

Open the file browser:

```bash
teexp .
```

Display version information:

```bash
teexp --version
```

## Keyboard Shortcuts

| Shortcut | Action |
|:---------|:-------|
| `Ctrl + S` | Save |
| `Ctrl + T` | Save as |
| `Ctrl + O` | File browser |
| `Ctrl + N` | New file |
| `Ctrl + F` | Find |
| `Ctrl + R` | Find next |
| `Ctrl + G` | Go to line |
| `Ctrl + Z` | Undo |
| `Ctrl + Y` | Redo |
| `Ctrl + K` | Delete line |
| `Ctrl + A` | Beginning of line |
| `Ctrl + E` | End of line |
| `Ctrl + P` | Page up |
| `Ctrl + D` | Page down |
| `Ctrl + L` | Redraw screen |
| `Ctrl + W` | Help |
| `Ctrl + Q` | Exit |

## Function Keys

| Key | Action |
|:----|:-------|
| F1 | Help |
| F2 | Save |
| F3 | Find next |
| F4 | File browser |
| F10 | Exit |

## File Browser

| Key | Action |
|:----|:-------|
| Enter | Open file or directory |
| Backspace | Parent directory |
| Arrow keys | Navigation |
| . | Toggle hidden files |
| / | Enter path |
| Escape | Close browser |

## Termux

On Android, the Volume Down button can be used
as the Ctrl modifier.

For shared storage access:

```bash
termux-setup-storage
```

Open the downloads directory:

```bash
teexp ~/storage/downloads
```

## Building from Source

### Requirements

- C++17 compatible compiler
- GNU Make
- ncursesw

### Build

```bash
make
```

### Debug

```bash
make debug
```

### Clean

```bash
make clean
```

### Uninstall

```bash
make uninstall PREFIX="$PREFIX"
```

## Project Structure

```text
TEexp/
├── main.cpp
├── Makefile
├── README.md
└── .gitignore
```

## Roadmap

- [x] Terminal user interface
- [x] Integrated file browser
- [x] UTF-8 support
- [x] Undo and redo
- [x] Text search
- [x] Line numbering
- [ ] Syntax highlighting
- [ ] Multiple document tabs
- [ ] Text selection
- [ ] Clipboard integration
- [ ] Search and replace
- [ ] Custom color schemes
- [ ] Configuration files
- [ ] Automatic indentation
- [ ] Session recovery
- [ ] Git integration
- [ ] Large file optimizations

## Contributing

Contributions, bug reports and feature suggestions
are welcome.

1. Fork the repository.
2. Create a feature branch.
3. Commit your changes.
4. Push your branch.
5. Open a pull request.

## Development Status

TEexp is currently under active development.
Some features may change between releases.

---

<div align="center">

**TEexp**

Built with C++ for the terminal.

</div>
