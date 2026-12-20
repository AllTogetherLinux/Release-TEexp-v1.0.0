#define _XOPEN_SOURCE_EXTENDED 1

#include <ncurses.h>
#include <algorithm>
#include <cerrno>
#include <climits>
#include <clocale>
#include <codecvt>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <locale>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace fs = std::filesystem;

using std::string;
using std::wstring;
using std::vector;
using std::size_t;

constexpr int TabSize = 4;
constexpr size_t HistoryLimit = 5000;
constexpr int Escape = 27;

enum Color {
    Editor = 1,
    Header,
    Footer,
    Accent,
    Selected,
    Warning,
    Gutter,
    Dialog,
    Directory
};

wstring decode(const string& text) {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    auto result = converter.from_bytes(text);

    if (converter.converted() != text.size())
        throw std::runtime_error("Invalid UTF-8");

    return result;
}

string encode(const wstring& text) {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    auto result = converter.to_bytes(text);

    if (converter.converted() != text.size())
        throw std::runtime_error("Invalid Unicode");

    return result;
}

wstring displayPath(const fs::path& path) {
    try {
        return decode(path.string());
    } catch (...) {
        return L"<invalid filename>";
    }
}

int readKey() {
    wint_t key = 0;
    int result = get_wch(&key);

    if (result == KEY_CODE_YES)
        return -static_cast<int>(key);

    if (result == ERR)
        return -1000000;

    return static_cast<int>(key);
}

bool isEnter(int key) {
    return key == 10 || key == 13 || key == -KEY_ENTER;
}

bool isBackspace(int key) {
    return key == 8 || key == 127 || key == -KEY_BACKSPACE;
}

int charWidth(wchar_t ch, int column) {
    if (ch == L'\t')
        return TabSize - column % TabSize;

    return std::max(0, wcwidth(ch));
}

int textWidth(const wstring& text) {
    int width = 0;

    for (wchar_t ch : text)
        width += charWidth(ch, width);

    return width;
}

void fillRow(int row, int color) {
    if (row < 0 || row >= LINES)
        return;

    attrset(COLOR_PAIR(color));
    mvhline(row, 0, ' ', COLS);
}

void drawText(int row, int column, const wstring& text,
              int color, int limit = INT_MAX, bool bold = false) {
    if (row < 0 || row >= LINES || column < 0 || column >= COLS)
        return;

    int available = std::min(limit, COLS - column);

    if (available <= 0)
        return;

    attrset(COLOR_PAIR(color) | (bold ? A_BOLD : 0));

    int used = 0;
    wstring output;

    for (wchar_t ch : text) {
        if (ch == L'\t') {
            int width = TabSize - used % TabSize;

            if (used + width > available)
                break;

            output.append(width, L' ');
            used += width;
            continue;
        }

        if (iswcntrl(ch))
            ch = L' ';

        int width = wcwidth(ch);

        if (width < 0) {
            ch = L'?';
            width = 1;
        }

        if (used + width > available)
            break;

        output.push_back(ch);
        used += width;
    }

    if (!output.empty())
        mvaddnwstr(row, column, output.c_str(),
                   static_cast<int>(output.size()));
}

class Terminal {
public:
    Terminal() {
        std::setlocale(LC_ALL, "");
        initscr();
        raw();
        noecho();
        nonl();
        keypad(stdscr, TRUE);
        curs_set(1);
        set_escdelay(30);

        if (has_colors()) {
            start_color();

            init_pair(Editor, COLOR_WHITE, COLOR_BLUE);
            init_pair(Header, COLOR_BLACK, COLOR_CYAN);
            init_pair(Footer, COLOR_BLACK, COLOR_CYAN);
            init_pair(Accent, COLOR_YELLOW, COLOR_BLUE);
            init_pair(Selected, COLOR_BLACK, COLOR_CYAN);
            init_pair(Warning, COLOR_WHITE, COLOR_RED);
            init_pair(Gutter, COLOR_CYAN, COLOR_BLUE);
            init_pair(Dialog, COLOR_WHITE, COLOR_BLACK);
            init_pair(Directory, COLOR_YELLOW, COLOR_BLUE);
        }

        bkgd(COLOR_PAIR(Editor));
    }

    ~Terminal() {
        endwin();
    }

    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;
};

struct Change {
    size_t position;
    wstring removed;
    wstring inserted;
    size_t before;
    size_t after;
    size_t oldState;
    size_t newState;
};

class Document {
    vector<Change> undoStack;
    vector<Change> redoStack;

    size_t state = 0;
    size_t savedState = 0;
    size_t nextState = 1;

public:
    wstring text;
    fs::path path;
    vector<size_t> lines{0};

    size_t cursor = 0;

    bool crlf = false;
    bool bom = false;

    bool dirty() const {
        return state != savedState;
    }

    void reindex() {
        lines.clear();
        lines.push_back(0);

        for (size_t i = 0; i < text.size(); ++i) {
            if (text[i] == L'\n')
                lines.push_back(i + 1);
        }

        cursor = std::min(cursor, text.size());
    }

    size_t row() const {
        return static_cast<size_t>(
            std::upper_bound(lines.begin(), lines.end(), cursor)
            - lines.begin() - 1
        );
    }

    size_t lineEnd(size_t line) const {
        return line + 1 < lines.size()
            ? lines[line + 1] - 1
            : text.size();
    }

    int column() const {
        int result = 0;

        for (size_t i = lines[row()]; i < cursor; ++i)
            result += charWidth(text[i], result);

        return result;
    }

    void replace(size_t position, size_t length,
                 const wstring& value, size_t newCursor) {
        if (length == 0 && value.empty())
            return;

        Change change{
            position,
            text.substr(position, length),
            value,
            cursor,
            newCursor,
            state,
            nextState++
        };

        text.replace(position, length, value);
        cursor = newCursor;
        state = change.newState;

        undoStack.push_back(std::move(change));
        redoStack.clear();

        if (undoStack.size() > HistoryLimit)
            undoStack.erase(undoStack.begin());

        reindex();
    }

    void insert(const wstring& value) {
        replace(cursor, 0, value, cursor + value.size());
    }

    void backspace() {
        if (cursor > 0)
            replace(cursor - 1, 1, L"", cursor - 1);
    }

    void removeForward() {
        if (cursor < text.size())
            replace(cursor, 1, L"", cursor);
    }

    void deleteLine() {
        size_t line = row();
        size_t start = lines[line];
        size_t end = lineEnd(line);

        if (end < text.size())
            ++end;
        else if (start > 0)
            --start;

        replace(start, end - start, L"", start);
    }

    void undo() {
        if (undoStack.empty())
            return;

        Change change = std::move(undoStack.back());
        undoStack.pop_back();

        text.replace(change.position,
                     change.inserted.size(),
                     change.removed);

        cursor = change.before;
        state = change.oldState;

        redoStack.push_back(std::move(change));
        reindex();
    }

    void redo() {
        if (redoStack.empty())
            return;

        Change change = std::move(redoStack.back());
        redoStack.pop_back();

        text.replace(change.position,
                     change.removed.size(),
                     change.inserted);

        cursor = change.after;
        state = change.newState;

        undoStack.push_back(std::move(change));
        reindex();
    }

    void vertical(int offset, int targetColumn) {
        long long target =
            static_cast<long long>(row()) + offset;

        target = std::clamp(
            target,
            0LL,
            static_cast<long long>(lines.size() - 1)
        );

        size_t position = lines[target];
        size_t end = lineEnd(target);

        int column = 0;

        while (position < end) {
            int width = charWidth(text[position], column);

            if (column + width > targetColumn)
                break;

            column += width;
            ++position;
        }

        cursor = position;
    }

    void reset(const fs::path& filename = {}) {
        text.clear();
        path = filename;
        cursor = 0;
        state = 0;
        savedState = 0;
        nextState = 1;
        crlf = false;
        bom = false;

        undoStack.clear();
        redoStack.clear();

        reindex();
    }

    void load(const fs::path& filename) {
        fs::path absolute = fs::weakly_canonical(filename);

        if (!fs::exists(absolute)) {
            reset(absolute);
            return;
        }

        if (!fs::is_regular_file(absolute))
            throw std::runtime_error("Not a regular file");

        std::ifstream stream(absolute, std::ios::binary);

        if (!stream)
            throw std::runtime_error("Cannot open file");

        string bytes{
            std::istreambuf_iterator<char>(stream),
            std::istreambuf_iterator<char>()
        };

        if (stream.bad())
            throw std::runtime_error("Read error");

        if (bytes.find('\0') != string::npos)
            throw std::runtime_error("Binary file");

        bool hasBom = bytes.compare(0, 3, "\xEF\xBB\xBF") == 0;

        if (hasBom)
            bytes.erase(0, 3);

        bool windows = bytes.find("\r\n") != string::npos;

        wstring source = decode(bytes);
        wstring normalized;

        normalized.reserve(source.size());

        for (size_t i = 0; i < source.size(); ++i) {
            if (source[i] == L'\r' &&
                i + 1 < source.size() &&
                source[i + 1] == L'\n')
                continue;

            normalized.push_back(source[i]);
        }

        reset(absolute);

        text = std::move(normalized);
        crlf = windows;
        bom = hasBom;

        reindex();
    }

    void save(const fs::path& filename) {
        fs::path target = fs::weakly_canonical(filename);

        wstring output;

        for (wchar_t ch : text) {
            if (crlf && ch == L'\n')
                output.push_back(L'\r');

            output.push_back(ch);
        }

        string bytes = encode(output);

        if (bom)
            bytes.insert(0, "\xEF\xBB\xBF");

        string pattern =
            (target.parent_path() / ".teexp-XXXXXX").string();

        vector<char> temporary(pattern.begin(), pattern.end());
        temporary.push_back('\0');

        int fd = mkstemp(temporary.data());

        if (fd < 0)
            throw std::runtime_error(std::strerror(errno));

        try {
            struct stat info{};

            if (::stat(target.c_str(), &info) == 0) {
                if (!S_ISREG(info.st_mode))
                    throw std::runtime_error("Not a regular file");

                if (fchmod(fd, info.st_mode & 0777) < 0)
                    throw std::runtime_error(std::strerror(errno));
            }

            size_t written = 0;

            while (written < bytes.size()) {
                ssize_t count = ::write(
                    fd,
                    bytes.data() + written,
                    bytes.size() - written
                );

                if (count < 0 && errno == EINTR)
                    continue;

                if (count <= 0)
                    throw std::runtime_error("Write error");

                written += static_cast<size_t>(count);
            }

            if (fsync(fd) < 0)
                throw std::runtime_error(std::strerror(errno));

            int result = ::close(fd);
            fd = -1;

            if (result < 0)
                throw std::runtime_error("Close error");

            if (::rename(temporary.data(), target.c_str()) < 0)
                throw std::runtime_error(std::strerror(errno));

        } catch (...) {
            if (fd >= 0)
                ::close(fd);

            ::unlink(temporary.data());
            throw;
        }

        path = target;
        savedState = state;
    }
};

struct FileEntry {
    fs::path path;
    bool directory;
};

class Application {
    Document document;

    size_t top = 0;
    int left = 0;
    int preferredColumn = -1;

    bool running = true;
    bool errorMessage = false;

    wstring message;
    wstring searchQuery;

    int gutterWidth() const {
        int width = static_cast<int>(
            std::to_string(document.lines.size()).size()
        ) + 2;

        return std::min(width, std::max(0, COLS / 4));
    }

    int editorHeight() const {
        return std::max(1, LINES - 3);
    }

    int editorWidth() const {
        return std::max(1, COLS - gutterWidth());
    }

    void notify(const wstring& text, bool error = false) {
        message = text;
        errorMessage = error;
    }

    void resetView() {
        top = 0;
        left = 0;
        preferredColumn = -1;
    }

    void adjustView() {
        size_t row = document.row();
        int column = document.column();

        if (row < top)
            top = row;

        if (row >= top + editorHeight())
            top = row - editorHeight() + 1;

        if (column < left)
            left = column;

        if (column >= left + editorWidth())
            left = column - editorWidth() + 1;
    }

    void drawLine(int screenRow, size_t line) {
        int gutter = gutterWidth();

        fillRow(screenRow, Editor);

        if (line >= document.lines.size()) {
            drawText(screenRow, 0, L"~", Gutter);
            return;
        }

        wstring number = std::to_wstring(line + 1);

        drawText(
            screenRow,
            std::max(0, gutter - 1 - static_cast<int>(number.size())),
            number,
            line == document.row() ? Accent : Gutter,
            gutter,
            line == document.row()
        );

        int column = 0;
        wstring visible;

        size_t start = document.lines[line];
        size_t end = document.lineEnd(line);

        for (size_t i = start; i < end; ++i) {
            wchar_t ch = document.text[i];
            int width = charWidth(ch, column);

            if (column >= left + editorWidth())
                break;

            if (ch == L'\t') {
                for (int j = 0; j < width; ++j) {
                    if (column + j >= left &&
                        column + j < left + editorWidth())
                        visible.push_back(L' ');
                }
            } else if (column >= left) {
                if (iswcntrl(ch))
                    visible.push_back(L' ');
                else
                    visible.push_back(ch);
            } else if (column + width > left) {
                visible.append(column + width - left, L' ');
            }

            column += width;
        }

        drawText(screenRow, gutter, visible, Editor, editorWidth());
    }

    void render() {
        erase();

        if (LINES < 5 || COLS < 15) {
            drawText(0, 0, L"Resize terminal", Warning);
            refresh();
            return;
        }

        adjustView();

        fillRow(0, Header);

        wstring filename = document.path.empty()
            ? L"Untitled"
            : displayPath(document.path.filename());

        wstring title = L" TEexp | " + filename;

        if (document.dirty())
            title += L" *";

        drawText(0, 0, title, Header, COLS, true);

        for (int row = 0; row < editorHeight(); ++row)
            drawLine(row + 1, top + row);

        fillRow(LINES - 2, Header);

        wstring status =
            L" Ln " + std::to_wstring(document.row() + 1) +
            L"/" + std::to_wstring(document.lines.size()) +
            L"  Col " + std::to_wstring(document.column() + 1) +
            L"  UTF-8  " +
            (document.crlf ? L"CRLF" : L"LF");

        if (COLS >= 55)
            status += L"  " +
                std::to_wstring(document.text.size()) + L" chars";

        drawText(LINES - 2, 0, status, Header);

        if (!message.empty()) {
            int color = errorMessage ? Warning : Footer;
            fillRow(LINES - 1, color);
            drawText(LINES - 1, 0, L" " + message, color);
        } else {
            fillRow(LINES - 1, Footer);

            wstring shortcuts = COLS >= 70
                ? L" ^S Save  ^O Open  ^F Find  ^G Go  ^Z Undo  ^W Help  ^Q Exit"
                : L" ^S Save ^O Open ^F Find ^Q Exit";

            drawText(LINES - 1, 0, shortcuts, Footer, COLS, true);
        }

        int cursorY =
            static_cast<int>(document.row() - top) + 1;

        int cursorX =
            gutterWidth() + document.column() - left;

        move(
            std::clamp(cursorY, 0, LINES - 1),
            std::clamp(cursorX, 0, COLS - 1)
        );

        curs_set(1);
        refresh();
    }

    std::optional<wstring> prompt(
        const wstring& label,
        wstring value = L""
    ) {
        size_t position = value.size();

        while (true) {
            render();

            if (COLS < 5 || LINES < 2) {
                int key = readKey();

                if (key == Escape || key == 3)
                    return std::nullopt;

                continue;
            }

            fillRow(LINES - 1, Dialog);

            int labelWidth = std::min(textWidth(label), COLS / 2);

            drawText(LINES - 1, 0, label, Dialog, labelWidth, true);

            int available = COLS - labelWidth - 1;
            size_t start = 0;
            int cursorColumn = textWidth(value.substr(0, position));

            while (cursorColumn >= available && start < position) {
                ++start;
                cursorColumn = textWidth(
                    value.substr(start, position - start)
                );
            }

            drawText(
                LINES - 1,
                labelWidth,
                value.substr(start),
                Dialog,
                available
            );

            move(
                LINES - 1,
                std::min(COLS - 1, labelWidth + cursorColumn)
            );

            refresh();

            int key = readKey();

            if (key == Escape || key == 3)
                return std::nullopt;

            if (isEnter(key))
                return value;

            if (isBackspace(key)) {
                if (position > 0)
                    value.erase(--position, 1);
            } else if (key == -KEY_DC) {
                if (position < value.size())
                    value.erase(position, 1);
            } else if (key == -KEY_LEFT) {
                if (position > 0)
                    --position;
            } else if (key == -KEY_RIGHT) {
                if (position < value.size())
                    ++position;
            } else if (key == -KEY_HOME || key == 1) {
                position = 0;
            } else if (key == -KEY_END || key == 5) {
                position = value.size();
            } else if (key == 21) {
                value.clear();
                position = 0;
            } else if (key >= 32 && iswprint(key)) {
                value.insert(position++, 1, static_cast<wchar_t>(key));
            }
        }
    }

    int confirm(const wstring& question) {
        while (true) {
            render();
            fillRow(LINES - 1, Warning);

            drawText(
                LINES - 1,
                0,
                question + L" [Y/N/Esc]",
                Warning,
                COLS,
                true
            );

            curs_set(0);
            refresh();

            int key = readKey();

            if (key == L'y' || key == L'Y')
                return 1;

            if (key == L'n' || key == L'N')
                return 0;

            if (key == Escape || key == 3)
                return -1;
        }
    }

    bool save(bool saveAs = false) {
        try {
            fs::path filename = document.path;

            if (filename.empty() || saveAs) {
                auto input = prompt(
                    L"Save as: ",
                    filename.empty() ? L"" : displayPath(filename)
                );

                if (!input || input->empty())
                    return false;

                filename = fs::weakly_canonical(
                    fs::path(encode(*input))
                );

                if (fs::exists(filename) &&
                    filename != document.path &&
                    confirm(L"Overwrite?") != 1)
                    return false;
            }

            document.save(filename);
            notify(L"Saved: " + displayPath(filename.filename()));

            return true;
        } catch (const std::exception& error) {
            notify(L"Save error: " + decode(error.what()), true);
            return false;
        }
    }

    bool canClose() {
        if (!document.dirty())
            return true;

        int result = confirm(L"Save changes?");

        if (result < 0)
            return false;

        if (result == 1)
            return save();

        return true;
    }

    void openFile(const fs::path& filename) {
        try {
            document.load(filename);
            resetView();

            notify(
                fs::exists(filename)
                    ? L"Opened: " + displayPath(filename.filename())
                    : L"New file"
            );
        } catch (const std::exception& error) {
            notify(L"Open error: " + decode(error.what()), true);
        }
    }

    std::optional<fs::path> browser(fs::path directory) {
        vector<FileEntry> entries;

        size_t selected = 0;
        size_t offset = 0;

        bool reload = true;
        bool hidden = false;

        while (true) {
            if (reload) {
                entries.clear();

                if (directory.has_parent_path() &&
                    directory.parent_path() != directory)
                    entries.push_back({directory.parent_path(), true});

                size_t first = entries.size();
                std::error_code error;

                fs::directory_iterator iterator(
                    directory,
                    fs::directory_options::skip_permission_denied,
                    error
                );

                fs::directory_iterator end;

                while (!error && iterator != end) {
                    const auto& item = *iterator;

                    string name = item.path().filename().string();

                    if (hidden || name.empty() || name.front() != '.') {
                        std::error_code status;

                        bool isDirectory = item.is_directory(status);

                        if (!status &&
                            (isDirectory || item.is_regular_file(status)))
                            entries.push_back({
                                item.path(), isDirectory
                            });
                    }

                    iterator.increment(error);
                }

                std::sort(
                    entries.begin() + first,
                    entries.end(),
                    [](const FileEntry& a, const FileEntry& b) {
                        if (a.directory != b.directory)
                            return a.directory > b.directory;

                        return a.path.filename() < b.path.filename();
                    }
                );

                selected = 0;
                offset = 0;
                reload = false;
            }

            erase();
            curs_set(0);

            int height = std::max(1, LINES - 2);

            if (selected < offset)
                offset = selected;

            if (selected >= offset + height)
                offset = selected - height + 1;

            fillRow(0, Header);

            drawText(
                0, 0,
                L" TEexp | " + displayPath(directory),
                Header, COLS, true
            );

            for (int i = 0; i < height; ++i) {
                size_t index = offset + i;

                if (index >= entries.size())
                    break;

                const auto& item = entries[index];

                int color = index == selected
                    ? Selected
                    : item.directory ? Directory : Editor;

                fillRow(i + 1, color);

                wstring name =
                    item.path == directory.parent_path()
                    ? L".."
                    : displayPath(item.path.filename());

                wstring label = item.directory
                    ? L"  [" + name + L"]"
                    : L"   " + name;

                drawText(i + 1, 0, label, color, COLS, item.directory);
            }

            fillRow(LINES - 1, Footer);

            drawText(
                LINES - 1, 0,
                L" Enter Open  . Hidden  / Path  Esc Back",
                Footer
            );

            refresh();

            int key = readKey();

            if (key == Escape || key == 3 || key == 17)
                return std::nullopt;

            if (key == -KEY_UP || key == L'k') {
                if (selected > 0)
                    --selected;
            } else if (key == -KEY_DOWN || key == L'j') {
                if (selected + 1 < entries.size())
                    ++selected;
            } else if (key == -KEY_PPAGE) {
                selected = selected > static_cast<size_t>(height)
                    ? selected - height : 0;
            } else if (key == -KEY_NPAGE) {
                if (!entries.empty())
                    selected = std::min(
                        entries.size() - 1,
                        selected + static_cast<size_t>(height)
                    );
            } else if (key == -KEY_HOME) {
                selected = 0;
            } else if (key == -KEY_END) {
                if (!entries.empty())
                    selected = entries.size() - 1;
            } else if (key == L'.') {
                hidden = !hidden;
                reload = true;
            } else if (isBackspace(key) || key == -KEY_LEFT) {
                if (directory.has_parent_path()) {
                    directory = directory.parent_path();
                    reload = true;
                }
            } else if (key == L'/') {
                auto path = prompt(
                    L"Open: ",
                    displayPath(directory) + L"/"
                );

                if (path && !path->empty()) {
                    fs::path target(encode(*path));

                    if (target.is_relative())
                        target = directory / target;

                    std::error_code error;

                    if (fs::is_directory(target, error)) {
                        directory = target;
                        reload = true;
                    } else {
                        return target;
                    }
                }
            } else if ((isEnter(key) || key == -KEY_RIGHT) &&
                       !entries.empty()) {
                auto item = entries[selected];

                if (item.directory) {
                    directory = item.path;
                    reload = true;
                } else {
                    return item.path;
                }
            }
        }
    }

    void openBrowser() {
        fs::path directory = document.path.empty()
            ? fs::current_path()
            : document.path.parent_path();

        auto filename = browser(directory);

        if (filename && canClose())
            openFile(*filename);
    }

    void find(bool repeat = false) {
        if (!repeat || searchQuery.empty()) {
            auto query = prompt(L"Find: ", searchQuery);

            if (!query || query->empty())
                return;

            searchQuery = *query;
        }

        size_t start = document.cursor;

        if (repeat && start < document.text.size())
            ++start;

        size_t position = document.text.find(searchQuery, start);

        if (position == wstring::npos)
            position = document.text.find(searchQuery);

        if (position == wstring::npos) {
            notify(L"Text not found", true);
            return;
        }

        document.cursor = position;
        preferredColumn = -1;
        notify(L"Found: " + searchQuery);
    }

    void goToLine() {
        auto input = prompt(L"Line: ");

        if (!input || input->empty())
            return;

        try {
            string number = encode(*input);

            if (!std::all_of(
                    number.begin(),
                    number.end(),
                    [](unsigned char ch) {
                        return ch >= '0' && ch <= '9';
                    }))
                throw std::invalid_argument("line");

            size_t line = std::stoull(number);

            line = std::clamp(
                line,
                static_cast<size_t>(1),
                document.lines.size()
            );

            document.cursor = document.lines[line - 1];
            preferredColumn = -1;
        } catch (...) {
            notify(L"Invalid line number", true);
        }
    }

    void help() {
        const vector<wstring> items{
            L"TEexp 1.0.0",
            L"",
            L"Ctrl+S   F2    Save",
            L"Ctrl+T         Save as",
            L"Ctrl+O   F4    File manager",
            L"Ctrl+N         New file",
            L"Ctrl+F         Find",
            L"Ctrl+R   F3    Find next",
            L"Ctrl+G         Go to line",
            L"Ctrl+Z         Undo",
            L"Ctrl+Y         Redo",
            L"Ctrl+K         Delete line",
            L"Ctrl+A         Start of line",
            L"Ctrl+E         End of line",
            L"Ctrl+P         Page up",
            L"Ctrl+D         Page down",
            L"Ctrl+W   F1    Help",
            L"Ctrl+Q   F10   Exit",
            L"",
            L"Esc            Cancel",
            L"Ctrl+U         Clear input",
            L"",
            L"Termux: Volume Down = Ctrl"
        };

        int offset = 0;

        while (true) {
            erase();
            curs_set(0);

            fillRow(0, Header);
            drawText(0, 0, L" TEexp | Help", Header, COLS, true);

            int height = std::max(1, LINES - 2);

            for (int i = 0; i < height; ++i) {
                int index = i + offset;

                if (index >= static_cast<int>(items.size()))
                    break;

                drawText(
                    i + 1, 1, items[index],
                    index == 0 ? Accent : Editor,
                    COLS - 1,
                    index == 0
                );
            }

            fillRow(LINES - 1, Footer);
            drawText(LINES - 1, 0, L" Arrows Scroll | Esc Close", Footer);

            refresh();

            int key = readKey();

            if (key == -KEY_DOWN) {
                offset = std::min(
                    offset + 1,
                    std::max(0, static_cast<int>(items.size()) - height)
                );
            } else if (key == -KEY_UP) {
                offset = std::max(0, offset - 1);
            } else if (key != -KEY_RESIZE) {
                break;
            }
        }
    }

    void verticalMove(int count) {
        if (preferredColumn < 0)
            preferredColumn = document.column();

        document.vertical(count, preferredColumn);
    }

    void handle(int key) {
        message.clear();
        errorMessage = false;

        if (key == -KEY_UP) {
            verticalMove(-1);
            return;
        }

        if (key == -KEY_DOWN) {
            verticalMove(1);
            return;
        }

        if (key == -KEY_PPAGE || key == 16) {
            verticalMove(-editorHeight());
            return;
        }

        if (key == -KEY_NPAGE || key == 4) {
            verticalMove(editorHeight());
            return;
        }

        preferredColumn = -1;

        if (key == 17 || key == -KEY_F(10)) {
            if (canClose())
                running = false;
        } else if (key == 19 || key == -KEY_F(2)) {
            save();
        } else if (key == 20) {
            save(true);
        } else if (key == 15 || key == -KEY_F(4)) {
            openBrowser();
        } else if (key == 14) {
            if (canClose()) {
                document.reset();
                resetView();
                notify(L"New file");
            }
        } else if (key == 6) {
            find();
        } else if (key == 18 || key == -KEY_F(3)) {
            find(true);
        } else if (key == 7) {
            goToLine();
        } else if (key == 26) {
            document.undo();
        } else if (key == 25) {
            document.redo();
        } else if (key == 11) {
            document.deleteLine();
        } else if (key == 23 || key == -KEY_F(1)) {
            help();
        } else if (key == -KEY_LEFT) {
            if (document.cursor > 0)
                --document.cursor;
        } else if (key == -KEY_RIGHT) {
            if (document.cursor < document.text.size())
                ++document.cursor;
        } else if (key == -KEY_HOME || key == 1) {
            document.cursor = document.lines[document.row()];
        } else if (key == -KEY_END || key == 5) {
            document.cursor = document.lineEnd(document.row());
        } else if (isBackspace(key)) {
            document.backspace();
        } else if (key == -KEY_DC) {
            document.removeForward();
        } else if (isEnter(key)) {
            document.insert(L"\n");
        } else if (key == 9) {
            document.insert(L"\t");
        } else if (key == 12 || key == -KEY_RESIZE) {
            clearok(stdscr, TRUE);
        } else if (key >= 32 && key != 127 && iswprint(key)) {
            document.insert(wstring(1, static_cast<wchar_t>(key)));
        }
    }

public:
    int run(const fs::path& initial) {
        if (!initial.empty()) {
            std::error_code error;

            if (fs::is_directory(initial, error)) {
                auto file = browser(fs::absolute(initial));

                if (file)
                    openFile(*file);
            } else {
                openFile(initial);
            }
        }

        while (running) {
            render();

            int key = readKey();

            if (key == -1000000)
                continue;

            try {
                handle(key);
            } catch (const std::exception& error) {
                try {
                    notify(decode(error.what()), true);
                } catch (...) {
                    notify(L"Operation failed", true);
                }
            }
        }

        return 0;
    }
};

int main(int argc, char** argv) {
    if (argc > 1) {
        string argument = argv[1];

        if (argument == "--version" || argument == "-v") {
            std::printf("TEexp 1.0.0\n");
            return 0;
        }

        if (argument == "--help" || argument == "-h") {
            std::printf(
                "TEexp - Terminal Editor Express\n\n"
                "Usage: TEexp [file|directory]\n\n"
                "  -h, --help       Show help\n"
                "  -v, --version    Show version\n"
            );

            return 0;
        }
    }

    try {
        Terminal terminal;
        Application application;

        return application.run(
            argc > 1 ? fs::path(argv[1]) : fs::path()
        );
    } catch (const std::exception& error) {
        std::fprintf(stderr, "TEexp: %s\n", error.what());
        return 1;
    }
}
