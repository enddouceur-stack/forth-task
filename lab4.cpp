#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cctype>

class StringException : public std::runtime_error {
public:
    explicit StringException(const std::string& msg) : std::runtime_error(msg) {}
};

class StringOutOfBoundsException : public StringException {
public:
    explicit StringOutOfBoundsException(const std::string& msg) : StringException(msg) {}
};

class StringInvalidRangeException : public StringException {
public:
    explicit StringInvalidRangeException(const std::string& msg) : StringException(msg) {}
};

template <typename T>
class Transformer {
public:
    virtual ~Transformer() = default;
    virtual T operator()(const T& symbol) const = 0;
};

template <typename T>
class String {
private:
    T* m_data = nullptr;
    size_t m_size = 0;

    // Вдосконалений допоміжний метод виділення пам'яті
    void allocate_and_copy(const T* source, size_t size) {
        m_size = size;
        if (m_size > 0) {
            m_data = new T[m_size];
            for (size_t i = 0; i < m_size; ++i) {
                m_data[i] = source[i];
            }
        } else {
            m_data = nullptr;
        }
    }

public:
    // --- КОНСТРУКТОРИ ---

    // 1. За замовчуванням (порожній рядок)
    String() : m_data(nullptr), m_size(0) {}

    // 2. Копіювання
    String(const String& other) {
        allocate_and_copy(other.m_data, other.m_size);
    }

    // 3. Переміщення
    String(String&& other) noexcept : m_data(other.m_data), m_size(other.m_size) {
        other.m_data = nullptr;
        other.m_size = 0;
    }

    // 4. Повторення символу задану кількість разів
    String(size_t count, const T& symbol) : m_size(count) {
        if (m_size > 0) {
            m_data = new T[m_size];
            for (size_t i = 0; i < m_size; ++i) {
                m_data[i] = symbol;
            }
        } else {
            m_data = nullptr;
        }
    }

    // 5. Ініціалізація вказівником на масив (до першого T())
    String(const T* c_str) {
        if (!c_str) {
            m_data = nullptr;
            m_size = 0;
            return;
        }
        size_t len = 0;
        while (c_str[len] != T()) {
            ++len;
        }
        allocate_and_copy(c_str, len);
    }

    // 6. Ініціалізація вказівниками на початок та кінець [start, end)
    String(const T* start, const T* end) {
        if (start > end) {
            throw StringInvalidRangeException("Помилка конструктора: вказівник 'початок' розташований після 'кінця'!");
        }
        size_t len = end - start;
        allocate_and_copy(start, len);
    }

    // 7. Перетворення з іншого типу символів (static_cast)
    template <typename U>
    explicit String(const String<U>& other) {
        m_size = other.length();
        if (m_size > 0) {
            m_data = new T[m_size];
            for (size_t i = 0; i < m_size; ++i) {
                m_data[i] = static_cast<T>(other[i]);
            }
        } else {
            m_data = nullptr;
        }
    }

    // Деструктор
    ~String() {
        delete[] m_data;
    }

    // --- ОПЕРАТОРИ ПРИСВОЄННЯ ---

    String& operator=(const String& other) {
        if (this != &other) {
            delete[] m_data;
            allocate_and_copy(other.m_data, other.m_size);
        }
        return *this;
    }

    String& operator=(String&& other) noexcept {
        if (this != &other) {
            delete[] m_data;
            m_data = other.m_data;
            m_size = other.m_size;
            other.m_data = nullptr;
            other.m_size = 0;
        }
        return *this;
    }

    // --- БАЗОВІ МЕТОДИ ---

    size_t length() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }
    
    void clear() noexcept {
        delete[] m_data;
        m_data = nullptr;
        m_size = 0;
    }

    // --- ДОСТУП ЗА ІНДЕКСОМ (із детальною перевіркою помилок) ---

    T& operator[](size_t index) {
        if (index >= m_size) {
            throw StringOutOfBoundsException("Індекс " + std::to_string(index) + " поза межами рядка (розмір: " + std::to_string(m_size) + ").");
        }
        return m_data[index];
    }

    const T& operator[](size_t index) const {
        if (index >= m_size) {
            throw StringOutOfBoundsException("Константний індекс " + std::to_string(index) + " поза межами рядка (розмір: " + std::to_string(m_size) + ").");
        }
        return m_data[index];
    }

    // --- ОТРИМАННЯ ПІДРЯДКА ---

    String substring(size_t start_index, size_t count) const {
        if (start_index > m_size) {
            throw StringOutOfBoundsException("Помилка підрядка: початковий індекс " + std::to_string(start_index) + " виходить за межі.");
        }
        size_t actual_count = std::min(count, m_size - start_index);
        if (actual_count == 0) return String();
        return String(m_data + start_index, m_data + start_index + actual_count);
    }

    // --- КОНКАТЕНАЦІЯ ---

    String& operator+=(const String& other) {
        if (other.empty()) return *this;
        T* new_data = new T[m_size + other.m_size];
        for (size_t i = 0; i < m_size; ++i) new_data[i] = m_data[i];
        for (size_t i = 0; i < other.m_size; ++i) new_data[m_size + i] = other.m_data[i];
        
        delete[] m_data;
        m_data = new_data;
        m_size += other.m_size;
        return *this;
    }

    String& operator+=(const T& symbol) {
        T* new_data = new T[m_size + 1];
        for (size_t i = 0; i < m_size; ++i) new_data[i] = m_data[i];
        new_data[m_size] = symbol;
        
        delete[] m_data;
        m_data = new_data;
        m_size += 1;
        return *this;
    }

    String operator+(const String& other) const {
        String result(*this);
        result += other;
        return result;
    }

    String operator+(const T& symbol) const {
        String result(*this);
        result += symbol;
        return result;
    }

    // --- ПОВТОРЕННЯ РЯДКА (Множення) ---

    String operator*(size_t times) const {
        if (times == 0 || empty()) return String();
        String result;
        result.m_size = m_size * times;
        result.m_data = new T[result.m_size];
        for (size_t t = 0; t < times; ++t) {
            for (size_t i = 0; i < m_size; ++i) {
                result.m_data[t * m_size + i] = m_data[i];
            }
        }
        return result;
    }

    
    bool operator==(const String& other) const {
        if (m_size != other.m_size) return false;
        for (size_t i = 0; i < m_size; ++i) {
            if (!(m_data[i] == other.m_data[i])) return false;
        }
        return true;
    }

    bool operator!=(const String& other) const { return !(*this == other); }

    bool operator<(const String& other) const {
        size_t min_len = std::min(m_size, other.m_size);
        for (size_t i = 0; i < min_len; ++i) {
            if (m_data[i] < other.m_data[i]) return true;
            if (other.m_data[i] < m_data[i]) return false;
        }
        return m_size < other.m_size;
    }

    bool operator>(const String& other) const { return other < *this; }
    bool operator<=(const String& other) const { return !(*this > other); }
    bool operator>=(const String& other) const { return !(*this < other); }

    // --- ТРАНСФОРМАЦІЇ: ДИНАМІЧНИЙ ПОЛІМОРФІЗМ ---

    // На місці
    void apply(const Transformer<T>& t) {
        for (size_t i = 0; i < m_size; ++i) {
            m_data[i] = t(m_data[i]);
        }
    }

    // Зі створенням нового об'єкта
    String transform(const Transformer<T>& t) const {
        String result(*this);
        result.apply(t);
        return result;
    }

    // --- ТРАНСФОРМАЦІЇ: СТАТИЧНИЙ ПОЛІМОРФІЗМ ---

    // На місці
    template <typename Trans>
    void modify(const Trans& t) {
        for (size_t i = 0; i < m_size; ++i) {
            m_data[i] = t(m_data[i]);
        }
    }

    // Зі створенням нового об'єкта
    template <typename Trans>
    String modified(const Trans& t) const {
        String result(*this);
        result.modify(t);
        return result;
    }
};

// Конкатенація зліва: символ + рядок
template <typename T>
String<T> operator+(const T& symbol, const String<T>& str) {
    String<T> result(1, symbol);
    result += str;
    return result;
}

// Множення зліва: число * рядок
template <typename T>
String<T> operator*(size_t times, const String<T>& str) {
    return str * times;
}

// ==========================================
// 3. ФАБРИЧНІ ФУНКЦІЇ (Автовиведення типу)
// ==========================================
template <typename T>
String<T> make_string(const T* start, const T* end) {
    return String<T>(start, end);
}

template <typename T>
String<T> make_string(const T* start) {
    return String<T>(start);
}

// ==========================================
// 4. ОПЕРАЦІЇ ВВОДУ/ВИВОДУ ДЛЯ String<char>
// ==========================================
inline std::ostream& operator<<(std::ostream& os, const String<char>& str) {
    for (size_t i = 0; i < str.length(); ++i) {
        os << str[i];
    }
    return os;
}

inline std::istream& operator>>(std::istream& is, String<char>& str) {
    str.clear();
    char ch;
    // Пропуск початкових пробільних символів
    while (is.get(ch) && std::isspace(static_cast<unsigned char>(ch))) {
        // нічого не робимо
    }
    if (!is) return is;
    
    // Читання слова до наступного пробілу
    do {
        str += ch;
    } while (is.get(ch) && !std::isspace(static_cast<unsigned char>(ch)));
    
    if (is && std::isspace(static_cast<unsigned char>(ch))) {
        is.unget(); // Повертаємо пробіл у потік
    }
    return is;
}

// Спеціальний кастомний клас БЕЗ операцій порівняння
struct NonComparable {
    int value;
    NonComparable() : value(0) {}
    NonComparable(int val) : value(val) {}
};

// Конкретний трансформер для динамічного поліморфізму (Переведення в UpperCase)
class UpperCaseTransformer : public Transformer<char> {
public:
    char operator()(const char& symbol) const override {
        return static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    }
};

// Конкретний трансформер для статичного поліморфізму (Зсув шифру Цезаря)
struct CaesarCipher {
    int shift;
    char operator()(const char& symbol) const {
        if (std::isalpha(static_cast<unsigned char>(symbol))) {
            return static_cast<char>(symbol + shift);
        }
        return symbol;
    }
};

int main() {
    // Налаштування локалі, щоб консоль коректно відображала символи
    std::setlocale(LC_ALL, "Ukranian");

    std::cout << "=========================================================" << std::endl;
    std::cout << "   ДОБРО ПОВЕСЕЛИТИСЯ З КАСТОМНИМ ШАБЛОНОМ STRING<T>!   " << std::endl;
    std::cout << "=========================================================" << std::endl;

    // Створюємо базовий рядок для експериментів
    String<char> user_str;
    
    std::cout << "Для початку, введіть якесь слово (англійською для коректності трансформацій): ";
    std::cin >> user_str;

    bool running = true;
    while (running) {
        std::cout << "\n---------------------------------------------------------" << std::endl;
        std::cout << "Поточний рядок: [" << user_str << "] (Довжина: " << user_str.length() << ")" << std::endl;
        std::cout << "---------------------------------------------------------" << std::endl;
        std::cout << "Оберіть дію, яку хочете протестувати:" << std::endl;
        std::cout << "1. Ввести новий рядок (скинути поточний)" << std::endl;
        std::cout << "2. Конкатенація (додати інший рядок в кінець)" << std::endl;
        std::cout << "3. Додати один символ в кінець" << std::endl;
        std::cout << "4. Помножити рядок (повторити N разів)" << std::endl;
        std::cout << "5. Отримати підрядок (substring)" << std::endl;
        std::cout << "6. Доступ за індексом (перевірка меж та винятків)" << std::endl;
        std::cout << "7. Трансформація: Перевести в UPPERCASE (динамічний поліморфізм)" << std::endl;
        std::cout << "8. Трансформація: Шифр Цезаря +1 (статичний поліморфізм)" << std::endl;
        std::cout << "0. Вихід з програми" << std::endl;
        std::cout << "Ваш вибір: ";

        int choice;
        std::cin >> choice;

        // Обробка помилки вводу, якщо користувач ввів літеру замість цифри
        if (std::cin.fail()) {
            std::cin.clear(); 
            std::cin.ignore(32767, '\n');
            std::cout << "Ой, схоже це не цифра меню. Спробуйте ще раз!" << std::endl;
            continue;
        }

        switch (choice) {
            case 1: {
                std::cout << "Введіть нове слово: ";
                std::cin >> user_str;
                break;
            }
            case 2: {
                std::cout << "Введіть слово, яке хочете приєднати: ";
                String<char> append_str;
                std::cin >> append_str;
                user_str += append_str;
                std::cout << "Успішно приєднано! Новий рядок: " << user_str << std::endl;
                break;
            }
            case 3: {
                std::cout << "Введіть один символ: ";
                char ch;
                std::cin >> ch;
                user_str += ch;
                break;
            }
            case 4: {
                std::cout << "Скільки разів повторити рядок? Введіть число: ";
                size_t times;
                std::cin >> times;
                user_str = user_str * times;
                break;
            }
            case 5: {
                std::cout << "Введіть початковий індекс: ";
                size_t start;
                std::cin >> start;
                std::cout << "Введіть кількість символів: ";
                size_t count;
                std::cin >> count;
                
                try {
                    String<char> sub = user_str.substring(start, count);
                    std::cout << "Знайдений підрядок: [" << sub << "]" << std::endl;
                } catch (const StringException& e) {
                    std::cout << "Помилка: " << e.what() << std::endl;
                }
                break;
            }
            case 6: {
                std::cout << "Введіть індекс символу, який хочете витягнути (0 - " << (user_str.length() > 0 ? user_str.length() - 1 : 0) << "): ";
                size_t index;
                std::cin >> index;
                
                try {
                    // Спеціально провокуємо виняток, якщо індекс завеликий
                    char symbol = user_str[index];
                    std::cout << "Символ на позиції " << index << " це: '" << symbol << "'" << std::endl;
                    
                    std::cout << "Бажаєте змінити цей символ? Введіть новий символ (або '-', щоб залишити): ";
                    char new_ch;
                    std::cin >> new_ch;
                    if (new_ch != '-') {
                        user_str[index] = new_ch;
                    }
                } catch (const StringOutOfBoundsException& e) {
                    std::cout << "\n[УВАГА! Спрацював ваш кастомний виняток]" << std::endl;
                    std::cout << "Повідомлення про помилку: " << e.what() << std::endl;
                }
                break;
            }
            case 7: {
                UpperCaseTransformer upper;
                // Демонструємо метод transform(), який повертає НОВИЙ рядок, не змінюючи оригінал
                String<char> transformed = user_str.transform(upper);
                std::cout << "Результат трансформації: [" << transformed << "]" << std::endl;
                std::cout << "Бажаєте зберегти цей результат у поточний рядок? (1 - так, 0 - ні): ";
                int save;
                std::cin >> save;
                if (save == 1) {
                    user_str = transformed;
                }
                break;
            }
            case 8: {
                CaesarCipher cipher{1}; // зсув на 1 символ вперед по алфавіту
                // Демонструємо метод modify(), який змінює рядок НА МІСЦІ
                user_str.modify(cipher);
                std::cout << "Рядок успішно зашифровано на місці!" << std::endl;
                break;
            }
            case 0: {
                running = false;
                std::cout << "Дякую за тестування програми! Успішної здачі лаби!" << std::endl;
                break;
            }
            default:
                std::cout << "Некоректний вибір. Оберіть пункт від 0 до 8." << std::endl;
        }
    }

    return 0;
}
